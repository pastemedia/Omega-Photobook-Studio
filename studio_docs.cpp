#include "studio.h"

bool Studio::save(bool as) {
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
bool Studio::leave() {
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

QString Studio::label() const {
  return file.isEmpty() ? name : QFileInfo(file).fileName();
}
void Studio::switchTo(int index) {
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
void Studio::load(Book next, QString path, QString title, QString restore) {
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
int Studio::findOpen(QString path) const {
  if (!QFileInfo::exists(path))
    return -1;
  for (int i = 0; i < docs.size(); ++i) {
    const auto &other = i == current ? file : docs.at(i).file;
    if (!other.isEmpty() && QFileInfo(other) == QFileInfo(path))
      return i;
  }
  return -1;
}
void Studio::closeTab(int index, bool exiting) {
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
void Studio::closeEvent(QCloseEvent *e) {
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
void Studio::saveTemplate() {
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
void Studio::useTemplate(bool builtIn) {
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
void Studio::reviewLibrary() {
  Book draft = b;
  if (!photoManager(this, draft))
    return;
  edit([&] { b = draft; }, true);
  statusBar()->showMessage(
      "Photo review applied   •   Originals preserved   •   Ctrl+Z to undo",
      6500);
}
void Studio::rateLibrary(int value) {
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
QString Studio::importPhoto(Book &book, const QString &path, const QByteArray &data,
                    int &duplicates) {
  auto size = book.order.size();
  QString key = book.add(path, data);
  if (book.order.size() == size)
    ++duplicates;
  else
    book.assets[key].event = eventFromPath(path);
  return key;
}

QString Studio::importLinkedPhoto(Book &book, const QString &path,
                                  int &duplicates) {
  auto size = book.order.size();
  QString key = book.addLinked(path);
  if (book.order.size() == size)
    ++duplicates;
  else
    book.assets[key].event = eventFromPath(path);
  return key;
}

void Studio::importPhotoPaths(const QStringList &paths) {
  if (paths.empty())
    return;
  QStringList failed;
  int duplicates = 0;
  Book next = b;
  bool completed = runBackground(
      this, "Importing photographs…", paths.size(),
      [&](const std::function<bool(int, int)> &report) {
        for (int i = 0; i < paths.size(); i++) {
          if (!report(i, paths.size()))
            return;
          try {
            importLinkedPhoto(next, paths[i], duplicates);
          } catch (...) {
            failed << QFileInfo(paths[i]).fileName();
          }
        }
        report(paths.size(), paths.size());
      });
  if (!completed)
    return;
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

void Studio::exportProofPdf() {
  bool ok;
  auto format = QInputDialog::getItem(this, "PDF export", "Interior format",
                                      {"Single pages", "Two-page spreads"}, 0,
                                      false, &ok);
  if (!ok)
    return;
  auto path =
      QFileDialog::getSaveFileName(this, "Customer proof", {}, "PDF (*.pdf)");
  if (path.isEmpty())
    return;
  if (!path.endsWith(".pdf", Qt::CaseInsensitive))
    path += ".pdf";
  const bool spreads = format == "Two-page spreads";
  const Book snapshot = b;
  bool completed = runBackground(
      this, "Exporting proof PDF…", 1,
      [&](const std::function<bool(int, int)> &report) {
        report(0, 1);
        snapshot.proof(path, spreads);
        report(1, 1);
      });
  if (completed)
    statusBar()->showMessage("Saved " + path);
}

void Studio::exportClientProof() {
  QString path = QFileDialog::getSaveFileName(
      this, "Export client proofing flipbook", label() + "-proof.html",
      "HTML flipbook (*.html)");
  if (path.isEmpty())
    return;
  if (!path.endsWith(".html", Qt::CaseInsensitive))
    path += ".html";
  const Book snapshot = b;
  const QString title = label();
  bool completed = runBackground(
      this, "Building HTML proofing flipbook…", snapshot.sheets.size(),
      [&](const std::function<bool(int, int)> &report) {
        exportClientProofHtml(snapshot, path, title, 1600, report);
      });
  if (completed)
    statusBar()->showMessage("Saved client proofing flipbook  •  " + path,
                             8000);
}

void Studio::importClientReview() {
  QString path = QFileDialog::getOpenFileName(
      this, "Import client review notes", {}, "Review JSON (*.json)");
  if (path.isEmpty())
    return;
  ReviewImportSummary summary;
  edit(
      [&] { summary = importClientReviewJson(b, path); },
      true);
  statusBar()->showMessage(
      QString("Imported %1 spread notes  •  %2 approved  •  %3 changes  •  %4 "
              "comments")
          .arg(summary.matched)
          .arg(summary.approved)
          .arg(summary.changes)
          .arg(summary.comments),
      10000);
  showClientNotes();
}

void Studio::showClientNotes() {
  QDialog dlg(this);
  dlg.setWindowTitle("Client review notes");
  dlg.resize(fitDialogSize(&dlg, {720, 440}));
  QVBoxLayout layout(&dlg);
  QTableWidget table(b.sheets.size(), 3);
  table.setHorizontalHeaderLabels({"Spread", "Status", "Comment"});
  table.setSelectionBehavior(QAbstractItemView::SelectRows);
  table.setSelectionMode(QAbstractItemView::SingleSelection);
  table.setEditTriggers(QAbstractItemView::NoEditTriggers);
  table.verticalHeader()->hide();
  table.horizontalHeader()->setStretchLastSection(true);
  table.setColumnWidth(0, 150);
  table.setColumnWidth(1, 130);
  int count = 0;
  for (int i = 0; i < b.sheets.size(); ++i) {
    const auto &s = b.sheets[i];
    QString name = i == 0 ? "Front cover"
                   : i == b.sheets.size() - 1
                       ? "Back cover"
                       : QString("Pages %1 – %2").arg(2 * i).arg(2 * i + 1);
    QString status = s.review.status == "approved" ? "✓ Approved"
                     : s.review.status == "changes" ? "✎ Changes"
                                                    : "Pending";
    if (!s.review.empty())
      ++count;
    table.setItem(i, 0, new QTableWidgetItem(name));
    table.setItem(i, 1, new QTableWidgetItem(status));
    table.setItem(i, 2, new QTableWidgetItem(s.review.comment));
    if (s.review.status == "approved")
      table.item(i, 1)->setForeground(QColor("#0f7d64"));
    else if (s.review.status == "changes")
      table.item(i, 1)->setForeground(QColor("#b86b11"));
  }
  layout.addWidget(new QLabel(
      QString("%1 of %2 spreads have client review feedback. Double-click a row "
              "to jump to that spread.")
          .arg(count)
          .arg(b.sheets.size())));
  layout.addWidget(&table, 1);
  QHBoxLayout row;
  auto jump = new QPushButton("Jump to spread");
  auto clear = new QPushButton("Clear note");
  auto close = new QPushButton("Close");
  row.addWidget(jump);
  row.addWidget(clear);
  row.addStretch();
  row.addWidget(close);
  layout.addLayout(&row);
  auto doJump = [&] {
    int r = table.currentRow();
    if (r < 0 || r >= b.sheets.size())
      return;
    canvas->sheet = r;
    refresh();
    dlg.accept();
  };
  connect(&table, &QTableWidget::cellDoubleClicked, &dlg,
          [&](int, int) { doJump(); });
  connect(jump, &QPushButton::clicked, &dlg, doJump);
  connect(clear, &QPushButton::clicked, &dlg, [&] {
    int r = table.currentRow();
    if (r < 0 || r >= b.sheets.size() || b.sheets[r].review.empty())
      return;
    edit([&] { b.sheets[r].review = {}; }, true);
    table.item(r, 1)->setText("Pending");
    table.item(r, 1)->setForeground(palette().text().color());
    table.item(r, 2)->setText({});
  });
  connect(close, &QPushButton::clicked, &dlg, &QDialog::reject);
  dlg.exec();
}

void Studio::exportLab(bool singles) {
  auto dir = QFileDialog::getExistingDirectory(
      this, singles ? "Parent folder for lab-pages"
                    : "Parent folder for new lab-spreads directory");
  if (dir.isEmpty())
    return;
  const QString outDir = dir + (singles ? "/lab-pages" : "/lab-spreads");
  const Book snapshot = b;
  bool completed = runBackground(
      this, "Exporting 300 ppi RGB JPEGs…", 1,
      [&](const std::function<bool(int, int)> &report) {
        report(0, 1);
        snapshot.lab(outDir, 300, singles);
        report(1, 1);
      });
  if (completed)
    statusBar()->showMessage("Saved " + outDir);
}

void Studio::importPhotos() {
  auto paths = QFileDialog::getOpenFileNames(
      this, "Import photographs", {},
      "Photos (*.jpg *.jpeg *.png *.tif *.tiff *.webp *.dng *.cr3 *.cr2 *.nef "
      "*.arw *.raf *.rw2 *.orf)");
  importPhotoPaths(paths);
}
void Studio::importFolder() {
  auto dir = QFileDialog::getExistingDirectory(this, "Import photo folder");
  if (dir.isEmpty())
    return;
  QStringList paths;
  QDirIterator it(dir,
                  {"*.jpg", "*.jpeg", "*.png", "*.tif", "*.tiff", "*.webp",
                   "*.dng", "*.cr3", "*.cr2", "*.nef", "*.arw", "*.raf",
                   "*.rw2", "*.orf"},
                  QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext())
    paths << it.next();
  std::sort(paths.begin(), paths.end());
  require(!paths.empty(), "No supported photos found in that folder.");
  importPhotoPaths(paths);
}
void Studio::showPreview(bool autoPlay) {
  canvas->setSwap(false);
  Flipbook preview(this, b, autoPlay ? 0 : canvas->sheet);
  if (autoPlay)
    preview.setPlaying(true);
  preview.setWindowState(Qt::WindowFullScreen);
  preview.exec();
  canvas->setFocus();
}
void Studio::crop() {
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
