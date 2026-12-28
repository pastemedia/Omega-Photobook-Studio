#include "about_ui.h"
#include "updater.h"
#include "workspace_style.h"
#include <QDesktopServices>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#ifndef OMEGA_APP_VERSION
#define OMEGA_APP_VERSION "0.22.0"
#endif

void showAboutDialog(QWidget *parent) {
  QDialog dlg(parent);
  dlg.setWindowTitle("About Omega Photobook Studio");
  dlg.resize(fitDialogSize(&dlg, {520, 440}));
  const bool dark = studioDark(parent);
  QString css = R"(
 QDialog{background:BG;color:INK}
 QLabel{color:INK;padding:1px}
 QLabel#appTitle{font-size:20px;font-weight:700}
 QLabel#sub{color:MUTED;font-size:12px}
 QFrame#card{background:CARD;border:1px solid LINE;border-radius:8px}
 QPushButton{background:CARD;color:INK;border:1px solid LINE;border-radius:6px;padding:7px 14px}
 QPushButton:hover{background:TINT;color:ACCENT;border-color:ACCENT}
 QPushButton#primary{background:#08745f;color:white;border-color:#08745f;font-weight:bold}
 QPushButton#primary:hover{background:#0c886e;color:white}
 )";
  dlg.setStyleSheet(css.replace("BG", dark ? "#16222e" : "#f3f6f8")
                        .replace("CARD", dark ? "#202e39" : "#ffffff")
                        .replace("LINE", dark ? "#394957" : "#d6dfe4")
                        .replace("INK", dark ? "#e3edf1" : "#1c3441")
                        .replace("MUTED", dark ? "#97aebc" : "#5a707c")
                        .replace("TINT", dark ? "#17453f" : "#e4f5ef")
                        .replace("ACCENT", dark ? "#75dec5" : "#08725d"));

  auto *root = new QVBoxLayout(&dlg);
  root->setContentsMargins(20, 18, 20, 16);
  root->setSpacing(12);

  auto *header = new QHBoxLayout;
  header->setSpacing(14);
  auto *icon = new QLabel;
  QPixmap pm(":/assets/app_icon.png");
  if (!pm.isNull())
    icon->setPixmap(
        pm.scaled(68, 68, Qt::KeepAspectRatio, Qt::SmoothTransformation));
  icon->setFixedSize(68, 68);
  header->addWidget(icon);

  auto *titleCol = new QVBoxLayout;
  titleCol->setSpacing(2);
  auto *title = new QLabel("Omega Photobook Studio");
  title->setObjectName("appTitle");
  auto *ver = new QLabel(QString("Version %1  •  Desktop Edition")
                             .arg(QString::fromLatin1(OMEGA_APP_VERSION)));
  ver->setObjectName("sub");
  auto *tag =
      new QLabel("Offline Wedding, Travel & Portfolio Photobook Designer");
  tag->setObjectName("sub");
  titleCol->addWidget(title);
  titleCol->addWidget(ver);
  titleCol->addWidget(tag);
  header->addLayout(titleCol, 1);
  root->addLayout(header);

  auto *about = new QLabel(
      "Native C++ / Qt 6 studio featuring smart & creative layouts, offline "
      "culling, Indian wedding collections, face-aware gutter protection, "
      "non-destructive photo tone & RAW/DNG support, live ICC CMYK "
      "soft-proofing, PDF/X-4 vector & spot foil/UV export, and self-contained "
      "HTML5 client proofing.");
  about->setWordWrap(true);
  root->addWidget(about);

  auto *card = new QFrame;
  card->setObjectName("card");
  auto *meta = new QFormLayout(card);
  meta->setContentsMargins(14, 12, 14, 12);
  meta->setVerticalSpacing(7);
  meta->setHorizontalSpacing(14);

  auto link = [&](const QString &url, const QString &text) {
    auto *l = new QLabel(QString("<a href=\"%1\" style=\"color:%2;\">%3</a>")
                             .arg(url, dark ? "#75dec5" : "#08725d", text));
    l->setOpenExternalLinks(true);
    l->setTextInteractionFlags(Qt::TextBrowserInteraction);
    return l;
  };
  auto plain = [](const QString &text) {
    auto *l = new QLabel(text);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    l->setWordWrap(true);
    return l;
  };

  meta->addRow("<b>Author</b>",
               link("mailto:podmanipur@gmail.com",
                    "POD Manipur (podmanipur@gmail.com)"));
  meta->addRow("<b>Publisher</b>", plain("Omega Offset Printers"));
  meta->addRow("<b>Repository</b>",
               link("https://github.com/pastemedia/Omega-Photobook-Studio",
                    "github.com/pastemedia/Omega-Photobook-Studio"));
  meta->addRow("<b>License</b>",
               plain("GNU General Public License v3.0 or later (GPL-3.0)"));
  meta->addRow(
      "<b>Built with</b>",
      plain("Qt 6  •  LittleCMS 2  •  libzip  •  LibRaw  •  pico facefinder"));
  root->addWidget(card);

  auto *footer = new QLabel(
      "© 2026 Omega Offset Printers  •  All albums stay local and offline.");
  footer->setObjectName("sub");
  footer->setAlignment(Qt::AlignCenter);
  root->addWidget(footer);

  auto *row = new QHBoxLayout;
  auto *updateBtn = new QPushButton("Check for updates…");
  updateBtn->setObjectName("primary");
  auto *releasesBtn = new QPushButton("Open Releases");
  auto *closeBtn = new QPushButton("Close");
  row->addWidget(updateBtn);
  row->addWidget(releasesBtn);
  row->addStretch();
  row->addWidget(closeBtn);
  root->addLayout(row);

  QObject::connect(updateBtn, &QPushButton::clicked, &dlg,
                   [&] { checkForUpdates(&dlg, false); });
  QObject::connect(releasesBtn, &QPushButton::clicked, &dlg, [] {
    QDesktopServices::openUrl(QUrl(
        "https://github.com/pastemedia/Omega-Photobook-Studio/releases"));
  });
  QObject::connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
  dlg.exec();
}
