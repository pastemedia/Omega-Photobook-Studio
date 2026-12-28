#include "indian.h"
#include "tools_ui.h"
#include "workspace.h"
#include "workspace_style.h"
#include <QtWidgets>

std::optional<TemplateChoice> templateGallery(QWidget *parent,
                                              QString directory,
                                              const Book &album, int active) {
  QDialog dlg(parent);
  dlg.setWindowTitle("Template manager");
  dlg.resize(fitDialogSize(&dlg, {1050, 580}));
  QDir dir(directory);
  QSettings catalog(dir.filePath("catalog.ini"), QSettings::IniFormat);
  auto outer = new QHBoxLayout(&dlg);
  auto side = new QWidget;
  side->setFixedWidth(235);
  auto sidebar = new QVBoxLayout(side);
  sidebar->setContentsMargins(0, 0, 0, 0);
  outer->addWidget(side);
  auto layout = new QVBoxLayout;
  outer->addLayout(layout, 1);
  auto search = new QLineEdit;
  search->setPlaceholderText("Find a template");
  search->setClearButtonEnabled(true);
  auto filter = new QComboBox;
  auto favourites = new QCheckBox("★  Favourites only");
  auto list = new QListWidget;
  auto browse = new QPushButton("＋   Import template…");
  std::optional<TemplateChoice> collection;
  auto builtIn = new QPushButton("Indian wedding library…");
  builtIn->setObjectName("primary");
  sidebar->addWidget(builtIn);
  QObject::connect(builtIn, &QPushButton::clicked, &dlg, [&] {
    collection = indianGallery(&dlg, album, active);
    if (collection)
      dlg.accept();
  });
  sidebar->addWidget(new QLabel("<b>MY TEMPLATES</b>"));
  sidebar->addWidget(search);
  sidebar->addWidget(filter);
  sidebar->addWidget(favourites);
  sidebar->addWidget(list, 1);
  sidebar->addWidget(browse);
  auto header = new QHBoxLayout;
  auto title = new QLabel;
  title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  title->setTextFormat(Qt::PlainText);
  title->setStyleSheet("font-weight:bold;font-size:16px");
  auto star = new QPushButton;
  auto assign = new QPushButton("Category…");
  auto rename = new QPushButton("Rename…");
  auto trash = new QPushButton("Remove");
  header->addWidget(title, 1);
  for (auto button : {star, assign, rename, trash})
    header->addWidget(button);
  layout->addLayout(header);
  auto filename = [&]() {
    return list->currentItem()
               ? list->currentItem()->data(Qt::UserRole).toString()
               : QString();
  };
  auto key = [](QString file) { return digest(file.toUtf8()) + "/"; };
  auto favourite = [&](QString file) {
    return catalog.value(key(file) + "star", false).toBool();
  };
  auto category = [&](QString file) {
    return catalog.value(key(file) + "category").toString();
  };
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
  QString displayed;
  auto preview = [&] {
    auto file = filename();
    star->setText(favourite(file) ? "★ Favourite" : "☆ Favourite");
    if (!file.isEmpty() && displayed == file && create->isEnabled())
      return;
    displayed = file;
    sheets->clear();
    create->setEnabled(false);
    apply->setEnabled(false);
    hint->clear();
    title->setToolTip(QFileInfo(file).completeBaseName());
    title->setText(title->fontMetrics().elidedText(title->toolTip(),
                                                   Qt::ElideMiddle, 260));

    for (auto button : {star, assign, rename, trash})
      button->setEnabled(!file.isEmpty());
    if (file.isEmpty()) {
      summary->setText("No matches. Clear filters, save a design or import "
                       "an .otemplate file.");
      return;
    }
    try {
      choice.name = QFileInfo(file).completeBaseName();
      choice.design = makeTemplate(Book::open(dir.filePath(file)));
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
  auto reload = [&](QString select) {
    catalog.sync();
    if (catalog.status() != QSettings::NoError)
      QMessageBox::warning(&dlg, "Template manager",
                           "Cannot save template preferences.");
    auto files = dir.entryList({"*.otemplate"}, QDir::Files,
                               QDir::Name | QDir::IgnoreCase);
    QStringList categories;
    for (auto file : files)
      if (!category(file).isEmpty())
        categories << category(file);
    categories.removeDuplicates();
    categories.sort(Qt::CaseInsensitive);
    QSignalBlocker block(filter), rows(list);
    auto previous = filter->currentData();
    filter->clear();
    filter->addItem("All categories");
    filter->addItem("Uncategorised", QString(""));
    for (auto cat : categories)
      filter->addItem(cat, cat);
    if (previous.isValid())
      filter->setCurrentIndex(qMax(0, filter->findData(previous)));
    list->clear();
    int row = 0;
    for (auto file : files) {
      auto cat = category(file);
      QString name = QFileInfo(file).completeBaseName();
      if ((favourites->isChecked() && !favourite(file)) ||
          (filter->currentIndex() > 0 &&
           cat != filter->currentData().toString()) ||
          !name.contains(search->text().trimmed(), Qt::CaseInsensitive))
        continue;
      if (file == select)
        row = list->count();
      auto item = new QListWidgetItem(
          (favourite(file) ? QString("★  ") : QString()) + name + "\n" +
              (cat.isEmpty() ? "Uncategorised" : cat),
          list);
      item->setData(Qt::UserRole, file);
      item->setToolTip(name);
    }
    list->setCurrentRow(row);
    preview();
  };
  auto reset = [&](QString file) {
    QSignalBlocker a(search), b(filter), c(favourites);
    filter->setCurrentIndex(0);
    search->clear();
    favourites->setChecked(false);
    reload(file);
  };
  QObject::connect(list, &QListWidget::currentRowChanged, &dlg, preview);
  QObject::connect(filter, &QComboBox::currentIndexChanged, &dlg,
                   [&] { reload(filename()); });
  QObject::connect(favourites, &QCheckBox::toggled, &dlg,
                   [&] { reload(filename()); });
  QObject::connect(search, &QLineEdit::textChanged, &dlg,
                   [&] { reload(filename()); });
  QObject::connect(star, &QPushButton::clicked, &dlg, [&] {
    auto file = filename();
    catalog.setValue(key(file) + "star", !favourite(file));
    reload(file);
  });
  QObject::connect(assign, &QPushButton::clicked, &dlg, [&] {
    auto file = filename();
    QStringList options = {""};
    for (int i = 2; i < filter->count(); ++i)
      options << filter->itemText(i);
    bool ok = false;
    auto cat = QInputDialog::getItem(
                   &dlg, "Category",
                   "Choose or type a category. Leave blank to clear.", options,
                   qMax(0, options.indexOf(category(file))), true, &ok)
                   .simplified();
    if (!ok)
      return;
    catalog.setValue(key(file) + "category", cat);
    reset(file);
  });
  QObject::connect(rename, &QPushButton::clicked, &dlg, [&] {
    auto file = filename();
    auto name = QInputDialog::getText(&dlg, "Rename template", "Template name",
                                      QLineEdit::Normal,
                                      QFileInfo(file).completeBaseName())
                    .trimmed();
    if (name.isEmpty() || name == QFileInfo(file).completeBaseName())
      return;
    auto next = name + ".otemplate";
    if (name.contains('/') || name.contains('\\') || name.contains(':') ||
        dir.exists(next) || !dir.rename(file, next)) {
      QMessageBox::warning(&dlg, "Rename template",
                           "Choose a valid, unused filename.");
      return;
    }
    catalog.setValue(key(next) + "star", favourite(file));
    catalog.setValue(key(next) + "category", category(file));
    catalog.remove(key(file));
    reset(next);
  });
  QObject::connect(trash, &QPushButton::clicked, &dlg, [&] {
    auto file = filename();
    if (QMessageBox::question(&dlg, "Remove template",
                              "Move " + file + " to the recycle bin?",
                              QMessageBox::Yes | QMessageBox::Cancel,
                              QMessageBox::Cancel) != QMessageBox::Yes)
      return;
    if (!QFile::moveToTrash(dir.filePath(file))) {
      QMessageBox::warning(&dlg, "Remove template",
                           "Could not move this file to the recycle bin.");
      return;
    }
    catalog.remove(key(file));
    reload({});
  });
  QObject::connect(browse, &QPushButton::clicked, &dlg, [&] {
    auto path = QFileDialog::getOpenFileName(&dlg, "Import a copy", {},
                                             "Omega template (*.otemplate)");
    if (path.isEmpty())
      return;
    QFileInfo src(path);
    auto file = src.fileName();
    try {
      if (src.absoluteDir() != dir) {
        for (int i = 2; dir.exists(file); ++i)
          file = src.completeBaseName() + QString(" (%1).otemplate").arg(i);
        makeTemplate(Book::open(path)).save(dir.filePath(file));
      }
      reset(file);
    } catch (std::exception &e) {
      QMessageBox::warning(&dlg, "Cannot import", QString::fromUtf8(e.what()));
    }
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
  reload({});
  if (!dlg.exec())
    return {};
  if (collection)
    return collection;
  if (!create->isEnabled())
    return {};
  return choice;
}
