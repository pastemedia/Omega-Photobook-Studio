#include "studio.h"
#include "about_ui.h"
#include "updater.h"

namespace {
class ToolbarOverflowFilter : public QObject {
  QToolBar *bar;
  QToolButton *ext;

public:
  ToolbarOverflowFilter(QToolBar *bar, QToolButton *ext)
      : QObject(ext), bar(bar), ext(ext) {}

protected:
  bool eventFilter(QObject *obj, QEvent *ev) override {
    if (obj != ext)
      return QObject::eventFilter(obj, ev);
    if (ev->type() == QEvent::Paint) {
      QPainter p(ext);
      p.setRenderHint(QPainter::Antialiasing);
      QRectF pill = QRectF(ext->rect()).adjusted(1, 2, -1, -2);
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(ext->underMouse() ? "#355267" : "#274052"));
      p.drawRoundedRect(pill, 5, 5);
      p.setPen(QPen(QColor("#86edd1"), 1.8, Qt::SolidLine, Qt::RoundCap,
                    Qt::RoundJoin));
      double cx = pill.center().x();
      double cy = pill.center().y();
      p.drawLine(QPointF(cx - 4.5, cy - 3.5), QPointF(cx - 1.0, cy));
      p.drawLine(QPointF(cx - 1.0, cy), QPointF(cx - 4.5, cy + 3.5));
      p.drawLine(QPointF(cx + 0.5, cy - 3.5), QPointF(cx + 4.0, cy));
      p.drawLine(QPointF(cx + 4.0, cy), QPointF(cx + 0.5, cy + 3.5));
      return true;
    }
    if (ev->type() == QEvent::MouseButtonPress &&
        static_cast<QMouseEvent *>(ev)->button() == Qt::LeftButton) {
      QMenu menu(bar);
      menu.setStyleSheet(
          "QMenu{background:#172835;color:#f1f6f7;border:1px solid #355267;"
          "border-radius:6px;padding:4px}"
          "QMenu::item{padding:6px 16px 6px 10px;border-radius:4px}"
          "QMenu::item:selected{background:#274052;color:#86edd1}");
      for (QAction *a : bar->actions()) {
        if (a->isSeparator() || !a->isVisible())
          continue;
        QWidget *w = bar->widgetForAction(a);
        if (!w || w->isVisible())
          continue;
        QAction *item = menu.addAction(a->icon(), a->text());
        item->setIconVisibleInMenu(true);
        if (!a->shortcut().isEmpty())
          item->setShortcut(a->shortcut());
        item->setEnabled(a->isEnabled());
        if (a->isCheckable()) {
          item->setCheckable(true);
          item->setChecked(a->isChecked());
        }
        QObject::connect(item, &QAction::triggered, a, &QAction::trigger);
      }
      if (!menu.isEmpty())
        menu.exec(ext->mapToGlobal(
            QPoint(ext->width() - menu.sizeHint().width(), ext->height() + 2)));
      return true;
    }
    if (ev->type() == QEvent::MouseButtonRelease &&
        static_cast<QMouseEvent *>(ev)->button() == Qt::LeftButton)
      return true;
    return QObject::eventFilter(obj, ev);
  }
};
} // namespace

void Studio::smokeLayers(const QString &path) {
  load(Book::open(path), {});
  focusLayer(-1);
  auto n = sheet().elements.size();
  layerAction("Copy");
  require(sheet().elements.size() == n + 1, "Layer copy");
  layerAction("Down");
  layerAction("Lock");
  require(sheet().fixed(canvas->key()), "Layer lock");
  layerAction("Lock");
  layerAction("Visible");
  require(sheet().layer(canvas->key()).hidden, "Layer visibility");
  layerAction("Delete");
  require(sheet().elements.size() == n, "Layer delete");

  focusLayer(-1);
  for (int i = 0; i < layers->count(); ++i)
    if (rowKey(i) == -2)
      layers->item(i)->setSelected(true);
  layerAction("Group");
  require(sheet().layer(-1).parent &&
              sheet().layer(-1).parent == sheet().layer(-2).parent,
          "Selection grouping");
  layerAction("Group");
  layerAction("Lock");
  require(sheet().fixed(-1), "Nested lock");
  layerAction("Lock");
  layerAction("Visible");
  require(sheet().hidden(sheet().layer(-2)), "Nested visibility");
  layerAction("Visible");
  layerAction("Ungroup");
  require(sheet().ancestors(sheet().layer(-1)).size() == 1, "Ungroup");
  auto before = sheet().bounds(-1);
  canvas->moveGroup(canvas->folder, canvas->groupBox().translated(100, 200),
                    0);
  require(sheet().bounds(-1) == before.translated(100, 200),
          "Folder translation");
  focusLayer(-3);
  canvas->beginText();
  require(canvas->typing, "Canvas editor did not open");
  canvas->input->insertPlainText("On canvas");
  canvas->finishText(true);
  require(sheet().elements[2].text == "On canvas" &&
              past.last().sheets[canvas->sheet].elements[2].text ==
                  "Type study",
          "Text history");
  b = past.takeLast();
  refresh();
  canvas->selectIds({-1, -2});
  require(layers->selectedItems().size() == 2 &&
              rowKey(layers->currentRow()) == -2,
          "Canvas to Layers selection");
  auto first = sheet().bounds(-1), second = sheet().bounds(-2);
  canvas->moveSelection(canvas->many, {200, 300});
  require(canvas->many.size() == 2 &&
              sheet().bounds(-1) == first.translated(200, 300) &&
              sheet().bounds(-2) == second.translated(200, 300),
          "Move selection");
  b = past.takeLast();
  refresh();
  require(sheet().bounds(-1) == first && sheet().bounds(-2) == second,
          "Undo both layers");
  canvas->selectIds({-1, -2});
  copySelection();
  int index = canvas->sheet;
  canvas->sheet = 0;
  refresh();
  auto count = sheet().elements.size();
  pasteSelection(*clipboard);
  require(canvas->many.size() == 2 && sheet().elements.size() == count + 2,
          "Cross-spread paste");
  b = past.takeLast();
  canvas->sheet = index;
  refresh();
  canvas->selectIds({-1, -2});
  canvas->zoomTo(1.25, canvas->centerPoint());
  int source = current;
  auto sourceRecovery = recovery;
  auto history = past.size();
  load(Book(), {});
  require(!dirty && past.isEmpty() && canvas->zoom == 1 &&
              recovery != sourceRecovery,
          "Independent document");
  pasteSelection(*clipboard);
  require(past.size() == 1 && past.first().sheets[1].elements.isEmpty() &&
              sheet().elements.size() == 2,
          "Paste in tab");
  tabs->setCurrentIndex(source);
  require(dirty && canvas->ids().size() == 2 && past.size() == history &&
              canvas->zoom == 1.25,
          "Restore tab");
  canvas->fit();
  if (QFile::exists("card.otemplate")) {
    QTemporaryDir library;
    require(
        library.isValid() &&
            QFile::copy("card.otemplate", library.filePath("Card.otemplate")),
        "Template fixture");
    QTimer::singleShot(200, [] {
      if (auto dlg =
              qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
        for (auto button : dlg->findChildren<QPushButton *>()) {
          if (button->text() == "☆ Favourite")
            button->click();
          if (button->text() == "Category…") {
            QTimer::singleShot(50, [] {
              if (auto input = qobject_cast<QInputDialog *>(
                      QApplication::activeModalWidget())) {
                input->setTextValue("Wedding");
                input->accept();
              }
            });
            button->click();
          }
        }
        dlg->findChild<QCheckBox *>()->setChecked(true);
        dlg->grab().save("gallery.png");
        dlg->accept();
      }
    });
    auto card = templateGallery(this, library.path(), b, canvas->sheet);
    require(card && card->name == "Card" && card->design.assets.size() == 1 &&
                card->design.assets.first().placeholder(),
            "Gallery preview");
    QSettings prefs(library.filePath("catalog.ini"), QSettings::IniFormat);
    auto prefix = digest("Card.otemplate") + "/";
    require(prefs.value(prefix + "star").toBool() &&
                prefs.value(prefix + "category").toString() == "Wedding",
            "Template metadata");
    if (QFile::exists("clipboard.ophoto")) {
      auto asset = Book::open("clipboard.ophoto").assets.first();
      auto key = card->design.add(asset.name, asset.bytes);
      load(card->design, {});
      QTimer::singleShot(100, [] {
        if (auto dlg =
                qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
          dlg->grab().save("autofill.png");
          dlg->accept();
        }
      });
      autoFill();
      require(past.size() == 1 && b.sheets[0].frames[0].asset == key &&
                  b.assets.value(b.sheets[1].frames[0].asset).placeholder(),
              "Partial album fill");
      dirty = false;
      closeTab(current);
      switchTo(source);
    }
  }
  if (QFile::exists("clipboard.ophoto")) {
    load(Book::open("clipboard.ophoto"), "clipboard.ophoto");
    require(findOpen("clipboard.ophoto") == current, "Find open path");
    canvas->selectIds({1});
    copySelection();
    closeTab(current);
    switchTo(source + 1);
    pasteSelection(*clipboard);
    require(b.order.size() == 1 && sheet().frames.size() == 1 &&
                past.last().order.isEmpty(),
            "Closed source photo paste");
  }
  if (QFile::exists("photo-edit.ophoto")) {
    load(Book::open("photo-edit.ophoto"), "photo-edit.ophoto");
    canvas->swapPhotos(1, 2);
    require(past.size() == 1 && sheet().frames.first().caption == "Second",
            "Swap history");
    canvas->beginCrop(1);
    canvas->centerZoom(3);
    canvas->finishCrop(true);
    require(past.size() == 2 && sheet().frames.first().zoom == 3,
            "Crop history");
    bool full = false;
    QTimer::singleShot(150, this, [&] {
      if (auto preview =
              dynamic_cast<Flipbook *>(QApplication::activeModalWidget())) {
        full = preview->isFullScreen() && preview->index() == 1;
        preview->go(0, false);
        preview->reject();
      }
    });
    showPreview();
    require(full && canvas->sheet == 1 && past.size() == 2,
            "Return from preview");
    auto original = current;
    auto firstPhoto = sheet().frames[0].asset;
    auto secondPhoto = sheet().frames[1].asset;
    auto other = b;
    other.sheets.insert(2, Spread{});
    load(other, {}, "Other album");
    int target = current;
    switchTo(original);
    canvas->setSwap(true);
    canvas->swapClick(1);
    switchTo(target);
    require(canvas->swapping && pending, "Preserve swap across tabs");
    canvas->swapClick(2);
    require(sheet().frames[1].asset == firstPhoto &&
                docs[original].b.sheets[1].frames[0].asset == secondPhoto &&
                dirty && docs[original].dirty,
            "Two album swap");
    switchTo(original);
    historyStep(false);
    require(sheet().frames[0].asset == firstPhoto &&
                docs[target].b.sheets[1].frames[1].asset == secondPhoto,
            "Paired undo");
    switchTo(target);
    historyStep(true);
    require(sheet().frames[1].asset == firstPhoto &&
                docs[original].b.sheets[1].frames[0].asset == secondPhoto,
            "Paired redo");
    QString moved = sheet().id;
    pages->reorder(1, 2);
    require(canvas->sheet == 2 && sheet().id == moved, "Reorder selection");
    historyStep(false);
    require(canvas->sheet == 1 && sheet().id == moved, "Undo reorder");
    dirty = false;
    closeTab(current);
    switchTo(original);

    dirty = false;
    closeTab(current);
    switchTo(source + 1);
  }
  dirty = false;
  closeTab(current);
  switchTo(source);
  dirty = false;
  refresh();
  focusLayer(-1);
  if (QFile::exists("wedding.ophoto")) {
    auto assets = Book::open("wedding.ophoto");
    Book demo;
    demo.assets = assets.assets;
    demo.order = assets.order;
    demo.guides = false;
    load(demo, {}, "Ceremony");
    for (int i = 0; i < 7; ++i)
      photos->item(i)->setSelected(true);
    ideas->reload();
    auto ranked = ideas->findChild<QListWidget *>("ranked");
    require(ranked->count() >= 3, "Smart suggestions");
    QTimer::singleShot(120, [] {
      if (auto d =
              qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
        d->grab().save("compare-layouts.png");
        d->reject();
      }
    });
    for (auto button : ideas->findChildren<QPushButton *>())
      if (button->text() == "Compare")
        button->click();
    ranked->setCurrentRow(1);
    ideas->findChild<QPushButton *>("primary")->click();
    require(sheet().reflow && sheet().frames.size() == 7,
            "Apply smart layout");
    auto before = sheet().frames[0].rect;
    photos->setCurrentRow(7, QItemSelectionModel::ClearAndSelect);
    require(dropPhotos(0, {90000, 90000}, {}) && sheet().frames.size() == 8,
            "Reflow after drop");
    auto expected = suggestions(b, canvas->sheet).first().sheet;
    require(sheet().frames.first().rect == expected.frames.first().rect,
            "Best fit after drop");
    focusLayer(8);
    layerAction("Delete");
    require(sheet().frames.size() == 7 &&
                sheet().frames[0].rect == suggestions(b, canvas->sheet)
                                              .first()
                                              .sheet.frames.first()
                                              .rect,
            "Delete and reflow");
    historyStep(false);
    require(sheet().frames.size() == 8, "Undo delete with reflow");
    historyStep(false);
    require(sheet().frames[0].rect == before && sheet().frames.size() == 7,
            "Undo automatic layout");
    historyStep(true);
    flowStatus->click();
    require(!sheet().reflow, "Disable reflow");
    historyStep(false);
    ideas->reload();
    dirty = false;
    refresh();
    if (qEnvironmentVariableIsSet("OMEGA_DARK_TEST")) {
      canvas->dark = true;
      setStyleSheet(studioStyle(true));
    }
  }
}

