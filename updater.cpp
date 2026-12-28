#include "updater.h"
#include "workspace_style.h"
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>
#include <QtWidgets/QApplication>

#ifndef OMEGA_APP_VERSION
#define OMEGA_APP_VERSION "0.22.0"
#endif

namespace {
constexpr const char *kReleasesApi =
    "https://api.github.com/repos/pastemedia/Omega-Photobook-Studio/releases/latest";

QString cleanVersion(const QString &raw) {
  QString s = raw.trimmed();
  if (s.startsWith('v', Qt::CaseInsensitive))
    s.remove(0, 1);
  const int dash = s.indexOf('-');
  if (dash > 0)
    s = s.left(dash);
  const int plus = s.indexOf('+');
  if (plus > 0)
    s = s.left(plus);
  return s;
}

QNetworkRequest makeRequest(const QUrl &url) {
  QNetworkRequest req(url);
  req.setTransferTimeout(10000);
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                   QNetworkRequest::NoLessSafeRedirectPolicy);
  req.setRawHeader("User-Agent",
                   QByteArray("OmegaPhotobookStudio/") + OMEGA_APP_VERSION);
  req.setRawHeader("Accept", "application/vnd.github+json");
  return req;
}

QByteArray fetchBytes(QNetworkAccessManager &nam, const QUrl &url,
                      QWidget *parent, const QString &label, QString &errOut) {
  QNetworkReply *reply = nam.get(makeRequest(url));
  QProgressDialog prog(label, "Cancel", 0, 0, parent);
  prog.setWindowModality(Qt::ApplicationModal);
  prog.setMinimumDuration(300);
  bool canceled = false;
  QEventLoop loop;
  QObject::connect(&prog, &QProgressDialog::canceled, [&] {
    canceled = true;
    reply->abort();
  });
  QObject::connect(reply, &QNetworkReply::downloadProgress,
                   [&](qint64 received, qint64 total) {
                     if (total > 0) {
                       prog.setMaximum(int(qMin<qint64>(total / 1024, INT_MAX)));
                       prog.setValue(int(qMin<qint64>(received / 1024, INT_MAX)));
                     }
                   });
  QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
  loop.exec();
  prog.reset();
  prog.close();

  if (canceled) {
    errOut = "Download cancelled.";
    reply->deleteLater();
    return {};
  }
  if (reply->error() != QNetworkReply::NoError) {
    errOut = reply->errorString();
    reply->deleteLater();
    return {};
  }
  QByteArray data = reply->readAll();
  reply->deleteLater();
  return data;
}
} // namespace

int compareVersions(const QString &a, const QString &b) {
  const QStringList pa = cleanVersion(a).split('.');
  const QStringList pb = cleanVersion(b).split('.');
  const int n = qMax(pa.size(), pb.size());
  for (int i = 0; i < n; ++i) {
    const int va = i < pa.size() ? pa[i].toInt() : 0;
    const int vb = i < pb.size() ? pb[i].toInt() : 0;
    if (va < vb)
      return -1;
    if (va > vb)
      return 1;
  }
  return 0;
}

ReleaseInfo parseGithubRelease(const QByteArray &json) {
  ReleaseInfo info;
  const QJsonDocument doc = QJsonDocument::fromJson(json);
  if (!doc.isObject())
    return info;
  const QJsonObject obj = doc.object();
  info.tag = obj["tag_name"].toString().trimmed();
  info.version = cleanVersion(info.tag);
  info.name = obj["name"].toString().trimmed();
  info.body = obj["body"].toString();
  info.htmlUrl = obj["html_url"].toString().trimmed();
  if (info.name.isEmpty())
    info.name = info.tag;

  const QJsonArray assets = obj["assets"].toArray();
  for (const auto &v : assets) {
    const QJsonObject a = v.toObject();
    const QString name = a["name"].toString();
    const QString url = a["browser_download_url"].toString();
    if (name.endsWith("-x64-Setup.exe", Qt::CaseInsensitive) ||
        (info.installerUrl.isEmpty() &&
         name.endsWith(".exe", Qt::CaseInsensitive))) {
      info.installerName = name;
      info.installerUrl = url;
      info.installerSize = qint64(a["size"].toDouble());
    }
  }
  if (!info.installerName.isEmpty()) {
    const QString wantHash = info.installerName + ".sha256";
    for (const auto &v : assets) {
      const QJsonObject a = v.toObject();
      if (a["name"].toString().compare(wantHash, Qt::CaseInsensitive) == 0) {
        info.sha256Url = a["browser_download_url"].toString();
        break;
      }
    }
  }
  return info;
}

