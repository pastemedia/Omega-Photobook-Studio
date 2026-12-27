#include "tools_ui.h"
#include "workspace.h"
#include <QtWidgets>

std::optional<TemplateChoice> templateGallery(QWidget *parent,
                                              QString directory,
                                              const Book &album, int active) {
  QDialog dlg(parent);
  dlg.setWindowTitle("Custom templates");
  dlg.resize(760, 520);
  auto layout = new QVBoxLayout(&dlg);
  auto header = new QHBoxLayout;
  auto list = new QComboBox;
  auto browse = new QPushButton("Browse…");
  header->addWidget(new QLabel("<b>ALBUM TEMPLATE</b>"));
  header->addWidget(list, 1);
  header->addWidget(browse);
  layout->addLayout(header);
  auto summary = new QLabel;
  layout->addWidget(summary);
  auto sheets = new QListWidget;
  sheets->setViewMode(QListView::IconMode);
  sheets->setMovement(QListView::Static);
  sheets->setResizeMode(QListView::Adjust);
  sheets->setIconSize({200, 120});
  sheets->setGridSize({226, 164});
  layout->addWidget(sheets, 1);
  auto hint = new QLabel;
  hint->setWordWrap(true);
  layout->addWidget(hint);
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
  auto apply =
      buttons->addButton("Replace current sheet", QDialogButtonBox::ActionRole);
  auto create = buttons->addButton("New album from template",
                                   QDialogButtonBox::AcceptRole);
  create->setStyleSheet("background:#20564b;color:white;padding:9px");
  layout->addWidget(buttons);
  TemplateChoice choice;
  auto update = [&] {
    int row = sheets->currentRow();
    bool match = row >= 0 && album.width == choice.design.width &&
                 album.height == choice.design.height &&
                 album.span(active) == choice.design.span(row);
    apply->setEnabled(match);
    hint->setText(
        match ? "Replace keeps current photos in frame order and resets crops. "
                "Extra photos stay in the library. Ctrl+Z undoes replacement."
              : "To replace a sheet, select a cover or spread matching the "
                "current sheet and page size.");
  };
  QObject::connect(sheets, &QListWidget::currentRowChanged, &dlg, update);
  auto preview = [&] {
    sheets->clear();
    create->setEnabled(false);
    apply->setEnabled(false);
    hint->clear();
    if (list->currentIndex() < 0) {
      summary->setText("Save your first album template from File or browse for "
                       "an .otemplate file.");
      return;
    }
    try {
      choice.name = list->currentText();
      choice.design = makeTemplate(Book::open(list->currentData().toString()));
      const auto &b = choice.design;
      summary->setText(QString("%1 pages    •    %2 × %3 mm per page    •    "
                               "Select a sheet to reuse its layout")
                           .arg(b.pages())
                           .arg(b.width / 1000.)
                           .arg(b.height / 1000.));
      for (int i = 0; i < b.sheets.size(); ++i) {
        QString name = i == 0 ? "Front cover"
                       : i == b.sheets.size() - 1
                           ? "Back cover"
                           : QString("Pages %1 – %2").arg(i * 2).arg(i * 2 + 1);
        new QListWidgetItem(QIcon(thumbnail(b, i, {200, 120})), name, sheets);
      }
      sheets->setCurrentRow(active == album.sheets.size() - 1
                                ? int(b.sheets.size()) - 1
                            : active >= b.sheets.size() - 1 ? 1
                                                            : active);
      create->setEnabled(true);
    } catch (std::exception &e) {
      summary->setText(QString::fromUtf8(e.what()));
    }
  };
  auto add = [&](QFileInfo f) {
    list->addItem(f.completeBaseName(), f.absoluteFilePath());
  };
  for (auto f :
       QDir(directory).entryInfoList({"*.otemplate"}, QDir::Files, QDir::Time))
    add(f);
  QObject::connect(list, &QComboBox::currentIndexChanged, &dlg, preview);
  QObject::connect(browse, &QPushButton::clicked, &dlg, [&] {
    auto path = QFileDialog::getOpenFileName(&dlg, "Open template", directory,
                                             "Omega template (*.otemplate)");
    if (path.isEmpty())
      return;
    add(QFileInfo(path));
    list->setCurrentIndex(list->count() - 1);
  });
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg,
                   &QDialog::reject);
  QObject::connect(create, &QPushButton::clicked, &dlg, &QDialog::accept);
  QObject::connect(apply, &QPushButton::clicked, &dlg, [&] {
    if (QMessageBox::question(
            &dlg, "Replace sheet",
            "Replace all artwork on the current sheet with this layout?",
            QMessageBox::Yes | QMessageBox::Cancel,
            QMessageBox::Cancel) == QMessageBox::Yes) {
      choice.sheet = sheets->currentRow();
      dlg.accept();
    }
  });
  preview();
  if (!dlg.exec())
    return {};
  return choice;
}