Studio::Studio() {
  auto dir =
      QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
  QDir().mkpath(dir);
  directory = dir;
  templates = dir + "/Templates";
  QDir().mkpath(templates);
  canvas->book = &b;
  canvas->selectionChanged = [this](QList<int> ids) { mirrorSelection(ids); };
  canvas->resizeSelection = [this](QList<int> ids, QRect target,
                                   double degrees) {
    run([&] {
      edit([&] {
        sheet() = transformArtwork(sheet(), selectionLeaves(sheet(), ids),
                                   target, degrees, canvas->paper());
      });
      canvas->selectIds(ids);
    });
  };
  canvas->moveSelection = [this](QList<int> ids, QPoint delta) {
    run([&] {
      edit([&] {
        sheet() = translateSelection(sheet(), ids, delta, canvas->paper());
      });
      canvas->selectIds(ids);
    });
  };
  canvas->library = photos;
  canvas->dropPhotos = [this](int id, QPoint point, QStringList files) {
    return dropPhotos(id, point, files);
  };
  canvas->pick = [&](int i, bool) {
    canvas->selected = i;
    if (canvas->key())
      focusLayer(canvas->key());
    else
      layers->setCurrentRow(-1);
    canvas->update();
  };
  resize(QSize(1440, 900).boundedTo(screen()->availableGeometry().size()));
  if (QCoreApplication::arguments().contains("--smoke"))
    resize(1440, 900);
  auto appearance = [this](bool dark) {
    canvas->dark = dark;
    setProperty("omegaDark", dark);
    setStyleSheet(studioStyle(dark));
    canvas->update();
  };
  appearance(
      QSettings("Omega", "Photobook Studio").value("dark", false).toBool());
  auto split = new QSplitter;
  auto center = new QWidget;
  setCentralWidget(center);
  auto stack = new QVBoxLayout(center);
  stack->setContentsMargins(0, 0, 0, 0);
  stack->setSpacing(0);
  auto strip = new QWidget;
  strip->setObjectName("strip");
  auto row = new QHBoxLayout(strip);
  row->setContentsMargins(4, 0, 6, 0);
  tabs->setTabsClosable(true);
  tabs->setExpanding(false);
  tabs->setElideMode(Qt::ElideMiddle);
  tabs->setUsesScrollButtons(true);
  row->addWidget(tabs);
  auto plus = new QPushButton("+  Album");
  plus->setToolTip("New album (Ctrl+N)");
  row->addWidget(plus);
  row->addStretch();
  auto gallery = new QPushButton("▦  Template manager");
  row->addWidget(gallery);
  auto previewButton = new QPushButton("▶  Preview   F11");
  previewButton->setStyleSheet(
      "QPushButton{background:#1b5347;color:white;border-radius:5px;padding:"
      "7px 12px} QPushButton:hover{background:#337867}");
  row->addWidget(previewButton);
  stack->addWidget(strip);
  auto noticeLayout = new QHBoxLayout(swapNotice);
  noticeLayout->setContentsMargins(12, 4, 12, 4);
  swapNotice->setStyleSheet("background:#faebc8;color:#573911");
  swapName->setTextFormat(Qt::PlainText);
  swapName->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  noticeLayout->addWidget(swapImage);
  noticeLayout->addWidget(swapName, 1);
  auto stopSwap = new QPushButton("Cancel swap   Esc");
  noticeLayout->addWidget(stopSwap);
  connect(stopSwap, &QPushButton::clicked, this,
          [this] { canvas->setSwap(false); });
  auto escapeSwap = new QShortcut(QKeySequence(Qt::Key_Escape), swapNotice);
  connect(escapeSwap, &QShortcut::activated, stopSwap, &QPushButton::click);
  stack->addWidget(swapNotice);
  swapNotice->hide();
  stack->addWidget(split, 1);
  connect(tabs, &QTabBar::currentChanged, this,
          [this](int i) { switchTo(i); });
  connect(tabs, &QTabBar::tabCloseRequested, this,
          [this](int i) { run([&] { closeTab(i); }); });
  auto left = new QWidget;
  left->setObjectName("library");
  auto panel = new QVBoxLayout(left);
  panel->setContentsMargins(12, 10, 12, 10);
  search->setPlaceholderText("Search photos or events");
  auto heading = new QLabel("Photo library");
  heading->setObjectName("section");
  panel->addWidget(heading);
  auto importButton = new QPushButton("＋ Import photos");
  importButton->setStyleSheet(
      "QPushButton "
      "{background:#206153;color:white;border-radius:5px;padding:9px;font-"
      "weight:bold} QPushButton:hover{background:#287464}");
  connect(importButton, &QPushButton::clicked, this,
          [this] { run([&] { importPhotos(); }); });
  auto folderButton = new QPushButton("Folder…");
  folderButton->setToolTip(
      "Import folder and event subfolders (Ctrl+Shift+I)");
  connect(folderButton, &QPushButton::clicked, this,
          [this] { run([&] { importFolder(); }); });
  auto importRow = new QHBoxLayout;
  importRow->setSpacing(6);
  importRow->addWidget(importButton, 1);
  importRow->addWidget(folderButton);
  panel->addLayout(importRow);
  auto reviewButton = new QPushButton("Review && auto cull");
  reviewButton->setToolTip("Compare similar shots, check focus, rate and "
                           "organise events   •   Ctrl+Shift+B");
  panel->addWidget(reviewButton);
  auto fillButton = new QPushButton("▦   Auto fill placeholders");
  fillButton->setToolTip("Fill empty photo frames without rearranging the "
                         "design (Ctrl+Shift+F)");
  connect(fillButton, &QPushButton::clicked, this,
          [this] { run([&] { autoFill(); }); });
  panel->addWidget(fillButton);
  photos->setToolTip(
      "Drag photos onto a frame to replace or onto blank space to add.");
  search->setClearButtonEnabled(true);
  panel->addWidget(search);
  libraryFilter->addItems({"All photos", "Unused", "Favourites", "Placed",
                           "Kept", "Rejected", "Similar", "Soft", "4–5 stars",
                           "Unrated", "Eligible"});
  sortPhotos->addItems({"Import order", "Top rated", "Event", "Filename"});
  auto libraryTools = new QHBoxLayout;
  libraryFilter->setAccessibleName("Library filter");
  sortPhotos->setAccessibleName("Sort library");
  libraryTools->addWidget(libraryFilter);
  libraryTools->addWidget(sortPhotos);
  panel->addLayout(libraryTools);
  connect(sortPhotos, &QComboBox::currentIndexChanged, this,
          [this] { refresh(); });
  connect(libraryFilter, &QComboBox::currentIndexChanged, this,
          [this] { refresh(); });
  photos->setViewMode(QListView::IconMode);
  photos->setResizeMode(QListView::Adjust);
  photos->setGridSize({111, 125});
  photos->setMovement(QListView::Static);
  photos->setWordWrap(false);
  photos->setTextElideMode(Qt::ElideMiddle);
  panel->addWidget(photos, 1);
  panel->addWidget(info);
  auto ratings = new QHBoxLayout;
  ratings->setSpacing(3);
  for (int value = 0; value <= 5; ++value) {
    auto button = new QPushButton(value ? QString::number(value) + "★" : "–");
    button->setToolTip(value ? QString("Rate selection %1 stars").arg(value)
                             : "Clear rating");
    button->setStyleSheet("QPushButton{padding:5px 2px;}");
    ratings->addWidget(button);
    auto shortcut =
        new QShortcut(QKeySequence(QString::number(value)), photos);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut, &QShortcut::activated, button, &QPushButton::click);
    connect(button, &QPushButton::clicked, this,
            [this, value] { run([&] { rateLibrary(value); }); });
  }
  panel->addLayout(ratings);
  auto favorite = new QPushButton("★ Favourite");
  auto event = new QPushButton("Assign event…");
  auto tags = new QHBoxLayout;
  tags->addWidget(favorite);
  tags->addWidget(event);
  panel->addLayout(tags);
  photos->setSelectionMode(QAbstractItemView::ExtendedSelection);
  for (auto button : {favorite, event})
    connect(button, &QPushButton::clicked, this, [this, button, favorite] {
      run([&] {
        auto selected = photos->selectedItems();
        require(!selected.empty(), "Select library photos first.");
        QString tag;
        if (button != favorite) {
          bool ok;
          tag = QInputDialog::getText(this, "Wedding event",
                                      "Event name (blank clears)",
                                      QLineEdit::Normal, {}, &ok)
                    .trimmed();
          if (!ok)
            return;
        }
        edit(
            [&] {
              for (auto item : selected) {
                auto &a = b.assets[item->data(Qt::UserRole).toString()];
                if (button == favorite)
                  a.favorite = !a.favorite;
                else
                  a.event = tag;
              }
            },
            true);
      });
    });
  photos->setIconSize({96, 72});
  photos->setDragEnabled(true);
  photos->setDragDropMode(QAbstractItemView::DragOnly);
  photos->setDefaultDropAction(Qt::CopyAction);
  split->addWidget(left);
  auto viewport = new QWidget;
  auto stage = new QVBoxLayout(viewport);
  stage->setContentsMargins(0, 0, 0, 0);
  stage->setSpacing(0);
  auto context = new QWidget;
  context->setObjectName("context");
  auto quick = new QHBoxLayout(context);
  quick->setContentsMargins(10, 5, 10, 5);
  sheetName->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  quick->addWidget(sheetName, 1);
  flowStatus->setCheckable(true);
  flowStatus->setToolTip(
      "Open ranked suggestions or stop automatic reflow for this sheet.");
  quick->addWidget(flowStatus);
  quick->addWidget(cropQuick);
  cropQuick->setToolTip("Edit crop and zoom on the canvas (Ctrl+Shift+R)");
  stage->addWidget(context);
  stage->addWidget(canvas, 1);
  auto navigation = new QWidget;
  navigation->setObjectName("navigation");
  auto nav = new QHBoxLayout(navigation);
  nav->setSpacing(5);
  nav->setContentsMargins(10, 4, 10, 4);
  stage->addWidget(navigation);
  auto help = new ElidedLabel("Shift-click to add • Drag empty space to select");
  nav->addWidget(help, 1);
  connect(layers, &QListWidget::currentRowChanged, this, [this, help](int n) {
    int k = n < 0 ? 0 : rowKey(n);
    cropQuick->setVisible(canvas->canCrop(k));
    help->setText(
        k >= Spread::folderBase
            ? "Edges stretch • Shift frees corners • Ctrl+E exact values"
        : k < 0 && sheet().elements[-1 - k].type < 3
            ? "Double-click or F2 to type • Ctrl+E typography"
        : k > 0 && k < Spread::folderBase
            ? "Double-click to crop • Alt+Shift-drag to swap"
            : "Shift-click to add • Drag empty space to select");
  });
  auto cropBar = new QWidget;
  auto cropRow = new QHBoxLayout(cropBar);
  cropRow->setContentsMargins(10, 4, 10, 4);
  cropBar->setStyleSheet(
      "QWidget{background:#193e38;color:white} "
      "QPushButton{background:#315d54;padding:7px 10px;border-radius:4px} "
      "QPushButton:hover{background:#447669} "
      "QSlider::groove:horizontal{height:4px;background:#598078} "
      "QSlider::handle:horizontal{width:12px;margin:-5px "
      "0;border-radius:6px;background:#e0fff2}");
  cropRow->addWidget(new QLabel("<b>PHOTO CROP</b>"));
  auto cropSlider = new QSlider(Qt::Horizontal);
  cropSlider->setRange(100, 1000);
  cropSlider->setFocusPolicy(Qt::NoFocus);
  cropSlider->setAccessibleName("Photo zoom");
  cropSlider->setPageStep(25);
  connect(cropSlider, &QSlider::valueChanged, this,
          [this](int value) { canvas->centerZoom(value / 100.); });
  cropRow->addWidget(cropSlider, 1);
  auto cropPercent = new QLabel;
  cropPercent->setMinimumWidth(60);
  cropRow->addWidget(cropPercent);
  for (QString name : {"Reset", "Cancel", "Apply"}) {
    auto button = new QPushButton(name);
    button->setFocusPolicy(Qt::NoFocus);
    if (name == "Apply")
      button->setStyleSheet(
          "background:#b6e8d5;color:#13392f;font-weight:bold");
    connect(button, &QPushButton::clicked, this, [this, name] {
      if (name == "Reset")
        canvas->resetCrop();
      else
        canvas->finishCrop(name == "Apply");
    });
    cropRow->addWidget(button);
  }
  stage->addWidget(cropBar);
  cropBar->hide();
  auto swapButton = new QPushButton("⇄  Swap photos");
  swapButton->setFocusPolicy(Qt::NoFocus);
  swapButton->setCheckable(true);
  swapButton->setStyleSheet(
      "QPushButton:checked{background:#225b4d;color:white}");
  swapButton->setToolTip("Click two frames across tabs or spreads, or "
                         "Alt+Shift-drag on this sheet");
  nav->addWidget(swapButton);
  auto toggle = [this, nav](QString name, QString key, QString hint,
                            bool *value) {
    auto btn = new QPushButton(name);
    btn->setCheckable(true);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setToolTip(hint);
    btn->setStyleSheet("QPushButton{padding:5px 8px;border-radius:5px} "
                       "QPushButton:checked{background:#216151;color:white;"
                       "border-color:#216151} "
                       "QPushButton:hover{border-color:#70b6a2}");
    *value = QSettings("Omega", "Photobook Studio").value(key, true).toBool();
    btn->setChecked(*value);
    connect(btn, &QPushButton::toggled, this,
            [this, key, value](bool enabled) {
              *value = enabled;
              canvas->matches = {};
              canvas->update();
              QSettings("Omega", "Photobook Studio").setValue(key, enabled);
            });
    nav->addWidget(btn);
  };
  toggle("Smart guides", "smartGuides",
         "Show temporary alignments and equal spacing while dragging.",
         &canvas->smartGuides);
  toggle("Object snap", "objectSnap",
         "Snap to artwork, page edges and centers. Hold Alt during a drag to "
         "bypass.",
         &canvas->objectSnap);
  auto level = new QLabel("100%");
  level->setAlignment(Qt::AlignCenter);
  level->setFixedWidth(52);
  canvas->zoomChanged = [level](int percent) {
    level->setText(QString::number(percent) + "%");
  };
  for (QString label : {"−", "+", "Fit"}) {
    auto btn = new QPushButton(label);
    btn->setMinimumWidth(36);
    btn->setFocusPolicy(Qt::NoFocus);
    auto shortcut = label == "Fit" ? "Ctrl+0"
                    : label == "+" ? "Ctrl++"
                                   : "Ctrl+-";
    btn->setShortcut(QKeySequence(shortcut));
    btn->setToolTip(QString(label == "Fit" ? "Fit spread"
                            : label == "+" ? "Zoom in"
                                           : "Zoom out") +
                    "  " + shortcut);
    nav->addWidget(btn);
    if (label == "−")
      nav->addWidget(level);
    connect(btn, &QPushButton::clicked, this, [this, label] {
      if (label == "Fit")
        canvas->fit();
      else
        canvas->zoomTo(canvas->zoom * (label == "+" ? 1.25 : .8),
                       canvas->centerPoint());
      canvas->setFocus();
    });
  }
  split->addWidget(viewport);
  auto right = inspector;
  right->setObjectName("inspector");
  right->setMinimumWidth(272);
  auto papers = new QWidget;
  papers->setObjectName("papers");
  auto layerPage = new QWidget;
  layerPage->setObjectName("layersPage");
  ideas->setObjectName("ideas");
  right->addTab(ideas, "Layouts");
  right->addTab(papers, "Pages");
  right->addTab(layerPage, "Layers");
  right->tabBar()->setExpanding(true);
  auto filmstrip = new QVBoxLayout(papers);
  filmstrip->addWidget(new QLabel("<b>ALBUM PAGES</b>　 Drag to reorder"));
  pages->movable = [this](int a, int bIndex) {
    return canMoveSpread(b, a, bIndex);
  };
  pages->reorder = [this](int a, int to) {
    run([&] { reorderSpread(a, to); });
  };
  filmstrip->addWidget(pages, 2);
  addLayers(new QVBoxLayout(layerPage));
  ideas->reload = [this] {
    if (current >= 0 && inspector->currentWidget() == ideas)
      ideas->updateIdeas(b, canvas->sheet, chosenPhotos());
  };
  ideas->commit = [this](Spread next) {
    run([&] {
      require(next.id == sheet().id, "Select this layout again.");
      edit([&] { sheet() = next; });
    });
  };
  connect(right, &QTabWidget::currentChanged, this,
          [this] { ideas->schedule(true); });
  connect(photos, &QListWidget::itemSelectionChanged, this,
          [this] { ideas->schedule(false); });
  auto openIdeas = [this] {
    inspector->show();
    inspector->setCurrentWidget(ideas);
    ideas->reload();
  };
  connect(flowStatus, &QPushButton::clicked, this, [this, openIdeas] {
    flowStatus->setChecked(sheet().reflow);
    if (sheet().reflow)
      run([&] { edit([&] { sheet().reflow = false; }); });
    else
      openIdeas();
  });
  split->addWidget(right);
  pages->setWordWrap(true);
  pages->setSpacing(2);
  pages->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  split->setSizes({274, 856, 310});
  split->setStretchFactor(1, 1);
  connect(pages, &QListWidget::currentRowChanged, this, [&](int i) {
    if (i >= 0) {
      canvas->sheet = i;
      sheetChanged();
      canvas->fit();
      canvas->cancel();
      rebuildLayers();
      canvas->many.clear();
      canvas->folder = 0;
      canvas->selected = -1;
      canvas->element = -1;
      canvas->ghost = {};
      canvas->original = {};
      canvas->update();
    }
  });
  connect(search, &QLineEdit::textChanged, this, [&] { refresh(); });
  connect(photos, &QListWidget::itemDoubleClicked, this,
          [&] { run([&] { place(); }); });
  auto bar = addToolBar("Album");
  bar->setMovable(false);
  auto *brandWrap = new QWidget;
  auto *brandRow = new QHBoxLayout(brandWrap);
  brandRow->setContentsMargins(8, 0, 8, 0);
  brandRow->setSpacing(6);
  auto *brandIcon = new QLabel;
  brandIcon->setPixmap(QPixmap(":/assets/app_icon.png")
                           .scaled(22, 22, Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation));
  brandIcon->setFixedSize(22, 22);
  auto *brand = new QLabel("STUDIO");
  brand->setObjectName("brand");
  brand->setStyleSheet("padding:0;");
  brandRow->addWidget(brandIcon);
  brandRow->addWidget(brand);
  bar->addWidget(brandWrap);
  bar->addSeparator();
  bar->setIconSize({18, 18});
  bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  if (auto *ext = bar->findChild<QToolButton *>("qt_toolbar_ext_button")) {
    ext->setToolTip("More tools");
    ext->setMinimumWidth(24);
    ext->installEventFilter(new ToolbarOverflowFilter(bar, ext));
  }
  auto action = [&](QMenu *m, QString text, std::function<void()> fn,
                    QString shortcut = "", bool show = false) {
    auto a = m->addAction(text);
    if (!shortcut.isEmpty())
      a->setShortcut(QKeySequence(shortcut));
    connect(a, &QAction::triggered, this, [this, fn] { run(fn); });
    if (show) {
      a->setIcon(commandIcon(text));
      a->setIconVisibleInMenu(false);
      bar->addAction(a);
    }
  };
  auto fileMenu = menuBar()->addMenu("&File"),
       editMenu = menuBar()->addMenu("&Edit"),
       album = menuBar()->addMenu("&Album"),
       output = menuBar()->addMenu("&Export");
  action(
      fileMenu, "New",
      [&] {
        Book next;
        if (setupPage(this, next, true))
          load(next, {});
      },
      "Ctrl+N", true);
  connect(plus, &QPushButton::clicked, fileMenu->actions().last(),
          &QAction::trigger);
  action(
      fileMenu, "Open",
      [&] {
        auto paths = QFileDialog::getOpenFileNames(this, "Open albums", {},
                                                   "Albums (*.ophoto)");
        for (const auto &path : paths)
          run([&] {
            int i = findOpen(path);
            if (i >= 0)
              switchTo(i);
            else
              load(Book::open(path), path);
          });
      },
      "Ctrl+O", true);
  action(fileMenu, "Save", [&] { save(); }, "Ctrl+S", true);
  action(fileMenu, "Save as", [&] { save(true); }, "Ctrl+Shift+S");
  action(fileMenu, "Close album", [&] { closeTab(current); }, "Ctrl+W");
  action(
      fileMenu, "Next album",
      [&] { switchTo((current + 1) % tabs->count()); }, "Ctrl+Tab");
  action(
      fileMenu, "Previous album",
      [&] { switchTo((current + tabs->count() - 1) % tabs->count()); },
      "Ctrl+Shift+Tab");
  fileMenu->addSeparator();
  action(
      album, "Auto fill placeholders…", [this] { autoFill(); },
      "Ctrl+Shift+F");
  action(fileMenu, "Template manager…", [&] { useTemplate(); });
  connect(gallery, &QPushButton::clicked, fileMenu->actions().last(),
          &QAction::trigger);
  action(fileMenu, "Save album as template…", [&] { saveTemplate(); });
  fileMenu->addSeparator();
  action(fileMenu, "Import photos", [&] { importPhotos(); }, "Ctrl+I", true);
  action(fileMenu, "Import folder…", [&] { importFolder(); }, "Ctrl+Shift+I");
  fileMenu->actions().last()->setToolTip(
      "Import all photos from a folder and its event subfolders");
  action(
      album, "Review and auto cull…", [this] { reviewLibrary(); },
      "Ctrl+Shift+B");
  connect(reviewButton, &QPushButton::clicked, album->actions().last(),
          &QAction::trigger);
  action(editMenu, "Undo", [this] { historyStep(false); }, "Ctrl+Z", true);
  action(editMenu, "Redo", [this] { historyStep(true); }, "Ctrl+Y");
  action(
      album, "Indian weddings", [this] { useTemplate(true); }, "Ctrl+Shift+T",
      true);
  for (bool single : {true, false})
    action(
        album, single ? "Wedding templates" : "Auto design",
        [this, single] {
          Book source = b;
          if (single && sheet().frames.empty()) {
            auto selected = photos->selectedItems();
            require(!selected.empty(), "Select photos in the library first. "
                                       "Use Ctrl or Shift for several.");
            for (auto item : selected)
              source.sheets[canvas->sheet].frames.append(
                  Frame{item->data(Qt::UserRole).toString()});
          }
          auto proposal = designWedding(this, source, canvas->sheet, single);
          if (proposal)
            edit([&] { b = *proposal; }, !single);
        },
        single ? "Ctrl+T" : "Ctrl+Shift+D", !single);
  action(
      album, "Add spread",
      [&] {
        edit(
            [&] {
              canvas->sheet =
                  qMin(canvas->sheet + 1, int(b.sheets.size() - 1));
              b.sheets.insert(canvas->sheet, Spread{});
            },
            true);
      },
      "", true);
  action(album, "Lock / unlock",
         [&] { edit([&] { sheet().locked = !sheet().locked; }, true); });
  action(album, "Review school roster", [&] {
    auto path = QFileDialog::getOpenFileName(
        this, "Columns: id,name,photo,class", {}, "Roster (*.csv *.xlsx)");
    if (path.isEmpty())
      return;
    auto proposed = b.roster(path);
    QStringList matches;
    for (auto &s : proposed)
      for (auto &f : s.frames)
        matches << s.title + "   /   " + f.caption + "   →   " +
                       b.assets.constFind(f.asset)->name;
    QDialog dialog(this);
    dialog.resize(600, 520);
    dialog.setWindowTitle("Review matches before adding locked spreads");
    QVBoxLayout layout(&dialog);
    QListWidget list;
    list.addItems(matches);
    layout.addWidget(&list);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec())
      edit(
          [&] {
            canvas->sheet = b.sheets.size() - 1;
            for (auto &s : proposed)
              b.sheets.insert(b.sheets.size() - 1, s);
          },
          true);
  });
  for (int step : {-1, 1})
    action(album, step < 0 ? "Move earlier" : "Move later",
           [&, step] { reorderSpread(canvas->sheet, canvas->sheet + step); });
  action(album, "Remove spread", [&] {
    edit([&] {
      require(canvas->sheet > 0 && canvas->sheet < b.sheets.size() - 1 &&
                  b.sheets.size() > 3,
              "Keep both covers and one spread");
      b.sheets.removeAt(canvas->sheet);
    });
  });
  action(
      editMenu, "Title",
      [&] {
        bool ok;
        require(!sheet().fixed(0), "Unlock the title layer first.");
        auto text =
            QInputDialog::getText(this, "Sheet title", "Text",
                                  QLineEdit::Normal, sheet().title, &ok);
        if (ok)
          edit([&] { sheet().title = text; });
      },
      "", true);
  action(album, "Play slideshow", [this] { showPreview(true); }, "F5");
  action(album, "Full-screen preview", [this] { showPreview(); }, "F11");
  connect(previewButton, &QPushButton::clicked, album->actions().last(),
          &QAction::trigger);
  action(
      editMenu, "Swap photos", [this] { canvas->setSwap(!canvas->swapping); },
      "Ctrl+Shift+X");
  connect(swapButton, &QPushButton::clicked, editMenu->actions().last(),
          &QAction::trigger);
  action(
      editMenu, "Crop on canvas",
      [this] {
        require(canvas->canCrop(canvas->key()),
                "Select a visible, unlocked photo first.");
        canvas->beginCrop(canvas->key());
      },
      "Ctrl+Shift+R");
  connect(cropQuick, &QPushButton::clicked, editMenu->actions().last(),
          &QAction::trigger);
  action(editMenu, "Crop / caption", [&] { crop(); }, "", true);
  action(output, "Binding & CMYK production…", [&] { pressDialog(this, b); });
  action(output, "Client proofing flipbook (HTML)…",
         [this] { exportClientProof(); });
  action(output, "Import client review notes…",
         [this] { importClientReview(); });
  action(album, "Client review notes…", [this] { showClientNotes(); });
  for (bool all : {false, true})
    action(
        editMenu,
        all ? "Face-aware crop • album…" : "Face-aware crop • selection",
        [this, all] {
          if (!all)
            require(!sheet().locked && !sheet().blocked(frame().layer) &&
                        !frame().pinned,
                    "Unlock the sheet and unpin the frame first.");
          Book proposed = b;
          int found = 0, missed = 0, risk = 0;
          QList<int> changedSheets;
          QSet<int> risks;
          bool done = runBackground(
              this, "Finding faces offline…", b.sheets.size(),
              [&](const std::function<bool(int, int)> &report) {
                for (int i = 0; i < b.sheets.size(); i++) {
                  if (!report(i, b.sheets.size()))
                    return;
                  auto &s = proposed.sheets[i];
                  if (s.locked || (!all && i != canvas->sheet))
                    continue;
                  for (int j = 0; j < s.frames.size(); j++) {
                    auto &f = s.frames[j];
                    if (s.blocked(f.layer) || f.pinned ||
                        (!all && j != canvas->selected))
                      continue;
                    if (all && (f.x != .5 || f.y != .5 || f.zoom != 1))
                      continue;
                    auto &a = b.assets.constFind(f.asset).value();
                    auto faces = cachedDetectFaces(f.asset, a.proxy);
                    if (faces.empty()) {
                      missed++;
                      continue;
                    }
                    if (changedSheets.empty() || changedSheets.last() != i)
                      changedSheets << i;
                    found++;
                    if (!positionFaces(f, a.pixels, faces,
                                       b.span(i) > b.width ? b.width : 0)) {
                      risk++;
                      risks << i;
                    }
                  }
                }
                report(b.sheets.size(), b.sheets.size());
              });
          if (!done)
            return;
          if (!found) {
            QMessageBox::information(
                this, "Face-aware crop",
                "No faces detected in eligible frames. Try manual cropping.");
            return;
          }
          QDialog review(this);
          review.setWindowTitle("Review face-aware crops");
          QVBoxLayout layout(&review);
          QComboBox list;
          layout.addWidget(&list);
          for (auto i : changedSheets)
            list.addItem(QString("Sheet %1%2")
                             .arg(i + 1)
                             .arg(risks.contains(i)
                                      ? "   •   Check fold or clipping"
                                      : ""));
          QLabel preview;
          layout.addWidget(&preview);
          QLabel message(
              QString("Original     /     Proposed    •    %1 frames with "
                      "faces, %2 with no detection, %3 at risk.\nCheck "
                      "masks, captions and folds manually. Apply all "
                      "proposals as one undoable edit?")
                  .arg(found)
                  .arg(missed)
                  .arg(risk));
          layout.addWidget(&message);
          auto showPair = [&](int row) {
            int i = changedSheets[row];
            int w = b.span(i), h = b.height;
            QSize size = QSize(w, h).scaled(430, 390, Qt::KeepAspectRatio);
            QPixmap pair(2 * size.width() + 16, size.height());
            pair.fill(QColor("#d9dfdc"));
            QPainter p(&pair);
            for (int side : {0, 1}) {
              p.save();
              p.translate(side * (size.width() + 16), 0);
              p.scale(double(size.width()) / w, double(size.height()) / h);
              (side ? proposed : b).draw(p, i, true);
              if (w > b.width) {
                p.setPen(QPen(Qt::gray, 0, Qt::DashLine));
                p.drawLine(b.width, 0, b.width, h);
              }
              p.restore();
            }
            p.end();
            preview.setPixmap(pair);
          };
          connect(&list, &QComboBox::currentIndexChanged, &review, showPair);
          showPair(0);
          QDialogButtonBox buttons(QDialogButtonBox::Apply |
                                   QDialogButtonBox::Cancel);
          layout.addWidget(&buttons);
          connect(buttons.button(QDialogButtonBox::Apply),
                  &QPushButton::clicked, &review, &QDialog::accept);
          connect(&buttons, &QDialogButtonBox::rejected, &review,
                  &QDialog::reject);
          if (review.exec() == QDialog::Accepted)
            edit([&] { b = proposed; }, true);
        });
  action(editMenu, "Pin / unpin frame", [&] {
    edit([&] {
      require(!sheet().blocked(frame().layer), "Unlock this layer first.");
      frame().pinned = !frame().pinned;
    });
  });
  action(
      editMenu, "Remove selection",
      [&] {
        if (!canvas->many.empty()) {
          removeMany();
          return;
        }
        edit([&] {
          require(!sheet().fixed(canvas->key()), "Unlock this layer first.");
          if (canvas->element >= 0) {
            sheet().elements.removeAt(canvas->element);
            return;
          }
          require(!sheet().blocked(frame().layer) && !frame().pinned,
                  "Unpin first");
          sheet().frames.removeAt(canvas->selected);
          sheet().layout.clear();
          reflowSheet(b, canvas->sheet);
        });
      },
      "Del");
  action(
      output, "Preflight",
      [&] {
        auto warnings = b.check();
        QMessageBox box(QMessageBox::Information, "Proof checks",
                        warnings.empty()
                            ? "No blank sheets or low-resolution frames. "
                              "Press checks pending."
                            : warnings.join("\n"),
                        QMessageBox::Ok, this);
        if (auto grid = qobject_cast<QGridLayout *>(box.layout()))
          grid->addItem(
              new QSpacerItem(340, 0, QSizePolicy::Minimum,
                              QSizePolicy::Expanding),
              grid->rowCount(), 0, 1, grid->columnCount());
        box.exec();
      },
      "", true);
  action(output, "Proof PDF", [this] { exportProofPdf(); }, "Ctrl+P", true);
  action(output, "RGB single pages (300 ppi)", [this] { exportLab(true); });
  action(output, "RGB spreads (300 ppi)", [this] { exportLab(false); });
  auto design = menuBar()->addMenu("&Design");
  action(
      design, "Assets",
      [this] {
        Book next = b;
        auto ids = canvas->ids();
        int index = canvas->sheet;
        if (assetGallery(this, next, index, ids)) {
          bool added =
              next.sheets[index].elements.size() > sheet().elements.size();
          edit([&] { b = next; });
          if (added)
            focusLayer(-int(sheet().elements.size()));
          else
            canvas->selectIds(ids);
        }
      },
      "Ctrl+Shift+W", true);
  design->actions().last()->setToolTip(
      "Wedding design assets — backgrounds, textures, photo masks, frames, "
      "borders and clipart");
  auto workspace = menuBar()->addMenu("&Workspace");
  action(workspace, "Smart layouts", openIdeas, "Ctrl+R");
  auto commands = new QPushButton("Find command    Ctrl+K");
  row->insertWidget(3, commands);
  action(workspace, "Find command", [this] { findCommand(this); }, "Ctrl+K");
  connect(commands, &QPushButton::clicked, workspace->actions().last(),
          &QAction::trigger);
  action(
      workspace, "Focus mode",
      [left, right] {
        bool show = left->isHidden() || right->isHidden();
        left->setVisible(show);
        right->setVisible(show);
      },
      "F8");
  action(
      workspace, "Toggle library",
      [left] { left->setVisible(left->isHidden()); }, "F6");
  action(
      workspace, "Toggle inspector",
      [right] { right->setVisible(right->isHidden()); }, "F7");
  action(
      workspace, "Switch light / dark",
      [this, appearance] {
        bool dark = !canvas->dark;
        appearance(dark);
        QSettings("Omega", "Photobook Studio").setValue("dark", dark);
      },
      "F9");
  auto themeButton = new QPushButton("◐  Theme");
  row->addWidget(themeButton);
  connect(themeButton, &QPushButton::clicked, workspace->actions().last(),
          &QAction::trigger);
  workspace->addSeparator();
  auto proofAction = workspace->addAction("CMYK soft proof");
  proofAction->setCheckable(true);
  proofAction->setShortcut(QKeySequence("Ctrl+Alt+Y"));
  auto gamutAction = workspace->addAction("Out-of-gamut warning");
  gamutAction->setCheckable(true);
  gamutAction->setShortcut(QKeySequence("Ctrl+Shift+Y"));
  auto ensureProofProfile = [this]() -> bool {
    if (canvas->proofIcc.isEmpty() || !QFileInfo::exists(canvas->proofIcc))
      canvas->proofIcc = defaultCmykProfile();
    if (canvas->proofIcc.isEmpty()) {
      QString f = QFileDialog::getOpenFileName(this, "CMYK soft-proof profile",
                                               {}, "ICC (*.icc *.icm)");
      if (f.isEmpty())
        return false;
      canvas->proofIcc = f;
      QSettings("Omega", "Photobook Studio").setValue("softProofIcc", f);
    }
    return true;
  };
  connect(proofAction, &QAction::toggled, this,
          [this, proofAction, gamutAction, ensureProofProfile](bool on) {
            if (on && !ensureProofProfile()) {
              QSignalBlocker b(proofAction);
              proofAction->setChecked(false);
              return;
            }
            canvas->softProof = on;
            if (!on && gamutAction->isChecked()) {
              QSignalBlocker b(gamutAction);
              gamutAction->setChecked(false);
              canvas->gamutWarning = false;
            }
            canvas->update();
            statusBar()->showMessage(
                on ? "CMYK soft proof on  •  " +
                         QFileInfo(canvas->proofIcc).fileName()
                   : "CMYK soft proof off",
                5000);
          });
  connect(gamutAction, &QAction::toggled, this,
          [this, proofAction, gamutAction, ensureProofProfile](bool on) {
            if (on && !ensureProofProfile()) {
              QSignalBlocker b(gamutAction);
              gamutAction->setChecked(false);
              return;
            }
            canvas->gamutWarning = on;
            if (on && !proofAction->isChecked()) {
              QSignalBlocker b(proofAction);
              proofAction->setChecked(true);
              canvas->softProof = true;
            }
            canvas->update();
          });
  action(workspace, "Choose soft-proof ICC profile…", [this] {
    QString f = QFileDialog::getOpenFileName(this, "CMYK soft-proof profile",
                                             {}, "ICC (*.icc *.icm)");
    if (f.isEmpty())
      return;
    canvas->proofIcc = f;
    QSettings("Omega", "Photobook Studio").setValue("softProofIcc", f);
    canvas->update();
    statusBar()->showMessage("Soft-proof profile: " + QFileInfo(f).fileName(),
                             5000);
  });
  for (auto a : bar->actions()) {
    if (a->text() == "Title" || a->text() == "Crop / caption" ||
        a->text() == "Import photos")
      bar->removeAction(a);
    if (a->text() == "Auto design" || a->text() == "Preflight")
      bar->insertSeparator(a);
  }
  bar->addSeparator();
  QList<QAction *> toolActions;
  auto addIconTool = [&](QAction *a) {
    bar->addAction(a);
    if (auto *btn = qobject_cast<QToolButton *>(bar->widgetForAction(a)))
      btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
    toolActions << a;
  };
  auto tool = [&](QString name, QString, std::function<void()> fn,
                  QString key = "") {
    action(design, name, fn, key);
    auto a = design->actions().last();
    a->setIcon(toolIcon(name));
    a->setIconVisibleInMenu(false);
    a->setToolTip(key.isEmpty() ? name : name + " (" + key + ")");
    addIconTool(a);
  };
  auto chooseLayout = [this](int tab) {
    require(tab != 1 || b.span(canvas->sheet) > b.width,
            "Choose an interior spread first.");
    Book next = b;
    if (layoutPicker(this, next, canvas->sheet, chosenPhotos(), tab,
                     canvas->selected))
      edit([&] { b = next; });
  };
  tool("Page layouts", "▦", [chooseLayout] { chooseLayout(0); }, "Ctrl+L");
  action(
      design, "One photo across full spread…",
      [chooseLayout] { chooseLayout(1); }, "Ctrl+Shift+P");
  action(
      design, "Masonry grid…", [chooseLayout] { chooseLayout(2); },
      "Ctrl+Shift+M");
  action(
      design, "Creative grids…", [chooseLayout] { chooseLayout(3); },
      "Ctrl+Shift+J");
  tool("Align", "⇥", [this] { arrange(); }, "Ctrl+Shift+A");
  editMenu->addSeparator();
  auto clipboardAction = [&](QString label, QString shortcut,
                             QStyle::StandardPixmap icon,
                             std::function<void()> fn) {
    action(editMenu, label, fn, shortcut);
    auto a = editMenu->actions().last();
    a->setIcon(style()->standardIcon(icon));
    return a;
  };
  auto copyAction = clipboardAction("Copy", "Ctrl+C", QStyle::SP_FileIcon,
                                    [this] { copySelection(); });
  pasteAction =
      clipboardAction("Paste", "Ctrl+V", QStyle::SP_DialogOpenButton, [this] {
        if (clipboard)
          pasteSelection(*clipboard);
      });
  pasteHere = clipboardAction("Paste in place", "Ctrl+Shift+V",
                              QStyle::SP_ArrowDown, [this] {
                                if (clipboard)
                                  pasteSelection(*clipboard, true);
                              });
  pasteAction->setEnabled(false);
  pasteHere->setEnabled(false);
  for (auto a : {copyAction, pasteAction}) {
    QPixmap icon(48, 48);
    icon.fill(Qt::transparent);
    QPainter p(&icon);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(2, 2);
    p.setPen(
        QPen(Qt::white, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (a == copyAction) {
      p.drawRoundedRect(QRectF(8, 8, 12, 13), 2, 2);
      p.drawPolyline(QPolygonF{{5, 16}, {3, 16}, {3, 3}, {15, 3}, {15, 5}});
    } else {
      p.drawRoundedRect(QRectF(8, 2, 8, 4), 1, 1);
      p.drawPolyline(
          QPolygonF{{7, 4}, {4, 4}, {4, 21}, {20, 21}, {20, 4}, {17, 4}});
      p.drawLine(8, 11, 16, 11);
      p.drawLine(8, 15, 14, 15);
    }
    p.end();
    a->setIcon(QIcon(icon));
  }
  copyAction->setToolTip("Copy artwork to use on another spread (Ctrl+C)");
  pasteAction->setToolTip(
      "Paste into this album (Ctrl+V) • Paste in place (Ctrl+Shift+V)");
  addIconTool(copyAction);
  addIconTool(pasteAction);
  auto inspect = [this](int insert) {
    if (insert < 0 && !canvas->many.empty()) {
      auto ids = canvas->many;
      auto changed = selectionDialog(this, b, canvas->sheet, ids);
      if (changed) {
        edit([&] { sheet() = *changed; });
        canvas->selectIds(ids);
      }
      return;
    }
    if (insert < 0 && canvas->folder) {
      int folder = canvas->folder;
      auto source = canvas->groupBox();
      require(source.isValid() && !sheet().fixed(folder),
              "Select a visible, unlocked folder with artwork.");
      QDialog dialog(this);
      dialog.setWindowTitle("Transform group");
      QFormLayout form(&dialog);
      QCheckBox linked("Keep proportions");
      linked.setChecked(true);
      QDoubleSpinBox scale, heightScale, turn;
      heightScale.setRange(1, 1000);
      heightScale.setValue(100);
      heightScale.setSuffix(" %");
      heightScale.setEnabled(false);
      scale.setRange(1, 1000);
      scale.setValue(100);
      scale.setSuffix(" %");
      turn.setRange(-360, 360);
      turn.setSuffix("°");
      turn.setSingleStep(15);
      form.addRow("Width", &scale);
      form.addRow("Height", &heightScale);
      form.addRow(&linked);
      connect(&linked, &QCheckBox::toggled, &dialog, [&](bool on) {
        heightScale.setEnabled(!on);
        if (on)
          heightScale.setValue(scale.value());
      });
      connect(&scale, &QDoubleSpinBox::valueChanged, &dialog,
              [&](double value) {
                if (linked.isChecked())
                  heightScale.setValue(value);
              });
      form.addRow("Rotate clockwise by", &turn);
      QLabel previewImage;
      previewImage.setFixedSize(330, 176);
      previewImage.setAlignment(Qt::AlignCenter);
      previewImage.setStyleSheet("background:#dae5e0;border-radius:6px");
      form.addRow(&previewImage);
      QLabel dimensions;
      form.addRow(&dimensions);
      QDialogButtonBox buttons(QDialogButtonBox::Ok |
                               QDialogButtonBox::Cancel);
      buttons.button(QDialogButtonBox::Ok)->setText("Apply");
      form.addRow(&buttons);
      connect(&buttons, &QDialogButtonBox::accepted, &dialog,
              &QDialog::accept);
      connect(&buttons, &QDialogButtonBox::rejected, &dialog,
              &QDialog::reject);
      QRect target;
      auto preview = [&] {
        int width = qMax(1, qRound(source.width() * scale.value() / 100.));
        target = QRect(
            0, 0, width,
            qMax(1, qRound(source.height() * heightScale.value() / 100.)));
        target.moveCenter(source.center());
        auto ok = buttons.button(QDialogButtonBox::Ok);
        try {
          auto result = transformFolder(sheet(), folder, target, turn.value(),
                                        canvas->paper());
          auto bounds = folderBounds(result, folder);
          Book sample = b;
          sample.sheets[canvas->sheet] = result;
          previewImage.setPixmap(
              thumbnail(sample, canvas->sheet, {316, 162}));
          dimensions.setText(
              QString("Centered   •   %1 × %2 %3")
                  .arg(bounds.width() / factor(b.unit), 0, 'f', 2)
                  .arg(bounds.height() / factor(b.unit), 0, 'f', 2)
                  .arg(units[b.unit]));
          ok->setEnabled(true);
        } catch (const std::exception &e) {
          previewImage.clear();
          dimensions.setText(QString::fromUtf8(e.what()));
          ok->setEnabled(false);
        }
      };
      for (auto field : {&scale, &heightScale, &turn})
        connect(field, &QDoubleSpinBox::valueChanged, &dialog, preview);
      preview();
      if (dialog.exec() == QDialog::Accepted)
        canvas->moveGroup(folder, target, turn.value());
      return;
    }
    Book next = b;
    if (properties(this, next, canvas->sheet, canvas->selected,
                   canvas->element, insert)) {
      int k = insert >= 0 ? -int(next.sheets[canvas->sheet].elements.size())
                          : canvas->key();
      if (insert >= 0) {
        auto &s = next.sheets[canvas->sheet];
        auto order = s.stack(true);
        order.removeAll(k);
        order << k;
        for (int j = 0; j < order.size(); j++)
          s.layer(order[j]).z = j;
      }
      edit([&] { b = next; });
      focusLayer(k);
    }
  };
  tool("Text", "T", [inspect] { inspect(0); });
  tool("Shapes", "◯", [inspect] { inspect(3); });
  tool("Properties / opacity", "◐", [inspect] { inspect(-1); }, "Ctrl+E");
  action(
      design, "Edit text on canvas",
      [this] {
        canvas->beginText();
        require(canvas->typing,
                "Select an unlocked, visible text box first.");
      },
      "F2");
  canvas->textMode = [this, left, right, bar, help, strip, context,
                      swapButton](bool active) {
    swapButton->setEnabled(!active);
    context->setEnabled(!active);
    strip->setEnabled(!active);
    left->setEnabled(!active);
    right->setEnabled(!active);
    menuBar()->setEnabled(!active);
    bar->setEnabled(!active);
    help->setText(
        active ? "Ctrl+Enter to apply   •   Esc to cancel"
               : "Shift-click to add   •   Drag empty space to select");
    if (active)
      statusBar()->showMessage("Editing text    •    Ctrl+B bold    •    "
                               "Ctrl+I italic    •    Ctrl+U underline");
    else
      statusBar()->clearMessage();
  };
  canvas->swapClick = [this](int id) { run([&] { pickSwap(id); }); };
  canvas->swapMode = [this, swapButton, help](bool active) {
    swapButton->setChecked(active);
    if (!active) {
      pending.reset();
      swapNotice->hide();
    }
    if (active) {
      help->setText("Click a photo or drag to swap");
      statusBar()->showMessage("Click two photos across spreads or tabs, or "
                               "drag within a spread. Crops and "
                               "captions move with the photos.");
    } else {
      help->setText("Double-click to crop   •   Shift-click to add");
      statusBar()->clearMessage();
    }
  };
  canvas->swapPhotos = [this](int from, int to) {
    run([&] {
      edit([&] { swapFramePhotos(sheet(), from, to); });
      canvas->selectIds({to});
      statusBar()->showMessage("Photos swapped   •   Ctrl+Z to undo", 4500);
    });
  };
  canvas->cropMode = [this, cropBar, navigation](bool active) {
    canvas->textMode(active);
    navigation->setVisible(!active);
    cropBar->setVisible(active);
    if (active)
      statusBar()->showMessage(
          "Crop photo   •   Drag to reposition   •   Wheel to zoom   •   "
          "Enter to apply   •   Esc to cancel");
  };
  canvas->cropLevel = [cropSlider, cropPercent](int percent) {
    QSignalBlocker block(cropSlider);
    cropSlider->setValue(percent);
    cropPercent->setText(QString::number(percent) + "%");
  };
  canvas->commitCrop = [this](int id, Frame draft) {
    run([&] {
      edit([&] {
        require(canvas->canCrop(id) && sheet().frames[id - 1].id == draft.id,
                "Select an editable photo.");
        sheet().frames[id - 1] = draft;
      });
      canvas->selectIds({id});
      statusBar()->showMessage("Crop applied   •   Ctrl+Z to undo", 4000);
    });
  };
  canvas->saveText = [this](int id, const Element &draft) {
    run([&] {
      edit([&] {
        require(id < 0 && !sheet().fixed(id),
                "Unlock this text layer first.");
        sheet().elements[-1 - id] = draft;
      });
      focusLayer(id);
    });
  };
  canvas->inspect = [this, inspect] { run([&] { inspect(-1); }); };
  canvas->moveGroup = [this](int folder, QRect target, double angle) {
    run([&] {
      edit([&] {
        sheet() =
            transformFolder(sheet(), folder, target, angle, canvas->paper());
      });
      focusLayer(folder);
    });
  };
  canvas->moveItem = [this](QRect r, double angle) {
    run([&] {
      int k = canvas->key();
      if (!k)
        return;
      edit([&] {
        auto &s = sheet();
        require(!s.fixed(k), "Unlock layer first.");
        if (k < 0)
          s.elements[-k - 1].rect = r;
        else
          s.frames[k - 1].rect = r;
        s.layer(k).angle = angle;
      });
      focusLayer(k);
    });
  };
  tool(
      "Grid / units", "▥",
      [&] {
        Book next = b;
        if (setupPage(this, next, false))
          edit([&] { b = next; }, true);
      },
      "Ctrl+G");
  tool(
      "Grid on/off", "⊞", [&] { edit([&] { b.grid = !b.grid; }, true); },
      "G");
  tool(
      "Guides", "⌗", [&] { edit([&] { b.guides = !b.guides; }, true); },
      "Ctrl+;");
  canvas->guideChange = [this](int index, QLineF g) {
    run([&] {
      edit([&] {
        auto &ls = sheet().lines;
        if (g.isNull()) {
          if (index >= 0)
            ls.removeAt(index);
          return;
        }
        require(index >= 0 || ls.size() < 256, "Guide limit reached");
        auto center = canvas->project(QRectF(canvas->paper()).center(), g);
        require(canvas->paper()
                    .adjusted(-b.width, -b.height, b.width, b.height)
                    .contains(center.toPoint()),
                "Keep guides close to the sheet.");
        auto direction = g.unitVector().p2() - g.p1();
        g = QLineF(center, center + direction * 10000);
        if (index < 0)
          ls << g;
        else
          ls[index] = g;
        b.guides = true;
      });
    });
  };
  tool("Add guide", "╱", [&] {
    QDialog d(this);
    d.setWindowTitle("Add a guide");
    QFormLayout form(&d);
    QDoubleSpinBox x, y, a;
    for (auto spin : {&x, &y}) {
      spin->setDecimals(4);
      spin->setSuffix(" " + units[b.unit]);
    }
    x.setMaximum(b.span(canvas->sheet) / factor(b.unit));
    y.setMaximum(b.height / factor(b.unit));
    x.setValue(x.maximum() / 2);
    y.setValue(y.maximum() / 2);
    a.setRange(-180, 180);
    a.setSuffix("°");
    form.addRow("Position X", &x);
    form.addRow("Position Y", &y);
    form.addRow("Angle clockwise", &a);
    form.addRow(new QLabel("Drag from rulers for straight guides.\nCtrl-drag "
                           "for any angle. Right-click to delete."));
    QDialogButtonBox controls(QDialogButtonBox::Ok |
                              QDialogButtonBox::Cancel);
    form.addRow(&controls);
    connect(&controls, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&controls, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec()) {
      QPointF pt(x.value() * factor(b.unit), y.value() * factor(b.unit));
      canvas->guideChange(
          -1, QLineF::fromPolar(10000, -a.value()).translated(pt));
    }
  });
  action(
      design, "Select all editable artwork",
      [this] {
        QList<int> ids;
        for (int id : sheet().stack())
          if (id && !sheet().fixed(id) && !sheet().hidden(sheet().layer(id)))
            ids << id;
        canvas->selectIds(ids);
      },
      "Ctrl+A");
  action(design, "Clear sheet guides",
         [&] { edit([&] { sheet().lines.clear(); }); });
  action(
      design, "Group selected layers", [this] { layerAction("Group"); },
      "Ctrl+Shift+G");
  action(
      design, "Ungroup folder", [this] { layerAction("Ungroup"); },
      "Ctrl+Shift+U");
  action(design, "Move selection to folder…",
         [this] { layerAction("Move to"); });
  action(
      design, "Duplicate selected layer", [this] { layerAction("Copy"); },
      "Ctrl+D");
  action(
      design, "Show / hide layer", [this] { layerAction("Visible"); },
      "Ctrl+Shift+H");
  action(
      design, "Lock / unlock layer", [this] { layerAction("Lock"); },
      "Ctrl+Shift+L");
  for (auto a : toolActions) {
    if (a->text() == "Page layouts" || a->text() == "Properties / opacity" ||
        a->text() == "Align") {
      auto btn =
          new QPushButton(a->text() == "Properties / opacity" ? "Properties"
                          : a->text() == "Page layouts"       ? "Grids"
                                                              : a->text());
      btn->setToolTip(a->text() + "   " + a->shortcut().toString());
      quick->addWidget(btn);
      connect(btn, &QPushButton::clicked, a, &QAction::trigger);
      bar->removeAction(a);
    }
  }
  auto timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, [&] {
    for (int i = 0; i < docs.size(); ++i) {
      Document &doc = i == current ? static_cast<Document &>(*this) : docs[i];
      if (doc.dirty && doc.needsRecovery)
        try {
          doc.b.save(doc.recovery);
          doc.needsRecovery = false;
        } catch (...) {
          statusBar()->showMessage(
              "Recovery failed. Save " +
              (doc.file.isEmpty() ? doc.name : doc.file) + " now.");
        }
    }
  });
  timer->start(60000);
  if (!QCoreApplication::arguments().contains("--smoke")) {
    for (auto info :
         QDir(dir).entryInfoList({"recovery.ophoto", "recovery-*.ophoto"},
                                 QDir::Files, QDir::Time)) {
      auto path = info.absoluteFilePath();
      auto choice = QMessageBox::question(
          this, "Recovery",
          "Restore autosave from " + info.lastModified().toString() + "?",
          QMessageBox::Yes | QMessageBox::Discard | QMessageBox::Cancel);
      if (choice == QMessageBox::Yes)
        run([&] {
          load(Book::open(path), {},
               "Recovered " + info.lastModified().toString("hh-mm-ss"), path);
        });
      else if (choice == QMessageBox::Discard)
        QFile::remove(path);
    }
  }
  for (const auto &arg : QCoreApplication::arguments().mid(1)) {
    if (arg.startsWith('-'))
      continue;
    QFileInfo info(arg);
    if (info.exists() && info.isFile() &&
        (arg.endsWith(".ophoto", Qt::CaseInsensitive) ||
         arg.endsWith(".otemplate", Qt::CaseInsensitive))) {
      const QString path = info.absoluteFilePath();
      run([&] {
        int i = findOpen(path);
        if (i >= 0)
          switchTo(i);
        else
          load(Book::open(path), path);
      });
    }
  }
  auto *helpMenu = menuBar()->addMenu("&Help");
  action(helpMenu, "Check for updates…", [this] { checkForUpdates(this, false); });
  auto *autoUpdateAct = helpMenu->addAction("Auto-check for updates on startup");
  autoUpdateAct->setCheckable(true);
  const bool autoUpdateOn =
      QSettings("Omega", "Photobook Studio").value("autoUpdate", true).toBool();
  autoUpdateAct->setChecked(autoUpdateOn);
  connect(autoUpdateAct, &QAction::toggled, this, [](bool on) {
    QSettings("Omega", "Photobook Studio").setValue("autoUpdate", on);
  });
  helpMenu->addSeparator();
  action(helpMenu, "About Omega Photobook Studio…",
         [this] { showAboutDialog(this); });
  if (current < 0)
    load(Book(), {});
  if (!QCoreApplication::arguments().contains("--smoke") && autoUpdateOn)
    QTimer::singleShot(3500, this, [this] { checkForUpdates(this, true); });
}

int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setApplicationName("Omega Photobook Studio");
  app.setOrganizationName("Omega Offset Printers");
#ifdef OMEGA_APP_VERSION
  app.setApplicationVersion(OMEGA_APP_VERSION);
#endif
  app.setWindowIcon(QIcon(":/assets/app_icon.png"));
  Studio w;
  if (app.arguments().contains("--smoke") &&
      qEnvironmentVariableIsSet("OMEGA_UI_TEST") &&
      QFile::exists("layers.ophoto")) {
    try {
      w.smokeLayers("layers.ophoto");
    } catch (std::exception &e) {
      qCritical() << e.what();
      return 1;
    }
  }
  w.show();
  if (app.arguments().contains("--smoke") &&
      qEnvironmentVariableIsSet("OMEGA_UI_TEST"))
    QTimer::singleShot(200, &w, [&] { w.grab().save("studio.png"); });
  if (app.arguments().contains("--smoke"))
    QTimer::singleShot(350, &app, &QApplication::quit);
  return app.exec();
}
