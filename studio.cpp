#include "culling.h"
#include "decor.h"
#include "designer.h"
#include "flipbook.h"
#include "indian.h"
#include "layout_panel.h"
#include "placement.h"
#include "production.h"
#include "tools_ui.h"
#include "workspace_style.h"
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
  if (name == "Wedding templates" || name == "Indian weddings") {
    p.drawRoundedRect(2, 5, 20, 14, 1, 1);
    line(12, 5, 12, 19);
    line(12, 12, 22, 12);
  }
  if (name == "Assets") {
    p.drawEllipse(QPoint(12, 12), 3, 3);
    for (int i = 0; i < 8; ++i) {
      p.translate(12, 12);
      p.rotate(45);
      p.translate(-12, -12);
      p.drawEllipse(QRectF(10, 2, 4, 7));
    }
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
static QIcon toolIcon(const QString &name) {
  QPixmap icon(48, 48);
  icon.fill(Qt::transparent);
  QPainter p(&icon);
  p.scale(2., 2.);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(
      QPen(QColor("#d5eee4"), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  auto line = [&](qreal x, qreal y, qreal a, qreal b) {
    p.drawLine(QPointF(x, y), QPointF(a, b));
  };
  if (name == "Page layouts") {
    p.drawRoundedRect(3, 3, 18, 18, 2, 2);
    line(12, 3, 12, 21);
    line(3, 12, 21, 12);
  } else if (name == "Align") {
    line(4, 3, 4, 21);
    p.drawRoundedRect(8, 6, 12, 4, 1, 1);
    p.drawRoundedRect(8, 14, 8, 4, 1, 1);
  } else if (name == "Text") {
    line(5, 5, 19, 5);
    line(12, 5, 12, 19);
    line(9, 19, 15, 19);
  } else if (name == "Shapes") {
    p.drawEllipse(QPointF(10, 10), 6, 6);
    p.drawRoundedRect(12, 12, 8, 8, 1.5, 1.5);
  } else if (name == "Properties / opacity") {
    p.drawEllipse(QPointF(12, 12), 8, 8);
    p.setBrush(QColor("#d5eee4"));
    p.drawChord(QRectF(4, 4, 16, 16), 90 * 16, 180 * 16);
  } else if (name == "Grid / units") {
    p.drawRoundedRect(3, 5, 18, 14, 1.5, 1.5);
    line(7, 5, 7, 10);
    line(12, 5, 12, 12);
    line(17, 5, 17, 10);
  } else if (name == "Grid on/off") {
    p.drawRect(4, 4, 16, 16);
    line(9.3, 4, 9.3, 20);
    line(14.6, 4, 14.6, 20);
    line(4, 9.3, 20, 9.3);
    line(4, 14.6, 20, 14.6);
  } else if (name == "Guides") {
    line(8, 3, 8, 21);
    line(16, 3, 16, 21);
    line(3, 8, 21, 8);
    line(3, 16, 21, 16);
  } else if (name == "Add guide") {
    line(4, 20, 20, 4);
    line(17, 13, 17, 21);
    line(13, 17, 21, 17);
  }
  p.end();
  return QIcon(icon);
}
class ElidedLabel : public QLabel {
  QString full;

public:
  explicit ElidedLabel(const QString &text = {}, QWidget *parent = nullptr)
      : QLabel(parent), full(text) {
    setMinimumWidth(0);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    setToolTip(full);
    updateElided();
  }
  void setText(const QString &text) {
    full = text;
    setToolTip(full);
    updateElided();
  }

protected:
  void resizeEvent(QResizeEvent *event) override {
    QLabel::resizeEvent(event);
    updateElided();
  }

private:
  void updateElided() {
    int avail = contentsRect().width();
    QLabel::setText(avail > 0 ? fontMetrics().elidedText(full, Qt::ElideRight,
                                                         avail)
                              : full);
  }
};
#include "canvas.h"
#include "spread_list.h"
#include "workspace.h"
struct History : Book {
  QString link;
  History(const Book &b, QString pair = {}) : Book(b), link(pair) {}
};
struct Document {
  Book b;
  QString file, recovery, name, filter;
  bool dirty = false, needsRecovery = false;
  QList<History> past, future;
  QMap<QString, QSet<int>> collapsed;
  int view = 1;
  double scale = 1;
  QPointF offset;
  QList<int> selection;
  QSet<QString> selectedPhotos;
};
class Studio : public QMainWindow, private Document {
  std::optional<ArtworkClip> clipboard;
  QAction *pasteAction = nullptr, *pasteHere = nullptr;
  void copySelection() {
    clipboard = captureArtwork(b, canvas->sheet, canvas->ids());
    pasteAction->setEnabled(true);
    pasteHere->setEnabled(true);
    statusBar()->showMessage(QString("Copied %1 layer(s)   •   Choose an album "
                                     "or spread and press Ctrl+V")
                                 .arg(clipboard->roots.size()),
                             4500);
  }
  void pasteSelection(const ArtworkClip &clip, bool inPlace = false) {
    auto pasted = pasteArtwork(clip, sheet(), canvas->paper(), inPlace);
    edit([&] {
      importPhotosFromClip(b, clip);
      int count = sheet().frames.size();
      sheet() = pasted.sheet;
      if (count != sheet().frames.size())
        reflowSheet(b, canvas->sheet);
    });
    canvas->selectIds(pasted.ids);
    canvas->setFocus();
    statusBar()->showMessage(pasted.reduced
                                 ? "Pasted and scaled to fit this spread"
                                 : "Pasted artwork   •   Ctrl+Z to undo",
                             4000);
  }

  LayoutPanel *ideas = new LayoutPanel;
  QTabWidget *inspector = new QTabWidget;
  QComboBox *libraryFilter = new QComboBox;
  QComboBox *sortPhotos = new QComboBox;
  QPushButton *flowStatus = new QPushButton;
  QLabel *sheetName = new QLabel;
  QPushButton *cropQuick = new QPushButton("Crop");
  void sheetChanged() {
    cropQuick->hide();
    auto &s = sheet();
    flowStatus->setText(s.reflow ? "Reflow on  ·  Stop" : "Smart layouts");
    flowStatus->setChecked(s.reflow);
    sheetName->setText(
        QString("%1   /   %2 photos")
            .arg(pages->currentItem()
                     ? pages->currentItem()->text().section("\n", 0, 0)
                     : QString())
            .arg(s.frames.size()));
    ideas->schedule(true);
  }
  Canvas *canvas = new Canvas;
  QListWidget *photos = new QListWidget;
  SpreadList *pages = new SpreadList;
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
  void mirrorSelection(const QList<int> &ids) {
    cropQuick->setVisible(ids.size() == 1 && canvas->canCrop(ids.first()));
    QSignalBlocker guard(layers);
    bool reveal = false;
    for (int k : ids)
      for (int p : sheet().ancestors(sheet().layer(k)))
        reveal |= collapsed[sheet().id].remove(p);
    if (reveal)
      rebuildLayers();
    layers->clearSelection();
    layers->setCurrentRow(-1);
    for (int n = 0; n < layers->count(); ++n) {
      int k = rowKey(n);
      if (ids.contains(k))
        layers->item(n)->setSelected(true);
      if (!ids.empty() && k == ids.last())
        layers->setCurrentRow(n, QItemSelectionModel::NoUpdate);
    }
  }
  void removeMany() {
    auto ids = canvas->many;
    edit([&] {
      auto &s = sheet();
      int count = s.frames.size();
      for (int k : ids) {
        require(k && k < Spread::folderBase,
                "Select individual artwork to delete. Ungroup folders first.");
        require(!s.fixed(k), "Unlock or unpin selected layers first.");
      }
      std::sort(ids.begin(), ids.end(),
                [](int a, int b) { return qAbs(a) > qAbs(b); });
      for (int k : ids) {
        if (k < 0)
          s.elements.removeAt(-1 - k);
        else {
          s.frames.removeAt(k - 1);
          s.layout.clear();
        }
      }
      if (count != s.frames.size())
        reflowSheet(b, canvas->sheet);
    });
  }
  void focusLayer(int k) {
    canvas->select(k);
    bool reveal = false;
    for (int id : sheet().ancestors(sheet().layer(k)))
      reveal |= collapsed[sheet().id].remove(id);
    if (reveal)
      rebuildLayers();
    for (int n = 0; n < layers->count(); n++)
      if (rowKey(n) == k) {
        layers->setCurrentRow(n, QItemSelectionModel::ClearAndSelect);
        break;
      }
  }
  void rebuildLayers() {
    QSignalBlocker guard(layers);
    layers->clear();
    const auto &s = sheet();
    auto order = s.stack(true);
    for (auto it = order.crbegin(); it != order.crend(); ++it) {
      int k = *it;
      auto &l = s.layer(k);
      auto path = s.ancestors(l);
      bool folder = k >= Spread::folderBase;
      QString name = l.name;
      if (folder && name.isEmpty())
        name = "Folder";
      if (name.isEmpty()) {
        if (k > 0)
          name = b.assets.constFind(s.frames[k - 1].asset)->name;
        else if (!k)
          name = s.title.isEmpty() ? "Title & ornaments" : s.title;
        else {
          auto &e = s.elements[-k - 1];
          name = e.type < 3
                     ? e.text
                     : QStringList{"Rectangle",   "Ellipse", "Triangle",
                                   "Rounded box", "Line",    "Wedding clipart"}
                           .at(e.type - 3);
        }
      }
      auto item = new QListWidgetItem(layers);
      item->setData(Qt::UserRole, k);
      for (int id : path)
        if (collapsed[s.id].contains(id))
          item->setHidden(true);
      item->setText(
          QString(path.size() * 3, ' ') +
          (folder ? (collapsed[s.id].contains(k) ? "▸  " : "▾  ") : "") +
          (s.fixed(k) ? QString("◆  ") : QString()) +
          name.simplified().left(32));
      item->setToolTip(name + (s.fixed(k) ? " • Locked" : "") +
                       (s.hidden(l) ? " • Hidden" : ""));
      item->setCheckState(l.hidden ? Qt::Unchecked : Qt::Checked);
      if (s.hidden(l))
        item->setForeground(QColor("#899b96"));
      if (folder) {
        item->setIcon(style()->standardIcon(collapsed[s.id].contains(k)
                                                ? QStyle::SP_DirClosedIcon
                                                : QStyle::SP_DirOpenIcon));
        auto f = item->font();
        f.setBold(true);
        item->setFont(f);
        item->setBackground(QColor("#daeae3"));
        item->setFlags(item->flags() & ~Qt::ItemIsDropEnabled);
        continue;
      }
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
    if (cmd == "Copy" && canvas->collective()) {
      pasteSelection(copyArtwork(sheet(), canvas->ids()));
      return;
    }
    if (cmd == "Delete" && !canvas->many.empty()) {
      removeMany();
      return;
    }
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
    bool folder = k >= Spread::folderBase;
    int target = 0;
    if (cmd == "Move to") {
      QStringList choices{"Top level"};
      QList<int> ids{0};
      for (int id : sheet().stack(true)) {
        if (id < Spread::folderBase || id == k || sheet().fixed(id))
          continue;
        auto path = sheet().ancestors(sheet().layer(id));
        if (path.contains(k))
          continue;
        QStringList parts;
        for (int p : path)
          parts.prepend(sheet().layer(p).name);
        parts << sheet().layer(id).name;
        choices << parts.join(" / ") +
                       QString("  · %1").arg(id - Spread::folderBase + 1);
        ids << id;
      }
      bool ok;
      auto choice =
          QInputDialog::getItem(this, "Move selected layers",
                                "Destination folder", choices, 0, false, &ok);
      if (!ok)
        return;
      target = ids.at(choices.indexOf(choice));
    }
    QSet<int> selectedKeys;
    for (auto item : layers->selectedItems())
      selectedKeys.insert(item->data(Qt::UserRole).toInt());
    int next = k;
    edit([&] {
      auto &s = sheet();
      auto &l = s.layer(k);
      for (int id : s.ancestors(l))
        require(!s.fixed(id), "Unlock the parent folder first.");
      if (cmd == "Lock") {
        if (!folder && k > 0 && s.frames[k - 1].pinned) {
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
      int parent = l.parent;
      auto order = s.stack(true);
      QList<int> stack, chosen;
      for (int id : order) {
        if (s.layer(id).parent == parent)
          stack << id;
        if (cmd == "Group" || cmd == "Move to") {
          // Collect in paint order, independent of the direction of selection.
          if (selectedKeys.contains(id)) {
            require(!s.fixed(id), "Unlock selected layers first.");
            require(s.layer(id).parent == parent,
                    "Select layers in one folder at a time.");
            chosen << id;
          }
        }
      }
      int pos = stack.indexOf(k);
      if (cmd == "Group" || cmd == "Move to") {
        require(!chosen.empty(), "Select layers first.");
        if (cmd == "Group") {
          target = Spread::folderBase;
          while (s.folders.contains(target))
            ++target;
          next = target;
          collapsed[s.id].remove(target);
          stack.insert(stack.indexOf(chosen.last()) + 1, target);
          s.folders[target] = {
              QString("Group %1").arg(target - Spread::folderBase + 1),
              0,
              false,
              false,
              0,
              parent};
        } else {
          require(!chosen.contains(target) || target == 0,
                  "Cannot move a folder into itself.");
          if (target)
            for (int id : s.ancestors(s.layer(target)))
              require(!chosen.contains(id),
                      "Cannot move a folder inside itself.");
        }
        for (int id : chosen) {
          s.layer(id).parent = target;
          stack.removeAll(id);
        }
        if (cmd == "Move to") {
          stack.clear();
          for (int id : order)
            if (s.layer(id).parent == target && !chosen.contains(id))
              stack << id;
          stack.append(chosen);
        }
        for (int i = 0; i < stack.size(); ++i)
          s.layer(stack[i]).z = i;
        return;
      }
      if (cmd == "Ungroup" || (folder && cmd == "Delete")) {
        require(folder, "Select a folder to ungroup.");
        stack.removeAt(pos);
        for (int id : order)
          if (s.layer(id).parent == k) {
            require(cmd != "Delete", "Ungroup this folder before deleting it.");
            s.layer(id).parent = parent;
            stack.insert(pos++, id);
            next = id;
          }
        s.folders.remove(k);
        if (next == k)
          next = parent;
        for (int i = 0; i < stack.size(); ++i)
          s.layer(stack[i]).z = i;
        return;
      }
      if (cmd == "Delete") {
        if (k > 0) {
          s.frames.removeAt(k - 1);
          reflowSheet(b, canvas->sheet);
        } else if (k < 0)
          s.elements.removeAt(-k - 1);
        else {
          s.title.clear();
          s.subtitle.clear();
          s.heading = {};
          s.heading.z = 1;
        }
        return;
      }

      if (cmd == "Copy") {
        require(!folder, "Duplicate individual artwork inside the folder.");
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
          if (s.layer(rowKey(i)).parent == parent)
            stack << rowKey(i);
      } else if (cmd == "Front" || cmd == "Back")
        stack.move(pos, cmd == "Front" ? int(stack.size() - 1) : 0);
      else
        stack.move(pos, qBound(0, pos + (cmd == "Up" ? 1 : -1),
                               int(stack.size() - 1)));
      for (int j = 0; j < stack.size(); j++)
        s.layer(stack[j]).z = j;
      if (cmd == "Copy" && k > 0)
        reflowSheet(b, canvas->sheet);
    });
    if (cmd != "Delete")
      focusLayer(next);
  }
  void arrange() {
    QList<int> ids;
    for (int n = 0; n < layers->count(); ++n)
      if (layers->item(n)->isSelected())
        ids << rowKey(n);
    require(!ids.empty(),
            "Select artwork in Layers. Ctrl-click to select several rows.");
    int row = layers->currentRow();
    int key = row >= 0 && ids.contains(rowKey(row)) ? rowKey(row) : ids.first();
    QString name;
    for (int n = 0; n < layers->count(); ++n)
      if (rowKey(n) == key)
        name = layers->item(n)->text().simplified();
    auto proposal = arrangeDialog(this, b, canvas->sheet, ids, key, name);
    if (!proposal)
      return;
    edit([&] { sheet() = *proposal; });
    focusLayer(key);
    for (int n = 0; n < layers->count(); ++n)
      if (ids.contains(rowKey(n)))
        layers->item(n)->setSelected(true);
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
    layers->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layers->setToolTip("Ctrl-click to select layers • Double-click a folder to "
                       "fold or expand");
    layers->setMinimumHeight(132);
    layers->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panel->addWidget(layers, 3);
    auto buttons = new QGridLayout;
    buttons->setSpacing(4);
    panel->addLayout(buttons);
    int j = 0;
    for (QString name : {"Up", "Down", "Lock", "Copy", "Rename", "Delete",
                         "Group", "Ungroup", "Move to"}) {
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
    auto align = new QPushButton("Align && distribute…");
    align->setToolTip(
        "Ctrl-click layers to arrange them together • Ctrl+Shift+A");
    align->setStyleSheet(
        "QPushButton{background:#226253;color:white;padding:7px;border-radius:"
        "5px} QPushButton:hover{background:#13493d}");
    buttons->addWidget(align, 3, 0, 1, 3);
    connect(align, &QPushButton::clicked, this,
            [this] { run([this] { arrange(); }); });
    layers->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(
        layers, &QWidget::customContextMenuRequested, this, [this](QPoint pt) {
          auto item = layers->itemAt(pt);
          if (!item)
            return;
          if (!item->isSelected())
            layers->setCurrentItem(item);
          QMenu m;
          auto prop = m.addAction(
              canvas->many.empty() ? "Properties…" : "Selection properties…");
          if (canvas->many.empty() &&
              item->data(Qt::UserRole).toInt() >= Spread::folderBase)
            prop->setText("Transform group…");
          m.addSeparator();
          auto copy = m.addAction("Copy artwork");
          m.addAction(pasteAction);
          m.addAction(pasteHere);
          m.addSeparator();
          QMap<QAction *, QString> commands;
          for (QString name : {"Visible", "Lock", "Rename", "Copy", "Front",
                               "Up", "Down", "Back", "Delete"})
            commands[m.addAction(name == "Visible" ? "Show / hide"
                                 : name == "Copy"  ? "Duplicate"
                                 : name == "Lock"  ? "Lock / unlock"
                                                   : name)] = name;
          auto choice = m.exec(layers->viewport()->mapToGlobal(pt));
          if (!choice)
            return;
          if (choice == pasteAction || choice == pasteHere)
            return;
          if (choice == copy) {
            run([this] { copySelection(); });
            return;
          }
          if (choice == prop)
            canvas->inspect();
          else
            run([&] { layerAction(commands[choice]); });
        });
    connect(layers, &QListWidget::itemSelectionChanged, this, [this] {
      QList<int> ids;
      for (auto item : layers->selectedItems())
        ids << item->data(Qt::UserRole).toInt();
      canvas->selectIds(ids, false);
    });
    connect(layers, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
              int k = item->data(Qt::UserRole).toInt();
              if (k < Spread::folderBase) {
                canvas->inspect();
                return;
              }
              auto &folded = collapsed[sheet().id];
              if (!folded.remove(k))
                folded.insert(k);
              rebuildLayers();
              focusLayer(k);
            });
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
        if (layers->currentRow() < 0)
          return;
        int k = rowKey(layers->currentRow());
        run([&] { layerAction("Drop"); });
        rebuildLayers();
        focusLayer(k);
      });
    });
  }
  struct SwapSource {
    QString tab, spread, frame, photo;
  };
  std::optional<SwapSource> pending;
  QWidget *swapNotice = new QWidget;
  QLabel *swapName = new QLabel;
  QLabel *swapImage = new QLabel;
  void markTab(int i) {
    auto &doc = docs[i];
    doc.dirty = doc.needsRecovery = true;
    QString name =
        doc.file.isEmpty() ? doc.name : QFileInfo(doc.file).fileName();
    tabs->setTabText(i, "●  " + name.replace("&", "&&"));
  }
  void historyStep(bool redo) {
    auto &stack = redo ? future : past;
    if (stack.empty())
      return;
    QString link = stack.last().link;
    int partner = -1;
    if (!link.isEmpty()) {
      for (int i = 0; i < docs.size(); ++i) {
        if (i == current)
          continue;
        auto &other = redo ? docs.at(i).future : docs.at(i).past;
        for (int j = 0; j < other.size(); ++j)
          if (other.at(j).link == link) {
            require(j == other.size() - 1,
                    QString("%1 the more recent history in %2 first to keep "
                            "the swap linked.")
                        .arg(redo ? "Redo" : "Undo", tabs->tabText(i)));
            partner = i;
          }
      }
    }
    auto apply = [&](Document &d, int &index) {
      auto &take = redo ? d.future : d.past;
      auto &give = redo ? d.past : d.future;
      QString id = d.b.sheets.at(index).id;
      give.append(History(d.b, link));
      d.b = take.takeLast();
      index = qMin(index, int(d.b.sheets.size() - 1));
      for (int j = 0; j < d.b.sheets.size(); ++j)
        if (d.b.sheets.at(j).id == id) {
          index = j;
          break;
        }
      d.dirty = d.needsRecovery = true;
      d.selection.clear();
    };
    if (canvas->swapping)
      canvas->setSwap(false);
    if (partner >= 0) {
      apply(docs[partner], docs[partner].view);
      markTab(partner);
    }
    apply(*this, canvas->sheet);
    refresh();
    if (partner >= 0)
      statusBar()->showMessage(redo ? "Swap restored in both albums"
                                    : "Swap undone in both albums",
                               5000);
    else if (!link.isEmpty())
      statusBar()->showMessage(
          "Linked history unavailable. Only this album changed.", 6000);
  }
  void reorderSpread(int from, int to) {
    edit(
        [&] {
          moveSpread(b, from, to);
          canvas->sheet = to;
        },
        true);
    statusBar()->showMessage(
        QString("Moved to pages %1 – %2   •   Ctrl+Z to undo")
            .arg(2 * to)
            .arg(2 * to + 1),
        4500);
  }
  void pickSwap(int id) {
    if (!pending) {
      const auto &f = sheet().frames.at(id - 1);
      const auto &a = b.assets.constFind(f.asset).value();
      pending = SwapSource{recovery, sheet().id, f.id, f.asset};
      swapImage->setPixmap(QPixmap::fromImage(a.proxy.scaled(
          54, 38, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
      swapName->setText(QString("Swap %1 from %2   •   Choose another frame on "
                                "any spread or album tab")
                            .arg(a.name, label()));
      swapNotice->show();
      canvas->selectIds({id});
      canvas->setFocus();
      return;
    }
    auto origin = *pending;
    canvas->setSwap(false);
    int tab = current;
    if (recovery != origin.tab) {
      tab = -1;
      for (int i = 0; i < docs.size(); ++i)
        if (i != current && docs.at(i).recovery == origin.tab)
          tab = i;
    }
    require(tab >= 0, "The source album is closed.");
    auto &src = tab == current ? static_cast<Document &>(*this) : docs[tab];
    int index = -1, first = -1;
    for (int i = 0; i < src.b.sheets.size(); ++i) {
      auto &s = src.b.sheets.at(i);
      if (s.id != origin.spread)
        continue;
      index = i;
      for (int j = 0; j < s.frames.size(); ++j)
        if (s.frames.at(j).id == origin.frame &&
            s.frames.at(j).asset == origin.photo)
          first = j + 1;
      break;
    }
    require(first > 0, "The selected photo changed. Start a new swap.");
    if (tab == current && index == canvas->sheet && first == id)
      return;
    if (tab == current) {
      edit([&] { swapAcross(b, index, first, b, canvas->sheet, id); });
    } else {
      Book updated = src.b;
      edit([&] { swapAcross(updated, index, first, b, canvas->sheet, id); });
      QString link = uid();
      past.last().link = link;
      src.past.append(History(src.b, link));
      if (src.past.size() > 25)
        src.past.removeFirst();
      src.future.clear();
      src.b = std::move(updated);
      markTab(tab);
    }
    canvas->selectIds({id});
    statusBar()->showMessage(tab == current
                                 ? "Photos swapped   •   Ctrl+Z to undo"
                                 : "Swapped across albums   •   Ctrl+Z undoes "
                                   "both   •   Save both tabs",
                             6500);
  }
  void refresh() {
    if (canvas->swapping && !pending)
      canvas->setSwap(false);
    canvas->cancel();
    canvas->sheet = qBound(0, canvas->sheet, int(b.sheets.size() - 1));
    canvas->many.clear();
    canvas->folder = 0;
    canvas->selected = -1;
    canvas->element = -1;
    canvas->ghost = {};
    canvas->original = {};
    QSignalBlocker guard(pages);
    pages->clear();
    pages->setIconSize({92, 54});
    int emptyFrames = 0, photoCount = 0;
    QSet<QString> used;
    for (int i = 0; i < b.sheets.size(); i++) {
      auto &s = b.sheets[i];
      for (auto &f : s.frames)
        if (b.assets.constFind(f.asset)->placeholder())
          ++emptyFrames;
        else
          used.insert(f.asset);
      QString name = i == 0 ? "Front cover"
                     : i == b.sheets.size() - 1
                         ? "Back cover"
                         : QString("Pages %1 – %2").arg(2 * i).arg(2 * i + 1);
      pages->addItem(name + (s.layout.isEmpty() ? QString() : "\n" + s.layout) +
                     (s.locked ? "   • Locked" : ""));
      auto item = pages->item(i);
      bool drag = i > 0 && i < b.sheets.size() - 1 && !s.locked;
      item->setFlags(item->flags().setFlag(Qt::ItemIsDragEnabled, drag));
      item->setToolTip(drag ? "Drag above or below another spread to reorder"
                            : "Fixed position");
      pages->item(i)->setIcon(QIcon(thumbnail(b, i, {92, 54})));
    }
    pages->setCurrentRow(canvas->sheet);
    sheetChanged();
    rebuildLayers();
    auto key = photos->currentItem()
                   ? photos->currentItem()->data(Qt::UserRole).toString()
                   : QString();
    photos->clear();
    auto display = b.order;
    int sort = sortPhotos->currentIndex();
    if (sort)
      std::stable_sort(display.begin(), display.end(),
                       [&](const QString &first, const QString &second) {
                         const auto &x = b.assets.constFind(first).value(),
                                    &y = b.assets.constFind(second).value();
                         if (sort == 1)
                           return x.stars > y.stars;
                         return QString::compare(sort == 2 ? x.event : x.name,
                                                 sort == 2 ? y.event : y.name,
                                                 Qt::CaseInsensitive) < 0;
                       });
    for (const auto &id : std::as_const(display)) {
      auto &a = b.assets.constFind(id).value();
      if (a.placeholder())
        continue;
      ++photoCount;
      if ((libraryFilter->currentIndex() == 1 && used.contains(id)) ||
          (libraryFilter->currentIndex() == 2 && !a.favorite) ||
          (libraryFilter->currentIndex() == 3 && !used.contains(id)) ||
          (libraryFilter->currentIndex() == 4 && a.pick != Pick::Keep) ||
          (libraryFilter->currentIndex() == 5 && !a.rejected()) ||
          (libraryFilter->currentIndex() == 6 && !a.duplicate) ||
          (libraryFilter->currentIndex() == 7 && !a.soft) ||
          (libraryFilter->currentIndex() == 8 && a.stars < 4) ||
          (libraryFilter->currentIndex() == 9 && a.stars != 0) ||
          (libraryFilter->currentIndex() == 10 && a.rejected()))
        continue;
      if (!a.name.contains(search->text(), Qt::CaseInsensitive) &&
          !a.event.contains(search->text(), Qt::CaseInsensitive))
        continue;
      auto photoImage = QPixmap::fromImage(a.proxy.scaled(
          112, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
      QIcon icon(photoImage);
      icon.addPixmap(photoImage, QIcon::Selected);
      auto item = new QListWidgetItem(
          icon,
          (a.rejected()           ? QString("✕ ")
           : a.pick == Pick::Keep ? QString("● ")
                                  : QString()) +
              (a.stars ? QString::number(a.stars) + "★ " : QString()) +
              (a.favorite ? QString("♥ ") : QString()) +
              (used.contains(id) ? "✓ " : "") + a.name +
              (a.event.isEmpty() ? QString() : "\n" + a.event),
          photos);
      item->setData(Qt::UserRole, id);
      item->setToolTip(a.name + "  " + a.event +
                       QString("\n%1 × %2   ·   %3 stars")
                           .arg(a.pixels.width())
                           .arg(a.pixels.height())
                           .arg(a.stars) +
                       (a.soft ? "   ·   Possible blur" : "") +
                       (a.duplicate ? "   ·   Similar image" : "") +
                       (a.rejected() ? "   ·   Rejected" : ""));
      if (id == key)
        photos->setCurrentItem(item);
    }
    info->setText(
        QString("%1 photos   /   %2 used").arg(photoCount).arg(used.size()) +
        (emptyFrames ? QString("   /   %1 to fill").arg(emptyFrames)
                     : QString()));
    tabs->setTabText(current, (dirty ? QString("●  ") : QString()) +
                                  QString(label()).replace("&", "&&"));
    tabs->setTabToolTip(current, file.isEmpty() ? name : file);
    setWindowTitle((dirty ? QString("* ") : QString()) + label() +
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
    if (canvas->swapping)
      canvas->setSwap(false);
    Book before = b;
    int index = canvas->sheet;
    try {
      fn();
      for (const auto &id : QStringList(b.order)) {
        if (!b.assets.constFind(id)->placeholder())
          continue;
        bool used = false;
        for (const auto &spread : std::as_const(b.sheets))
          for (const auto &f : spread.frames)
            used |= f.asset == id;
        if (!used) {
          b.order.removeAll(id);
          b.assets.remove(id);
        }
      }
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
    dirty = needsRecovery = true;
    refresh();
  }
  QStringList chosenPhotos() const {
    QStringList ids;
    for (int i = 0; i < photos->count(); ++i)
      if (photos->item(i)->isSelected())
        ids << photos->item(i)->data(Qt::UserRole).toString();
    return ids;
  }
  bool dropPhotos(int target, QPoint point, QStringList paths) {
    bool done = false;
    run([&] {
      QStringList keys = paths.empty() ? chosenPhotos() : QStringList{};
      QList<int> placed;
      int duplicates = 0;
      edit([&] {
        for (auto path : paths) {
          QFile f(path);
          require(QFileInfo(path).isFile() && f.open(QIODevice::ReadOnly) &&
                      f.size() <= 128 * 1024 * 1024,
                  "Cannot open " + path);
          keys << importPhoto(b, path, f.readAll(), duplicates);
        }
        keys.removeDuplicates();
        placed = placePhotos(b, canvas->sheet, target, point, keys);
        if (!target)
          reflowSheet(b, canvas->sheet);
      });
      canvas->selectIds(placed);
      canvas->setFocus();
      done = true;
      statusBar()->showMessage(
          QString("%1 placed   •   %2 extra in library   •   Ctrl+Z to undo")
                  .arg(placed.size())
                  .arg(keys.size() - placed.size()) +
              (duplicates ? QString("   •   %1 existing originals reused")
                                .arg(duplicates)
                          : QString()),
          6000);
    });
    return done;
  }
  void autoFill() {
    QDialog dlg(this);
    dlg.setWindowTitle("Auto fill placeholders");
    dlg.setMinimumWidth(420);
    auto form = new QFormLayout(&dlg);
    auto scope = new QComboBox;
    scope->addItems({"Entire album", "Current sheet"});
    auto source = new QComboBox;
    auto selected = chosenPhotos();
    source->addItems({"Unused photos", "Unused favourites",
                      QString("Selected photos (%1)").arg(selected.size())});
    auto mode = new QComboBox;
    mode->addItems({"Library order", "Best fit for each frame"});
    form->addRow("Fill", scope);
    form->addRow("From", source);
    form->addRow("Match", mode);
    bool dark = studioDark(this);
    auto proof = new QLabel;
    proof->setAlignment(Qt::AlignCenter);
    proof->setStyleSheet(
        dark ? "background:#263643;border-radius:6px;padding:8px"
             : "background:#e7ece9;border-radius:6px;padding:8px");
    auto previewSheets = new QComboBox;
    form->addRow("Preview", previewSheets);
    form->addRow(proof);
    auto summary = new QLabel;
    summary->setStyleSheet(
        dark ? "background:#1b3834;color:#e3edf1;padding:14px;border-radius:6px"
             : "background:#e0eee9;padding:14px;border-radius:6px");
    form->addRow(summary);
    auto note = new QLabel;
    note->setWordWrap(true);
    form->addRow(note);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto fill = buttons->addButton("Fill frames", QDialogButtonBox::AcceptRole);
    fill->setStyleSheet(
        dark ? "QPushButton{background:#20564b;color:white;border:1px solid "
               "#20564b;padding:8px} "
               "QPushButton:disabled{background:#22303b;color:#728691;"
               "border:1px solid #394957}"
             : "QPushButton{background:#20564b;color:white;padding:8px} "
               "QPushButton:disabled{background:#cfdad5;color:#53655e}");
    form->addRow(buttons);
    FillPlan plan;
    Book draft;
    auto showSheet = [&] {
      if (previewSheets->currentIndex() >= 0)
        proof->setPixmap(
            thumbnail(draft, previewSheets->currentData().toInt(), {380, 180}));
    };
    connect(previewSheets, &QComboBox::currentIndexChanged, &dlg, showSheet);
    auto preview = [&] {
      QStringList pool;
      for (auto &id : std::as_const(b.order))
        if (source->currentIndex() != 1 || b.assets.constFind(id)->favorite)
          pool << id;
      bool explicitSelection = source->currentIndex() == 2;
      plan = planFill(b, scope->currentIndex() ? canvas->sheet : -1,
                      explicitSelection ? selected : pool,
                      mode->currentIndex() == 1, !explicitSelection);
      QSignalBlocker block(previewSheets);
      int old = previewSheets->currentData().toInt();
      bool hadSheet = previewSheets->currentIndex() >= 0;
      previewSheets->clear();
      bool available = !plan.changes.empty();
      previewSheets->setEnabled(available);
      proof->setVisible(available);
      if (available) {
        draft = b;
        applyFill(draft, plan);
        int last = -1;
        for (auto &change : std::as_const(plan.changes)) {
          if (change.sheet == last)
            continue;
          last = change.sheet;
          previewSheets->addItem(pages->item(last)->text().section('\n', 0, 0),
                                 last);
        }
        if (hadSheet)
          previewSheets->setCurrentIndex(qMax(0, previewSheets->findData(old)));
        showSheet();
      } else
        previewSheets->addItem("No frames to preview");
      summary->setText(QString("<b>%1 of %2</b> empty frames will be "
                               "filled<br>%3 locked, pinned or hidden")
                           .arg(plan.changes.size())
                           .arg(plan.empty)
                           .arg(plan.protectedCount));
      note->setText(
          !plan.empty ? "No placeholders here. Open Template manager to choose "
                        "a design."
          : plan.changes.empty()
              ? "Choose another source, import photos or unlock placeholders."
          : explicitSelection
              ? "Selected photos may already appear elsewhere in this album. "
                "Existing placements stay intact."
              : "Each photo is used once. Existing placements stay intact. "
                "Undo the entire fill with Ctrl+Z.");
      fill->setEnabled(!plan.changes.empty());
    };
    for (auto combo : {scope, source, mode})
      connect(combo, &QComboBox::currentIndexChanged, &dlg, preview);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    preview();
    if (!dlg.exec() || plan.changes.empty())
      return;
    edit(
        [&] {
          applyFill(b, plan);
          canvas->sheet = plan.changes.first().sheet;
        },
        true);
    statusBar()->showMessage(
        QString(
            "%1 frames filled   •   %2 remaining in range   •   Ctrl+Z to undo")
            .arg(plan.changes.size())
            .arg(plan.empty - plan.changes.size()),
        7000);
  }
  void place() {
    require(photos->currentItem(), "Select a photograph");
    auto key = photos->currentItem()->data(Qt::UserRole).toString();
    edit([&] {
      auto &fs = sheet().frames;
      if (canvas->selected >= 0) {
        require(!sheet().blocked(frame().layer) && !frame().pinned,
                "Unpin this frame first");
        frame().asset = key;
        frame().zoom = 1;
        frame().x = frame().y = .5;
      } else {
        for (auto &f : fs)
          require(!sheet().blocked(f.layer) && !f.pinned,
                  "Unpin before reflow");
        if (sheet().reflow) {
          fs.append(Frame{key});
          reflowSheet(b, canvas->sheet);
          return;
        }
        if (sheet().theme >= firstIndianTheme) {
          for (auto &f : fs)
            if (!f.pinned && !sheet().blocked(f.layer) &&
                !sheet().hidden(f.layer) &&
                b.assets.constFind(f.asset)->placeholder()) {
              f.asset = key;
              return;
            }
          require(false, "Choose an existing frame to replace or drag onto "
                         "empty space to add a photo.");
        }
        if (sheet().theme) {
          fs.append(Frame{key});
          sheet() = b.alternatives(canvas->sheet, WeddingOptions{sheet().theme})
                        .first();
          return;
        }
        auto boxes = recipe(b.span(canvas->sheet), b.height, fs.size() + 1, 0);
        fs.append(Frame{key});
        for (int i = 0; i < fs.size(); i++) {
          fs[i].mask.clear();
          fs[i].cell.reset();
          fs[i].rect = boxes[i];
        }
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
    int other = findOpen(path);
    require(other < 0 || other == current,
            "This album is open in another tab. Choose a different filename.");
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
        this, "Unsaved changes", "Save changes to " + label() + "?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (choice == QMessageBox::Discard) {
      QFile::remove(recovery);
      return true;
    }
    return choice == QMessageBox::Save && save();
  }
  QTabBar *tabs = new QTabBar;
  QList<Document> docs;
  int current = -1, serial = 0;
  QString directory, templates;
  QString label() const {
    return file.isEmpty() ? name : QFileInfo(file).fileName();
  }
  void switchTo(int index) {
    if (index == current || index < 0)
      return;
    QSignalBlocker block(tabs), filterBlock(search);
    if (current >= 0) {
      view = canvas->sheet;
      scale = canvas->zoom;
      offset = canvas->pan;
      selection = canvas->ids();
      filter = search->text();
      selectedPhotos.clear();
      for (auto item : photos->selectedItems())
        selectedPhotos.insert(item->data(Qt::UserRole).toString());
      docs[current] = std::move(static_cast<Document &>(*this));
    }
    current = index;
    static_cast<Document &>(*this) = std::move(docs[current]);
    tabs->setCurrentIndex(current);
    search->setText(filter);
    photos->clear();
    canvas->sheet = view;
    canvas->zoom = scale;
    canvas->pan = offset;
    canvas->zoomChanged(qRound(scale * 100));
    refresh();
    for (int i = 0; i < photos->count(); ++i) {
      auto item = photos->item(i);
      if (selectedPhotos.contains(item->data(Qt::UserRole).toString())) {
        photos->setCurrentItem(item, QItemSelectionModel::Select);
      }
    }
    canvas->selectIds(selection);
    canvas->setFocus();
  }
  void load(Book next, QString path, QString title = {}, QString restore = {}) {
    Document doc;
    doc.b = std::move(next);
    doc.file = path;
    doc.dirty = doc.needsRecovery = !title.isEmpty();
    doc.name = title.isEmpty() ? QString("Untitled %1").arg(++serial) : title;
    doc.recovery = restore.isEmpty()
                       ? directory + "/recovery-" + uid() + ".ophoto"
                       : restore;
    docs.append(std::move(doc));
    QSignalBlocker block(tabs);
    tabs->addTab("");
    switchTo(tabs->count() - 1);
  }
  int findOpen(QString path) const {
    if (!QFileInfo::exists(path))
      return -1;
    for (int i = 0; i < docs.size(); ++i) {
      const auto &other = i == current ? file : docs.at(i).file;
      if (!other.isEmpty() && QFileInfo(other) == QFileInfo(path))
        return i;
    }
    return -1;
  }
  void closeTab(int index, bool exiting = false) {
    switchTo(index);
    if (!leave())
      return;
    QSignalBlocker block(tabs);
    if (pending && pending->tab == recovery)
      canvas->setSwap(false);
    tabs->removeTab(index);
    docs.removeAt(index);
    current = -1;
    if (docs.isEmpty()) {
      if (!exiting)
        load(Book(), {});
    } else
      switchTo(tabs->currentIndex());
  }
  void closeEvent(QCloseEvent *e) override {
    e->ignore();
    if (canvas->cropDraft)
      canvas->finishCrop(true);
    if (canvas->typing) {
      canvas->finishText(true);
      if (canvas->typing)
        return;
    }
    run([&] {
      while (current >= 0) {
        int count = tabs->count();
        closeTab(current, true);
        if (count == tabs->count())
          return;
      }
      e->accept();
    });
  }
  void saveTemplate() {
    QFileDialog dialog(this, "Save album as template", templates,
                       "Omega template (*.otemplate)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("otemplate");
    if (!dialog.exec())
      return;
    auto path = dialog.selectedFiles().first();
    require(path.endsWith(".otemplate", Qt::CaseInsensitive),
            "Use the .otemplate extension.");
    if (QMessageBox::question(
            this, "Save custom template",
            "Save all sheets with photo placeholders? Text, titles and group "
            "names remain. Check them for personal details before sharing.") !=
        QMessageBox::Yes)
      return;
    makeTemplate(b).save(path);
    statusBar()->showMessage("Saved template  •  " + path, 6000);
  }
  void useTemplate(bool builtIn = false) {
    auto choice = builtIn ? indianGallery(this, b, canvas->sheet)
                          : templateGallery(this, templates, b, canvas->sheet);
    if (!choice)
      return;
    if (choice->sheet < 0)
      load(choice->design, {}, choice->name + " (copy)");
    else
      edit([&] {
        applyTemplate(b, canvas->sheet, choice->design, choice->sheet);
      });
    statusBar()->showMessage(
        "Drag photos onto frames or choose Auto fill placeholders.", 8000);
  }
  void reviewLibrary() {
    Book draft = b;
    if (!photoManager(this, draft))
      return;
    edit([&] { b = draft; }, true);
    statusBar()->showMessage(
        "Photo review applied   •   Originals preserved   •   Ctrl+Z to undo",
        6500);
  }
  void rateLibrary(int value) {
    auto ids = chosenPhotos();
    require(!ids.empty(), "Select photos to rate.");
    edit(
        [&] {
          for (auto &id : ids)
            b.assets[id].stars = value;
        },
        true);
    QSet<QString> keep(ids.begin(), ids.end());
    photos->clearSelection();
    for (int i = 0; i < photos->count(); ++i)
      if (keep.contains(photos->item(i)->data(Qt::UserRole).toString()))
        photos->item(i)->setSelected(true);
    statusBar()->showMessage(
        QString("%1 photos   •   %2 stars   •   Ctrl+Z to undo")
            .arg(ids.size())
            .arg(value),
        4000);
  }
  QString importPhoto(Book &book, const QString &path, const QByteArray &data,
                      int &duplicates) {
    auto size = book.order.size();
    QString key = book.add(path, data);
    if (book.order.size() == size)
      ++duplicates;
    else
      book.assets[key].event = eventFromPath(path);
    return key;
  }
  void importPhotoPaths(const QStringList &paths) {
    if (paths.empty())
      return;
    QProgressDialog progress("Importing photographs", "Cancel", 0, paths.size(),
                             this);
    progress.setWindowModality(Qt::ApplicationModal);
    QStringList failed;
    int duplicates = 0;
    Book next = b;
    for (int i = 0; i < paths.size(); i++) {
      progress.setValue(i);
      if (progress.wasCanceled())
        return;
      QFile f(paths[i]);
      try {
        require(f.open(QIODevice::ReadOnly) && f.size() <= 128 * 1024 * 1024,
                "File inaccessible");
        importPhoto(next, paths[i], f.readAll(), duplicates);
      } catch (...) {
        failed << QFileInfo(paths[i]).fileName();
      }
    }
    progress.setValue(paths.size());
    int added = next.order.size() - b.order.size();
    if (added)
      edit([&] { b = next; }, true);
    statusBar()->showMessage(
        QString("%1 imported   •   %2 exact %3 skipped   •   Ctrl+Shift+B to "
                "review")
            .arg(added)
            .arg(duplicates)
            .arg(duplicates == 1 ? "duplicate" : "duplicates"),
        12000);
    if (!failed.empty())
      QMessageBox::warning(this, "Skipped images", failed.join("\n"));
  }
  void importPhotos() {
    auto paths = QFileDialog::getOpenFileNames(
        this, "Import photographs", {},
        "Photos (*.jpg *.jpeg *.png *.tif *.tiff)");
    importPhotoPaths(paths);
  }
  void importFolder() {
    auto dir = QFileDialog::getExistingDirectory(this, "Import photo folder");
    if (dir.isEmpty())
      return;
    QStringList paths;
    QDirIterator it(dir, {"*.jpg", "*.jpeg", "*.png", "*.tif", "*.tiff"},
                    QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
      paths << it.next();
    std::sort(paths.begin(), paths.end());
    require(!paths.empty(), "No supported photos found in that folder.");
    importPhotoPaths(paths);
  }
  void showPreview(bool autoPlay = false) {
    canvas->setSwap(false);
    Flipbook preview(this, b, autoPlay ? 0 : canvas->sheet);
    if (autoPlay)
      preview.setPlaying(true);
    preview.setWindowState(Qt::WindowFullScreen);
    preview.exec();
    canvas->setFocus();
  }
  void crop() {
    auto &f = frame();
    require(!sheet().blocked(f.layer) && !f.pinned, "Unpin this frame first");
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
  Studio() {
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
    auto brand = new QLabel("Ω  STUDIO");
    brand->setObjectName("brand");
    bar->addWidget(brand);
    bar->addSeparator();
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
                if (s.blocked(f.layer) || f.pinned ||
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
    for (auto a : bar->actions()) {
      if (a->text() == "Title" || a->text() == "Crop / caption" ||
          a->text() == "Import photos")
        bar->removeAction(a);
      if (a->text() == "Auto design" || a->text() == "Preflight")
        bar->insertSeparator(a);
    }
    bar->addSeparator();
    auto tools = addToolBar("Design");
    tools->setObjectName("tools");
    tools->setMovable(false);
    tools->setIconSize({18, 18});
    tools->setToolButtonStyle(Qt::ToolButtonIconOnly);
    auto tool = [&](QString name, QString, std::function<void()> fn,
                    QString key = "") {
      action(design, name, fn, key);
      auto a = design->actions().last();
      a->setIcon(toolIcon(name));
      a->setIconVisibleInMenu(false);
      a->setToolTip(key.isEmpty() ? name : name + " (" + key + ")");
      tools->addAction(a);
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
    tools->addAction(copyAction);
    tools->addAction(pasteAction);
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
    canvas->textMode = [this, left, right, bar, tools, help, strip, context,
                        swapButton](bool active) {
      swapButton->setEnabled(!active);
      context->setEnabled(!active);
      strip->setEnabled(!active);
      left->setEnabled(!active);
      right->setEnabled(!active);
      menuBar()->setEnabled(!active);
      bar->setEnabled(!active);
      tools->setEnabled(!active);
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
    for (auto a : tools->actions()) {
      if (a->text() == "Page layouts" || a->text() == "Properties / opacity" ||
          a->text() == "Align") {
        auto btn =
            new QPushButton(a->text() == "Properties / opacity" ? "Properties"
                            : a->text() == "Page layouts"       ? "Grids"
                                                                : a->text());
        btn->setToolTip(a->text() + "   " + a->shortcut().toString());
        quick->addWidget(btn);
        connect(btn, &QPushButton::clicked, a, &QAction::trigger);
        tools->removeAction(a);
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
    if (current < 0)
      load(Book(), {});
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
