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
class Canvas : public QWidget {
public:
  Book *book = nullptr;
  int sheet = 1, selected = -1;
  std::function<void(int, bool)> pick;
  QTransform view;
  Canvas() {
    setAcceptDrops(true);
    setMinimumSize(320, 240);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#d9dfdc"));
    int w = book->span(sheet), h = book->height;
    double s = qMin((width() - 60.) / w, (height() - 60.) / h);
    p.translate((width() - w * s) / 2, (height() - h * s) / 2);
    p.scale(s, s);
    view = p.transform();
    book->draw(p, sheet, true);
    if (book->grid) {
      p.setPen(QPen(QColor(30, 106, 116, 80), 0));
      for (int x = book->spacing; x < w; x += book->spacing)
        p.drawLine(x, 0, x, h);
      for (int y = book->spacing; y < h; y += book->spacing)
        p.drawLine(0, y, w, y);
    }
    if (book->guides) {
      p.setPen(QPen(QColor("#199d9b"), 0, Qt::DashLine));
      if (w > book->width)
        p.drawLine(w / 2, 0, w / 2, h);
      int m = book->margin;
      for (int x = 0; x < w; x += book->width)
        p.drawRect(QRect(x + m, m, book->width - 2 * m, h - 2 * m));
    }
    p.setPen(QPen(QColor("#df7d36"), 2 / s));
    if (element >= 0 && element < book->sheets[sheet].elements.size())
      p.drawRect(book->sheets[sheet].elements[element].rect);
    if (ghost.isValid())
      p.drawRect(ghost);
    auto &frames = book->sheets[sheet].frames;
    if (selected >= 0 && selected < frames.size()) {
      p.setPen(QPen(QColor("#e88937"), 3 / s));
      p.drawRect(frames[selected].rect);
    }
    if (frames.empty() && book->sheets[sheet].elements.empty() &&
        book->sheets[sheet].title.isEmpty()) {
      p.resetTransform();
      p.setPen(Qt::NoPen);
      p.setBrush(QColor("#fcfaf5"));
      QRect hint = QRect(0, 0, qMin(380, width() - 40), 100);
      hint.moveCenter(rect().center());
      p.drawRoundedRect(hint, 10, 10);
      p.setPen(QColor("#28564b"));
      QFont bold = p.font();
      bold.setBold(true);
      bold.setPixelSize(16);
      p.setFont(bold);
      p.drawText(hint.translated(0, -20), Qt::AlignCenter,
                 book->assets.empty() ? "Start with your photos"
                                      : "Build this layout");
      bold.setBold(false);
      bold.setPixelSize(12);
      p.setFont(bold);
      p.drawText(hint.translated(0, 12), Qt::AlignCenter,
                 book->assets.empty()
                     ? "Import photos, then choose a page layout"
                     : "Drag a photo here or choose Page layouts");
    }
  }
  int hit(QPointF point) {
    auto pos = view.inverted().map(point).toPoint();
    auto &fs = book->sheets[sheet].frames;
    for (int i = fs.size() - 1; i >= 0; i--)
      if (fs[i].rect.contains(pos))
        return i;
    return -1;
  }
  int element = -1;
  QPoint dragStart;
  QRect original, ghost;
  std::function<void()> inspect;
  std::function<void(QRect)> moveItem;
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    element = -1;
    ghost = {};
    original = {};
    dragStart = view.inverted().map(e->position()).toPoint();
    const auto &s = book->sheets.at(sheet);
    if (!(e->modifiers() & Qt::AltModifier))
      for (int j = s.elements.size() - 1; j >= 0; j--)
        if (s.elements[j].rect.contains(dragStart)) {
          element = j;
          break;
        }
    pick(element >= 0 ? -1 : hit(e->position()), false);
    if (element >= 0)
      original = s.elements[element].rect;
    else if (selected >= 0)
      original = s.frames[selected].rect;
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    mousePressEvent(e);
    original = {};
    if (selected >= 0 || element >= 0)
      inspect();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (!original.isValid() || !(e->buttons() & Qt::LeftButton))
      return;
    QPoint delta = view.inverted().map(e->position()).toPoint() - dragStart;
    if (delta.manhattanLength() * view.m11() < 4)
      return;
    auto pos = original.topLeft() + delta;
    int step = book->snap ? book->spacing : 1;
    auto align = [&](int v, int limit) {
      return qBound(0, qRound(double(v) / step) * step, limit);
    };
    ghost = original;
    ghost.moveTo(align(pos.x(), book->span(sheet) - ghost.width()),
                 align(pos.y(), book->height - ghost.height()));
    update();
  }
  void mouseReleaseEvent(QMouseEvent *) override {
    auto rect = ghost;
    ghost = {};
    original = {};
    if (rect.isValid())
      moveItem(rect);
    update();
  }
  void dragEnterEvent(QDragEnterEvent *e) override {
    if (qobject_cast<QListWidget *>(e->source()))
      e->acceptProposedAction();
  }
  void dropEvent(QDropEvent *e) override {
    pick(hit(e->position()), true);
    e->acceptProposedAction();
  }
};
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
  void refresh() {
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
    statusBar()->showMessage(QString("%1 pages    •    %2 × %3  %4    •    "
                                     "Dashed guides are excluded from output")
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
        require(!frame().pinned, "Unpin this frame first");
        frame().asset = key;
        frame().zoom = 1;
        frame().x = frame().y = .5;
      } else {
        for (auto &f : fs)
          require(!f.pinned, "Unpin before reflow");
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
    require(!f.pinned, "Unpin this frame first");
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
  Studio() {
    auto dir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    recovery = dir + "/recovery.ophoto";
    canvas->book = &b;
    canvas->pick = [&](int i, bool drop) {
      canvas->selected = i;
      canvas->update();
      if (drop)
        run([&] { place(); });
    };
    resize(1400, 880);
    setStyleSheet(
        "QMenuBar{padding:4px;color:#234a41;background:#f6f7f4} "
        "QMenuBar::item:selected{background:#deebe5} "
        "QMainWindow,QListWidget,QLineEdit{background:#f6f7f4;color:#203b36} "
        "QToolBar{background:#193e38;spacing:3px;padding:5px} "
        "QToolBar#tools{background:#295c51} "
        "QToolButton{color:white;padding:7px;border-radius:4px} "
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
    filmstrip->addWidget(pages);
    split->addWidget(right);
    pages->setWordWrap(true);
    pages->setSpacing(2);
    pages->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    split->setSizes({250, 850, 285});
    split->setStretchFactor(1, 1);
    connect(pages, &QListWidget::currentRowChanged, this, [&](int i) {
      if (i >= 0) {
        canvas->sheet = i;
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
              require(!sheet().locked && !frame().pinned,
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
                if (f.pinned || (!all && j != canvas->selected))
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
    action(editMenu, "Pin / unpin frame",
           [&] { edit([&] { frame().pinned = !frame().pinned; }); });
    action(
        editMenu, "Remove selection",
        [&] {
          edit([&] {
            if (canvas->element >= 0) {
              sheet().elements.removeAt(canvas->element);
              return;
            }
            require(!frame().pinned, "Unpin first");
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
                     canvas->element, insert))
        edit([&] { b = next; });
    };
    tool("Text", "T", [inspect] { inspect(0); });
    tool("Shapes", "◯", [inspect] { inspect(3); });
    tool("Properties / opacity", "◐", [inspect] { inspect(-1); }, "Ctrl+E");
    canvas->inspect = [this, inspect] { run([&] { inspect(-1); }); };
    canvas->moveItem = [this](QRect rect) {
      run([&] {
        edit([&] {
          if (canvas->element >= 0)
            sheet().elements[canvas->element].rect = rect;
          else {
            require(!frame().pinned, "Unpin before moving.");
            frame().rect = rect;
          }
        });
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
    action(design, "Select text or shape…", [&] {
      QStringList names;
      for (auto &e : sheet().elements)
        names << QString("%1   %2")
                     .arg(names.size() + 1)
                     .arg(e.type < 3 ? e.text.left(30) : "Shape");
      require(!names.empty(), "No text or shapes on this sheet.");
      bool ok;
      auto name = QInputDialog::getItem(this, "Elements", "Select a layer",
                                        names, 0, false, &ok);
      if (ok) {
        canvas->element = names.indexOf(name);
        canvas->selected = -1;
        canvas->update();
      }
    });
    for (bool up : {true, false})
      action(design, up ? "Bring to front" : "Send behind other overlays",
             [this, up] {
               edit([&] {
                 require(canvas->element >= 0, "Select text or a shape first.");
                 auto &items = sheet().elements;
                 items.move(canvas->element, up ? items.size() - 1 : 0);
               });
             });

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
    if (QFile::exists(recovery) &&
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
  w.show();
  if (app.arguments().contains("--smoke") &&
      qEnvironmentVariableIsSet("OMEGA_UI_TEST"))
    QTimer::singleShot(200, &w, [&] { w.grab().save("studio.png"); });
  if (app.arguments().contains("--smoke"))
    QTimer::singleShot(350, &app, &QApplication::quit);
  return app.exec();
}
