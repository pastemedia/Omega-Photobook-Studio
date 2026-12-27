#include "designer.h"
#include "production.h"
#include "tools_ui.h"
#include <QtWidgets>
static QIcon commandIcon(const QString &name) {
  QPixmap icon(48, 48);
  icon.fill(Qt::transparent);
  QPainter p(&icon);
  p.scale(2., 2.);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(
      QPen(QColor("#d5eee4"), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  auto line = [&](int x, int y, int a, int b) { p.drawLine(x, y, a, b); };
  if (name == "New") {
    p.drawRoundedRect(5, 2, 14, 20, 2, 2);
    line(9, 12, 15, 12);
    line(12, 9, 12, 15);
  }
  if (name == "Open") {
    p.drawPolygon(
        QPolygon{{2, 5}, {9, 5}, {12, 8}, {21, 8}, {21, 19}, {2, 19}});
    line(3, 11, 21, 11);
  }
  if (name == "Save") {
    p.drawRoundedRect(3, 3, 18, 18, 2, 2);
    p.drawRect(7, 3, 9, 6);
    p.drawRect(7, 14, 10, 7);
  }
  if (name == "Import photos") {
    p.drawRoundedRect(2, 4, 20, 16, 2, 2);
    p.drawEllipse(6, 7, 3, 3);
    p.drawPolyline(QPolygon{{3, 18}, {9, 13}, {12, 16}, {17, 10}, {22, 15}});
  }
  if (name == "Undo") {
    line(3, 9, 8, 4);
    line(3, 9, 8, 14);
    line(3, 9, 15, 9);
    p.drawArc(9, 9, 12, 12, -90 * 16, 180 * 16);
  }
  if (name == "Wedding templates") {
    p.drawRoundedRect(2, 5, 20, 14, 1, 1);
    line(12, 5, 12, 19);
    line(12, 12, 22, 12);
  }
  if (name == "Auto design") {
    line(4, 20, 16, 8);
    line(10, 4, 10, 9);
    line(7, 6, 13, 6);
    line(18, 12, 18, 18);
    line(15, 15, 21, 15);
  }
  if (name == "Add spread") {
    p.drawRoundedRect(2, 5, 20, 14, 1, 1);
    line(12, 5, 12, 19);
    line(15, 12, 19, 12);
    line(17, 10, 17, 14);
  }
  if (name == "Title") {
    line(4, 5, 20, 5);
    line(12, 5, 12, 20);
    line(9, 20, 15, 20);
  }
  if (name == "Crop / caption") {
    line(6, 2, 6, 18);
    line(6, 18, 22, 18);
    line(2, 6, 18, 6);
    line(18, 6, 18, 22);
  }
  if (name == "Preflight") {
    p.drawEllipse(3, 3, 18, 18);
    line(7, 12, 10, 15);
    line(10, 15, 17, 9);
  }
  if (name == "Proof PDF") {
    line(12, 2, 12, 15);
    line(7, 10, 12, 15);
    line(12, 15, 17, 10);
    line(3, 15, 3, 21);
    line(3, 21, 21, 21);
    line(21, 21, 21, 15);
  }
  p.end();
  return QIcon(icon);
}
#include "canvas.h"
class Studio : public QMainWindow {
  Book b;
  QString file, recovery;
  bool dirty = false;
  QList<Book> past, future;
  Canvas *canvas = new Canvas;
  QListWidget *photos = new QListWidget, *pages = new QListWidget;
  QLabel *info = new QLabel;
  QLineEdit *search = new QLineEdit;
  Spread &sheet() { return b.sheets[canvas->sheet]; }
  Frame &frame() {
    require(canvas->selected >= 0 && canvas->selected < sheet().frames.size(),
            "Click a photo on the spread first");
    return sheet().frames[canvas->selected];
  }
  void run(std::function<void()> fn) {
    try {
      fn();
    } catch (std::exception &e) {
      QMessageBox::warning(this, "Omega Photobook Studio",
                           QString::fromUtf8(e.what()));
    }
  }
  QListWidget *layers = new QListWidget;
  int rowKey(int n) { return layers->item(n)->data(Qt::UserRole).toInt(); }
  void focusLayer(int k) {
    canvas->select(k);
    QSignalBlocker guard(layers);
    for (int n = 0; n < layers->count(); n++)
      if (rowKey(n) == k) {
        layers->setCurrentRow(n);
        break;
      }
  }
  void rebuildLayers() {
    QSignalBlocker guard(layers);
    layers->clear();
    const auto &s = sheet();
    auto order = s.stack();
    for (auto it = order.crbegin(); it != order.crend(); ++it) {
      int k = *it;
      auto &l = s.layer(k);
      QString name = l.name;
      if (name.isEmpty()) {
        if (k > 0)
          name = b.assets.constFind(s.frames[k - 1].asset)->name;
        else if (!k)
          name = s.title.isEmpty() ? "Title & ornaments" : s.title;
        else {
          auto &e = s.elements[-k - 1];
          name = e.type < 3 ? e.text
                            : QStringList{"Rectangle", "Ellipse", "Triangle",
                                          "Rounded box", "Line"}
                                  .at(e.type - 3);
        }
      }
      auto item = new QListWidgetItem(layers);
      item->setData(Qt::UserRole, k);
      item->setText((s.fixed(k) ? QString("◆  ") : QString()) +
                    name.simplified().left(32));
      item->setToolTip(name + (s.fixed(k) ? " • Locked" : "") +
                       (l.hidden ? " • Hidden" : ""));
      item->setCheckState(l.hidden ? Qt::Unchecked : Qt::Checked);
      if (l.hidden)
        item->setForeground(QColor("#899b96"));
      QPixmap pm(72, 52);
      pm.fill(QColor("#e1eae6"));
      QPainter p(&pm);
      if (k > 0)
        p.drawImage(pm.rect(),
                    b.assets.constFind(s.frames[k - 1].asset)->proxy);
      else if (k < 0 && s.elements[-k - 1].type >= 3)
        p.fillRect(10, 7, 52, 38, s.elements[-k - 1].color);
      else {
        p.setPen(QColor("#245446"));
        QFont f("Georgia");
        f.setPixelSize(32);
        p.setFont(f);
        p.drawText(pm.rect(), Qt::AlignCenter, "T");
      }
      p.end();
      item->setIcon(QIcon(pm));
      item->setFlags(item->flags() & ~Qt::ItemIsDropEnabled);
    }
  }
  void layerAction(QString cmd) {
    int row = layers->currentRow();
    require(row >= 0, "Choose a layer first.");
    int k = rowKey(row);
    QString name;
    if (cmd == "Rename") {
      bool ok;
      name =
          QInputDialog::getText(this, "Rename layer", "Layer name",
                                QLineEdit::Normal, sheet().layer(k).name, &ok);
      if (!ok)
        return;
    }
    int next = k;
    edit([&] {
      auto &s = sheet();
      auto &l = s.layer(k);
      if (cmd == "Lock") {
        if (k > 0 && s.frames[k - 1].pinned) {
          s.frames[k - 1].pinned = false;
          l.locked = false;
        } else
          l.locked = !l.locked;
        return;
      }
      if (cmd == "Visible") {
        l.hidden = !l.hidden;
        return;
      }
      require(!s.fixed(k), "Unlock this layer first.");
      if (cmd == "Rename") {
        l.name = name.trimmed();
        return;
      }
      if (cmd == "Delete") {
        if (k > 0)
          s.frames.removeAt(k - 1);
        else if (k < 0)
          s.elements.removeAt(-k - 1);
        else {
          s.title.clear();
          s.subtitle.clear();
          s.heading = {};
          s.heading.z = 1;
        }
        return;
      }
      auto stack = s.stack();
      int pos = stack.indexOf(k);
      if (cmd == "Copy") {
        require(k != 0, "Use Text to create additional title layers.");
        if (k > 0) {
          auto f = s.frames[k - 1];
          f.id = uid();
          s.frames << f;
          next = s.frames.size();
        } else {
          s.elements.append(Element(s.elements[-k - 1]));
          next = -s.elements.size();
        }
        stack.insert(pos + 1, next);
      } else if (cmd == "Drop") {
        stack.clear();
        for (int i = layers->count() - 1; i >= 0; i--)
          stack << rowKey(i);
      } else if (cmd == "Front" || cmd == "Back")
        stack.move(pos, cmd == "Front" ? int(stack.size() - 1) : 0);
      else
        stack.move(pos, qBound(0, pos + (cmd == "Up" ? 1 : -1),
                               int(stack.size() - 1)));
      for (int j = 0; j < stack.size(); j++)
        s.layer(stack[j]).z = j;
    });
    if (cmd != "Delete")
      focusLayer(next);
  }
  void addLayers(QVBoxLayout *panel) {
    auto top = new QHBoxLayout;
    top->addWidget(new QLabel("<b>LAYERS</b>"));
    top->addStretch();
    auto hint = new QLabel("✓ visible   ◆ locked");
    top->addWidget(hint);
    panel->addLayout(top);
    layers->setIconSize({32, 24});
    layers->setDragDropMode(QAbstractItemView::InternalMove);
    layers->setDefaultDropAction(Qt::MoveAction);
    layers->setSelectionMode(QAbstractItemView::SingleSelection);
    layers->setMinimumHeight(132);
    layers->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panel->addWidget(layers, 3);
    auto buttons = new QGridLayout;
    buttons->setSpacing(4);
    panel->addLayout(buttons);
    int j = 0;
    for (QString name : {"Up", "Down", "Lock", "Copy", "Rename", "Delete"}) {
      auto btn = new QPushButton(name == "Lock"   ? "Lock / free"
                                 : name == "Copy" ? "Duplicate"
                                                  : name);
      btn->setToolTip(name == "Lock" ? "Lock or unlock this layer"
                                     : name + " layer");
      buttons->addWidget(btn, j / 3, j % 3);
      ++j;
      connect(btn, &QPushButton::clicked, this,
              [this, name] { run([&] { layerAction(name); }); });
    }
    layers->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(layers, &QWidget::customContextMenuRequested, this,
            [this](QPoint pt) {
              auto item = layers->itemAt(pt);
              if (!item)
                return;
              layers->setCurrentItem(item);
              QMenu m;
              auto prop = m.addAction("Properties…");
              m.addSeparator();
              QMap<QAction *, QString> commands;
              for (QString name : {"Visible", "Lock", "Rename", "Copy", "Front",
                                   "Up", "Down", "Back", "Delete"})
                commands[m.addAction(name == "Visible" ? "Show / hide"
                                     : name == "Lock"  ? "Lock / unlock"
                                                       : name)] = name;
              auto choice = m.exec(layers->viewport()->mapToGlobal(pt));
              if (!choice)
                return;
              if (choice == prop)
                canvas->inspect();
              else
                run([&] { layerAction(commands[choice]); });
            });
    connect(layers, &QListWidget::currentRowChanged, this, [this](int n) {
      if (n >= 0)
        canvas->select(rowKey(n));
    });
    connect(layers, &QListWidget::itemDoubleClicked, this,
            [this] { canvas->inspect(); });
    connect(
        layers, &QListWidget::itemChanged, this, [this](QListWidgetItem *item) {
          int k = item->data(Qt::UserRole).toInt();
          if (sheet().layer(k).hidden == (item->checkState() == Qt::Unchecked))
            return;
          layers->setCurrentItem(item);
          QTimer::singleShot(0, this, [this, k] {
            if (layers->currentRow() >= 0 &&
                rowKey(layers->currentRow()) == k) {
              run([&] { layerAction("Visible"); });
              rebuildLayers();
              focusLayer(k);
            }
          });
        });
    connect(layers->model(), &QAbstractItemModel::rowsMoved, this, [this] {
      QTimer::singleShot(0, this, [this] {
        run([&] { layerAction("Drop"); });
        rebuildLayers();
        focusLayer(canvas->key());
      });
    });
  }
  void refresh() {
    canvas->cancel();
    canvas->sheet = qBound(0, canvas->sheet, int(b.sheets.size() - 1));
    canvas->selected = -1;
    canvas->element = -1;
    canvas->ghost = {};
    canvas->original = {};
    QSignalBlocker guard(pages);
    pages->clear();
    pages->setIconSize({92, 54});
    QSet<QString> used;
    for (int i = 0; i < b.sheets.size(); i++) {
      auto &s = b.sheets[i];
      for (auto &f : s.frames)
        used.insert(f.asset);
      QString name = i == 0 ? "Front cover"
                     : i == b.sheets.size() - 1
                         ? "Back cover"
                         : QString("Pages %1 – %2").arg(2 * i).arg(2 * i + 1);
      pages->addItem(name + (s.layout.isEmpty() ? QString() : "\n" + s.layout) +
                     (s.locked ? "   • Locked" : ""));
      pages->item(i)->setIcon(QIcon(thumbnail(b, i, {92, 54})));
    }
    pages->setCurrentRow(canvas->sheet);
    rebuildLayers();
    auto key = photos->currentItem()
                   ? photos->currentItem()->data(Qt::UserRole).toString()
                   : QString();
    photos->clear();
    for (auto &id : b.order) {
      auto &a = b.assets.constFind(id).value();
      if (!a.name.contains(search->text(), Qt::CaseInsensitive))
        continue;
      auto item = new QListWidgetItem(
          QIcon(QPixmap::fromImage(a.proxy.scaled(112, 80, Qt::KeepAspectRatio,
                                                  Qt::SmoothTransformation))),
          (a.favorite ? QString("★ ") : QString()) +
              (used.contains(id) ? "✓ " : "") + a.name +
              (a.event.isEmpty() ? QString() : "\n" + a.event),
          photos);
      item->setData(Qt::UserRole, id);
      if (id == key)
        photos->setCurrentItem(item);
    }
    info->setText(QString("%1 photos   /   %2 used")
                      .arg(b.order.size())
                      .arg(used.size()));
    setWindowTitle((dirty ? QString("* ") : QString()) +
                   (file.isEmpty() ? "Untitled" : QFileInfo(file).fileName()) +
                   "  •  Omega Photobook Studio");
    statusBar()->showMessage(
        QString("%1 pages    •    %2 × %3  %4    •    "
                "Ctrl-drag for angled guides   •   Shift rotates in 15° steps")
            .arg(b.pages())
            .arg(b.width / factor(b.unit), 0, 'g', 6)
            .arg(b.height / factor(b.unit), 0, 'g', 6)
            .arg(units[b.unit]));
    canvas->update();
  }
  void edit(std::function<void()> fn, bool anywhere = false) {
    require(anywhere || !sheet().locked, "Unlock this spread first");
    Book before = b;
    int index = canvas->sheet;
    try {
      fn();
      b.check();
    } catch (...) {
      b = before;
      canvas->sheet = index;
      throw;
    }
    past.append(before);
    if (past.size() > 25)
      past.removeFirst();
    future.clear();
    dirty = true;
    refresh();
  }
  void place() {
    require(photos->currentItem(), "Select a photograph");
    auto key = photos->currentItem()->data(Qt::UserRole).toString();
    edit([&] {
      auto &fs = sheet().frames;
      if (canvas->selected >= 0) {
        require(!frame().layer.locked && !frame().pinned,
                "Unpin this frame first");
        frame().asset = key;
        frame().zoom = 1;
        frame().x = frame().y = .5;
      } else {
        for (auto &f : fs)
          require(!f.layer.locked && !f.pinned, "Unpin before reflow");
        if (sheet().theme) {
          fs.append(Frame{key});
          sheet() = b.alternatives(canvas->sheet, WeddingOptions{sheet().theme})
                        .first();
          return;
        }
        auto boxes = recipe(b.span(canvas->sheet), b.height, fs.size() + 1, 0);
        fs.append(Frame{key});
        for (int i = 0; i < fs.size(); i++)
          fs[i].rect = boxes[i];
      }
    });
  }
  bool save(bool as = false) {
    QString path = file;
    if (as || path.isEmpty())
      path = QFileDialog::getSaveFileName(this, "Save album", file,
                                          "Omega album (*.ophoto)");
    if (path.isEmpty())
      return false;
    if (!path.endsWith(".ophoto", Qt::CaseInsensitive))
      path += ".ophoto";
    b.save(path);
    file = path;
    dirty = false;
    QFile::remove(recovery);
    refresh();
    return true;
  }
  bool leave() {
    if (!dirty)
      return true;
    auto choice = QMessageBox::question(
        this, "Unsaved changes", "Save this album?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (choice == QMessageBox::Discard) {
      QFile::remove(recovery);
      return true;
    }
    return choice == QMessageBox::Save && save();
  }
  void closeEvent(QCloseEvent *e) override {
    e->ignore();
    run([&] {
      if (leave())
        e->accept();
    });
  }
  void load(Book next, QString path) {
    b = next;
    file = path;
    canvas->sheet = 1;
    dirty = false;
    past.clear();
    future.clear();
    refresh();
  }
  void importPhotos() {
    auto paths = QFileDialog::getOpenFileNames(
        this, "Import photographs", {},
        "Photos (*.jpg *.jpeg *.png *.tif *.tiff)");
    if (paths.empty())
      return;
    QProgressDialog progress("Importing photographs", "Cancel", 0, paths.size(),
                             this);
    progress.setWindowModality(Qt::ApplicationModal);
    QStringList failed;
    Book next = b;
    for (int i = 0; i < paths.size(); i++) {
      progress.setValue(i);
      if (progress.wasCanceled())
        return;
      QFile f(paths[i]);
      try {
        require(f.open(QIODevice::ReadOnly) && f.size() <= 128 * 1024 * 1024,
                "File inaccessible");
        next.add(paths[i], f.readAll());
      } catch (...) {
        failed << QFileInfo(paths[i]).fileName();
      }
    }
    progress.setValue(paths.size());
    edit([&] { b = next; }, true);
    if (!failed.empty())
      QMessageBox::warning(this, "Skipped images", failed.join("\n"));
  }
  void crop() {
    auto &f = frame();
    require(!f.layer.locked && !f.pinned, "Unpin this frame first");
    QDialog d(this);
    d.setWindowTitle("Crop and caption");
    QFormLayout form(&d);
    auto number = [&](QString name, double val, double min, double max) {
      auto spin = new QDoubleSpinBox;
      spin->setRange(min, max);
      spin->setSingleStep(.05);
      spin->setValue(val);
      form.addRow(name, spin);
      return spin;
    };
    auto x = number("Horizontal position", f.x, 0, 1),
         y = number("Vertical position", f.y, 0, 1),
         z = number("Zoom", f.zoom, 1, 10);
    QLineEdit text(f.caption);
    form.addRow("Caption", &text);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec())
      edit([&] {
        frame().x = x->value();
        frame().y = y->value();
        frame().zoom = z->value();
        frame().caption = text.text();
      });
  }

public:
  void smokeLayers(const QString &path) {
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
    dirty = false;
    focusLayer(-1);
  }
  Studio() {
    auto dir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    recovery = dir + "/recovery.ophoto";
    canvas->book = &b;
    canvas->pick = [&](int i, bool drop) {
      canvas->selected = i;
      if (canvas->key())
        focusLayer(canvas->key());
      else
        layers->setCurrentRow(-1);
      canvas->update();
      if (drop)
        run([&] { place(); });
    };
    resize(1440, 900);
    setStyleSheet(
        "QMenuBar{padding:4px;color:#234a41;background:#f6f7f4} "
        "QMenuBar::item:selected{background:#deebe5} "
        "QMainWindow,QListWidget,QLineEdit{background:#f6f7f4;color:#203b36} "
        "QToolBar{background:#193e38;spacing:3px;padding:5px} "
        "QToolBar#tools{background:#295c51} "
        "QToolButton{color:white;padding:7px;border-radius:4px} "
        "QPushButton:pressed{background:#9cc8b4} "
        "QToolButton:hover{background:#35665b} "
        "QListWidget{border:0;padding:6px} "
        "QListWidget::item{padding:8px;border-radius:5px} "
        "QListWidget::item:selected{background:#c9e2d9;color:#153c34} "
        "QLabel{padding:6px;color:#29574d} QLineEdit{padding:6px;border:1px "
        "solid #b7c6c1;border-radius:4px} "
        "QPushButton{padding:7px;background:#e1ebe5;color:#143e36;border-"
        "radius:4px} QPushButton:hover{background:#cedfd5}");
    auto split = new QSplitter;
    setCentralWidget(split);
    auto left = new QWidget;
    auto panel = new QVBoxLayout(left);
    search->setPlaceholderText("Find a photograph");
    panel->addWidget(new QLabel("<b>PHOTO LIBRARY</b>"));
    auto importButton = new QPushButton("＋   Import photos");
    importButton->setStyleSheet(
        "QPushButton "
        "{background:#206153;color:white;border-radius:5px;padding:10px;font-"
        "weight:bold} QPushButton:hover{background:#287464}");
    connect(importButton, &QPushButton::clicked, this,
            [this] { run([&] { importPhotos(); }); });
    panel->addWidget(importButton);
    panel->addWidget(search);
    panel->addWidget(photos);
    panel->addWidget(info);
    auto favorite = new QPushButton("★   Toggle favorite");
    auto event = new QPushButton("Assign event…");
    panel->addWidget(favorite);
    panel->addWidget(event);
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
    split->addWidget(canvas);
    auto right = new QWidget;
    auto filmstrip = new QVBoxLayout(right);
    filmstrip->addWidget(new QLabel("<b>ALBUM PAGES</b>"));
    filmstrip->addWidget(pages, 2);
    addLayers(filmstrip);
    split->addWidget(right);
    pages->setWordWrap(true);
    pages->setSpacing(2);
    pages->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    split->setSizes({250, 850, 285});
    split->setStretchFactor(1, 1);
    connect(pages, &QListWidget::currentRowChanged, this, [&](int i) {
      if (i >= 0) {
        canvas->sheet = i;
        canvas->cancel();
        rebuildLayers();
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
    bar->setIconSize({18, 18});
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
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
          if (setupPage(this, next, true) && leave())
            load(next, {});
        },
        "Ctrl+N", true);
    action(
        fileMenu, "Open",
        [&] {
          auto path = QFileDialog::getOpenFileName(this, "Open album", {},
                                                   "Albums (*.ophoto)");
          if (!path.isEmpty() && leave())
            load(Book::open(path), path);
        },
        "Ctrl+O", true);
    action(fileMenu, "Save", [&] { save(); }, "Ctrl+S", true);
    action(fileMenu, "Save as", [&] { save(true); }, "Ctrl+Shift+S");
    action(fileMenu, "Import photos", [&] { importPhotos(); }, "Ctrl+I", true);
    action(
        editMenu, "Undo",
        [&] {
          if (!past.empty()) {
            future << b;
            b = past.takeLast();
            dirty = true;
            refresh();
          }
        },
        "Ctrl+Z", true);
    action(
        editMenu, "Redo",
        [&] {
          if (!future.empty()) {
            past << b;
            b = future.takeLast();
            dirty = true;
            refresh();
          }
        },
        "Ctrl+Y");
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
          single ? "Ctrl+T" : "Ctrl+Shift+D", true);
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
      action(album, step < 0 ? "Move earlier" : "Move later", [&, step] {
        edit([&] {
          int i = canvas->sheet;
          require(i > 0 && i < b.sheets.size() - 1 && i + step > 0 &&
                      i + step < b.sheets.size() - 1 &&
                      !b.sheets[i + step].locked,
                  "Cannot move past cover or lock");
          b.sheets.move(i, i + step);
          canvas->sheet += step;
        });
      });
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
          require(!sheet().heading.locked, "Unlock the title layer first.");
          auto text =
              QInputDialog::getText(this, "Sheet title", "Text",
                                    QLineEdit::Normal, sheet().title, &ok);
          if (ok)
            edit([&] { sheet().title = text; });
        },
        "", true);
    action(editMenu, "Crop / caption", [&] { crop(); }, "", true);
    action(output, "Binding & CMYK production…", [&] { pressDialog(this, b); });
    for (bool all : {false, true})
      action(
          editMenu,
          all ? "Face-aware crop • album…" : "Face-aware crop • selection",
          [this, all] {
            if (!all)
              require(!sheet().locked && !frame().layer.locked &&
                          !frame().pinned,
                      "Unlock the sheet and unpin the frame first.");
            Book proposed = b;
            QMap<QString, QList<QRectF>> cache;
            int found = 0, missed = 0, risk = 0;
            QList<int> changedSheets;
            QSet<int> risks;
            QProgressDialog progress("Finding faces offline…", "Cancel", 0,
                                     b.sheets.size(), this);
            progress.setWindowModality(Qt::ApplicationModal);
            for (int i = 0; i < b.sheets.size(); i++) {
              progress.setValue(i);
              if (progress.wasCanceled())
                return;
              auto &s = proposed.sheets[i];
              if (s.locked || (!all && i != canvas->sheet))
                continue;
              for (int j = 0; j < s.frames.size(); j++) {
                auto &f = s.frames[j];
                if (f.layer.locked || f.pinned ||
                    (!all && j != canvas->selected))
                  continue;
                if (all && (f.x != .5 || f.y != .5 || f.zoom != 1))
                  continue;
                auto &a = b.assets.constFind(f.asset).value();
                if (!cache.contains(f.asset))
                  cache[f.asset] = detectFaces(a.proxy);
                if (cache[f.asset].empty()) {
                  missed++;
                  continue;
                }
                if (changedSheets.empty() || changedSheets.last() != i)
                  changedSheets << i;
                found++;
                if (!positionFaces(f, a.pixels, cache[f.asset],
                                   b.span(i) > b.width ? b.width : 0)) {
                  risk++;
                  risks << i;
                }
              }
            }
            progress.close();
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
        require(!frame().layer.locked, "Unlock this layer first.");
        frame().pinned = !frame().pinned;
      });
    });
    action(
        editMenu, "Remove selection",
        [&] {
          edit([&] {
            require(!sheet().fixed(canvas->key()), "Unlock this layer first.");
            if (canvas->element >= 0) {
              sheet().elements.removeAt(canvas->element);
              return;
            }
            require(!frame().layer.locked && !frame().pinned, "Unpin first");
            sheet().frames.removeAt(canvas->selected);
            sheet().layout.clear();
          });
        },
        "Del");
    action(
        output, "Preflight",
        [&] {
          auto warnings = b.check();
          QMessageBox::information(this, "Proof checks",
                                   warnings.empty()
                                       ? "No blank sheets or low-resolution "
                                         "frames. Press checks pending."
                                       : warnings.join("\n"));
        },
        "", true);
    action(
        output, "Proof PDF",
        [&] {
          bool ok;
          auto format = QInputDialog::getItem(
              this, "PDF export", "Interior format",
              {"Single pages", "Two-page spreads"}, 0, false, &ok);
          if (!ok)
            return;
          auto path = QFileDialog::getSaveFileName(this, "Customer proof", {},
                                                   "PDF (*.pdf)");
          if (!path.isEmpty()) {
            if (!path.endsWith(".pdf", Qt::CaseInsensitive))
              path += ".pdf";
            b.proof(path, format == "Two-page spreads");
            statusBar()->showMessage("Saved " + path);
          }
        },
        "Ctrl+P", true);
    action(output, "RGB single pages (300 ppi)", [&] {
      auto dir = QFileDialog::getExistingDirectory(
          this, "Parent folder for lab-pages");
      if (!dir.isEmpty())
        b.lab(dir + "/lab-pages", 300, true);
    });
    action(output, "RGB spreads (300 ppi)", [&] {
      auto dir = QFileDialog::getExistingDirectory(
          this, "Parent folder for new lab-spreads directory");
      if (!dir.isEmpty())
        b.lab(dir + "/lab-spreads", 300);
    });
    auto design = menuBar()->addMenu("&Design");
    addToolBarBreak();
    auto tools = addToolBar("Design");
    tools->setObjectName("tools");
    tools->setMovable(false);
    tools->setIconSize({18, 18});
    tools->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto tool = [&](QString name, QString glyph, std::function<void()> fn,
                    QString key = "") {
      action(design, name, fn, key);
      auto a = design->actions().last();
      QPixmap pm(48, 48);
      pm.fill(Qt::transparent);
      QPainter p(&pm);
      p.setPen(Qt::white);
      QFont font("Segoe UI Symbol");
      font.setPixelSize(36);
      p.setFont(font);
      p.drawText(pm.rect(), Qt::AlignCenter, glyph);
      p.end();
      a->setIcon(QIcon(pm));
      a->setIconVisibleInMenu(false);
      tools->addAction(a);
    };
    tool(
        "Page layouts", "▦",
        [&] {
          QStringList keys;
          for (auto item : photos->selectedItems())
            keys << item->data(Qt::UserRole).toString();
          Book next = b;
          if (layoutPicker(this, next, canvas->sheet, keys))
            edit([&] { b = next; });
        },
        "Ctrl+L");
    auto inspect = [this](int insert) {
      Book next = b;
      if (properties(this, next, canvas->sheet, canvas->selected,
                     canvas->element, insert)) {
        int k = insert >= 0 ? -int(next.sheets[canvas->sheet].elements.size())
                            : canvas->key();
        if (insert >= 0) {
          auto &s = next.sheets[canvas->sheet];
          auto order = s.stack();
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
    canvas->inspect = [this, inspect] { run([&] { inspect(-1); }); };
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
    action(design, "Clear sheet guides",
           [&] { edit([&] { sheet().lines.clear(); }); });
    action(
        design, "Duplicate selected layer", [this] { layerAction("Copy"); },
        "Ctrl+D");
    action(
        design, "Show / hide layer", [this] { layerAction("Visible"); },
        "Ctrl+Shift+H");
    action(
        design, "Lock / unlock layer", [this] { layerAction("Lock"); },
        "Ctrl+Shift+L");
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [&] {
      if (dirty)
        try {
          b.save(recovery);
        } catch (...) {
          statusBar()->showMessage(
              "Recovery save failed. Save a project copy now.");
        }
    });
    timer->start(60000);
    refresh();
    if (!QCoreApplication::arguments().contains("--smoke") &&
        QFile::exists(recovery) &&
        QMessageBox::question(this, "Recovery",
                              "Restore the last autosaved album?") ==
            QMessageBox::Yes)
      run([&] {
        load(Book::open(recovery), {});
        dirty = true;
        refresh();
      });
  }
};
int main(int argc, char **argv) {
  QApplication app(argc, argv);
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