void checkForUpdates(QWidget *parent, bool silentIfCurrent) {
  QNetworkAccessManager nam;
  QNetworkReply *reply = nam.get(makeRequest(QUrl(QString::fromLatin1(kReleasesApi))));
  QEventLoop loop;
  QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
  loop.exec();

  if (reply->error() != QNetworkReply::NoError) {
    const QString err = reply->errorString();
    reply->deleteLater();
    if (!silentIfCurrent)
      QMessageBox::information(
          parent, "Check for updates",
          "Could not check for updates right now.\n\n" + err +
              "\n\nYou can also visit GitHub Releases manually.");
    return;
  }
  const QByteArray payload = reply->readAll();
  reply->deleteLater();

  const ReleaseInfo info = parseGithubRelease(payload);
  if (!info.valid()) {
    if (!silentIfCurrent)
      QMessageBox::information(
          parent, "Check for updates",
          "No published release found yet.\n\nYou are running version " +
              QString::fromLatin1(OMEGA_APP_VERSION) + ".");
    return;
  }

  if (compareVersions(QString::fromLatin1(OMEGA_APP_VERSION), info.version) >= 0) {
    if (!silentIfCurrent)
      QMessageBox::information(
          parent, "Up to date",
          QString("You are running the latest version of Omega Photobook "
                  "Studio (v%1).")
              .arg(QString::fromLatin1(OMEGA_APP_VERSION)));
    return;
  }

  QSettings settings("Omega", "Photobook Studio");
  if (silentIfCurrent &&
      settings.value("skippedVersion").toString() == info.version)
    return;

  QDialog dlg(parent);
  dlg.setWindowTitle("Update available");
  dlg.resize(fitDialogSize(&dlg, {520, 390}));
  QVBoxLayout layout(&dlg);
  QHBoxLayout head;
  QLabel iconLbl;
  QPixmap pm(":/assets/app_icon.png");
  if (!pm.isNull())
    iconLbl.setPixmap(
        pm.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
  head.addWidget(&iconLbl);
  QLabel heading(QString("<b>%1</b><br>Current: v%2 &nbsp;→&nbsp; Latest: "
                         "<b>v%3</b>")
                     .arg(info.name.toHtmlEscaped(),
                          QString::fromLatin1(OMEGA_APP_VERSION),
                          info.version.toHtmlEscaped()));
  heading.setTextFormat(Qt::RichText);
  head.addWidget(&heading, 1);
  layout.addLayout(&head);

  QTextBrowser notes;
  notes.setOpenExternalLinks(true);
  notes.setMarkdown(info.body.isEmpty() ? "_No release notes provided._"
                                        : info.body);
  layout.addWidget(&notes, 1);

  if (info.installerSize > 0) {
    QLabel sizeLbl(QString("Windows installer: %1  (%2 MB)")
                       .arg(info.installerName)
                       .arg(info.installerSize / (1024.0 * 1024.0), 0, 'f', 1));
    sizeLbl.setStyleSheet("color:#6b7f8c;font-size:11px;");
    layout.addWidget(&sizeLbl);
  }

  QHBoxLayout buttons;
  QPushButton skipBtn("Skip this version");
  QPushButton openBtn("View on GitHub");
  QPushButton installBtn(info.installerUrl.isEmpty()
                             ? "Open download page"
                             : "Download & install update");
  installBtn.setObjectName("primary");
  QPushButton closeBtn("Later");
  buttons.addWidget(&skipBtn);
  buttons.addWidget(&openBtn);
  buttons.addStretch();
  buttons.addWidget(&closeBtn);
  buttons.addWidget(&installBtn);
  layout.addLayout(&buttons);

  int action = 0; // 0=later, 1=skip, 2=github, 3=install
  QObject::connect(&skipBtn, &QPushButton::clicked, &dlg, [&] {
    action = 1;
    dlg.accept();
  });
  QObject::connect(&openBtn, &QPushButton::clicked, &dlg, [&] {
    action = 2;
    dlg.accept();
  });
  QObject::connect(&installBtn, &QPushButton::clicked, &dlg, [&] {
    action = 3;
    dlg.accept();
  });
  QObject::connect(&closeBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

  if (dlg.exec() != QDialog::Accepted)
    return;

  if (action == 1) {
    settings.setValue("skippedVersion", info.version);
    return;
  }
  if (action == 2 || info.installerUrl.isEmpty()) {
    QDesktopServices::openUrl(QUrl(info.htmlUrl));
    return;
  }

  QString err;
  const QByteArray exeData = fetchBytes(
      nam, QUrl(info.installerUrl), parent,
      "Downloading " + info.installerName + "…", err);
  if (exeData.isEmpty()) {
    QMessageBox::warning(parent, "Update download failed", err);
    return;
  }
  if (!info.sha256Url.isEmpty()) {
    QString hashErr;
    const QByteArray hashText = fetchBytes(
        nam, QUrl(info.sha256Url), parent, "Verifying checksum…", hashErr);
    if (!hashText.isEmpty()) {
      const QRegularExpression re("([0-9a-fA-F]{64})");
      const auto m = re.match(QString::fromLatin1(hashText));
      if (m.hasMatch()) {
        const QString expected = m.captured(1).toLower();
        const QString actual =
            QString::fromLatin1(
                QCryptographicHash::hash(exeData, QCryptographicHash::Sha256)
                    .toHex())
                .toLower();
        if (expected != actual) {
          QMessageBox::critical(
              parent, "Checksum mismatch",
              "Downloaded installer failed SHA-256 verification and will not "
              "be run.");
          return;
        }
      }
    }
  }

  QString dir =
      QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
  if (dir.isEmpty())
    dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
  QDir().mkpath(dir);
  const QString dest = dir + "/" + info.installerName;
  QSaveFile out(dest);
  if (!out.open(QIODevice::WriteOnly) || out.write(exeData) != exeData.size() ||
      !out.commit()) {
    QMessageBox::warning(parent, "Save failed",
                         "Could not save installer to:\n" + dest);
    return;
  }

#ifdef Q_OS_WIN
  if (QMessageBox::question(
          parent, "Install update",
          "Downloaded and verified:\n" + dest +
              "\n\nClose Omega Photobook Studio and run the setup wizard now?",
          QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
    QProcess::startDetached(dest, {"/CLOSEAPPLICATIONS"});
    QApplication::quit();
  }
#else
  QMessageBox::information(
      parent, "Update downloaded",
      "Saved the Windows installer to:\n" + dest +
          "\n\nOn Linux/macOS, view the release page for source updates.");
  QDesktopServices::openUrl(QUrl(info.htmlUrl));
#endif
}
