#pragma once
#include <QByteArray>
#include <QString>
#include <QtWidgets/QWidget>

struct ReleaseInfo {
  QString tag;
  QString version;
  QString name;
  QString body;
  QString htmlUrl;
  QString installerUrl;
  QString installerName;
  QString sha256Url;
  qint64 installerSize = 0;
  bool valid() const { return !version.isEmpty() && !htmlUrl.isEmpty(); }
};

int compareVersions(const QString &a, const QString &b);
ReleaseInfo parseGithubRelease(const QByteArray &json);
void checkForUpdates(QWidget *parent, bool silentIfCurrent = false);
