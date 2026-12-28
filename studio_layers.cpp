#include "studio.h"

void Studio::copySelection() {
  clipboard = captureArtwork(b, canvas->sheet, canvas->ids());
  pasteAction->setEnabled(true);
  pasteHere->setEnabled(true);
  statusBar()->showMessage(QString("Copied %1 layer(s)   •   Choose an album "
                                   "or spread and press Ctrl+V")
                               .arg(clipboard->roots.size()),
                           4500);
}
void Studio::pasteSelection(const ArtworkClip &clip, bool inPlace) {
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

void Studio::sheetChanged() {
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

void Studio::run(std::function<void()> fn) {
  try {
    fn();
  } catch (std::exception &e) {
    QMessageBox::warning(this, "Omega Photobook Studio",
                         QString::fromUtf8(e.what()));
  }
}


void Studio::mirrorSelection(const QList<int> &ids) {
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
void Studio::removeMany() {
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
void Studio::focusLayer(int k) {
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
void Studio::rebuildLayers() {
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
void Studio::layerAction(QString cmd) {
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
void Studio::arrange() {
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
void Studio::addLayers(QVBoxLayout *panel) {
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

void Studio::markTab(int i) {
  auto &doc = docs[i];
  doc.dirty = doc.needsRecovery = true;
  QString name =
      doc.file.isEmpty() ? doc.name : QFileInfo(doc.file).fileName();
  tabs->setTabText(i, "●  " + name.replace("&", "&&"));
}
void Studio::historyStep(bool redo) {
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
void Studio::reorderSpread(int from, int to) {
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
void Studio::pickSwap(int id) {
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
void Studio::refresh() {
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
    QString reviewTag = s.review.status == "approved" ? "  •  ✓ Approved"
                        : s.review.status == "changes" ? "  •  ✎ Changes"
                                                       : QString();
    pages->addItem(name + (s.layout.isEmpty() ? QString() : "\n" + s.layout) +
                   (s.locked ? "   • Locked" : "") + reviewTag);
    auto item = pages->item(i);
    bool drag = i > 0 && i < b.sheets.size() - 1 && !s.locked;
    item->setFlags(item->flags().setFlag(Qt::ItemIsDragEnabled, drag));
    QString tip = drag ? "Drag above or below another spread to reorder"
                       : "Fixed position";
    if (!s.review.comment.isEmpty())
      tip += "\nClient note: " + s.review.comment;
    item->setToolTip(tip);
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
void Studio::edit(std::function<void()> fn, bool anywhere) {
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
QStringList Studio::chosenPhotos() const {
  QStringList ids;
  for (int i = 0; i < photos->count(); ++i)
    if (photos->item(i)->isSelected())
      ids << photos->item(i)->data(Qt::UserRole).toString();
  return ids;
}
bool Studio::dropPhotos(int target, QPoint point, QStringList paths) {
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
void Studio::autoFill() {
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
void Studio::place() {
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
