#include "workspace.h"

ArtworkClip captureArtwork(const Book &book, int index, const QList<int> &ids) {
  const auto &sheet = book.sheets.at(index);
  auto clip = copyArtwork(sheet, ids);
  for (int id : selectionLeaves(sheet, ids)) {
    if (id <= 0)
      continue;
    const auto &key = sheet.frames.at(id - 1).asset;
    clip.photos.insert(key, book.assets.value(key));
  }
  return clip;
}

void importPhotosFromClip(Book &book, const ArtworkClip &clip) {
  for (auto it = clip.photos.cbegin(); it != clip.photos.cend(); ++it) {
    if (book.assets.contains(it.key()))
      continue;
    require((it->linked() ? book.addLinked(it->sourcePath)
                          : book.add(it->name, it->bytes)) == it.key(),
            "Invalid photo in clipboard.");
    book.assets[it.key()] = it.value();
  }
}

static QString placeholder(Book &book) {
  QImage tile(512, 512, QImage::Format_RGB32);
  tile.fill(QColor("#dae6e2"));
  QPainter p(&tile);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(
      QPen(QColor("#668c84"), 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.drawRoundedRect(190, 206, 132, 100, 12, 12);
  p.drawEllipse(QPoint(285, 236), 10, 10);
  p.drawPolyline(
      QPolygon{{192, 284}, {233, 244}, {270, 280}, {286, 264}, {320, 296}});
  p.end();
  tile.setText("OmegaTemplatePlaceholder", "1");
  QBuffer png;
  png.open(QIODevice::WriteOnly);
  require(tile.save(&png, "PNG"), "Could not create template placeholder.");
  return book.add("Replace photo.png", png.data());
}

// Regenerate even when reading an external template. Never import its
// originals.
Book makeTemplate(Book book) {
  book.assets.clear();
  book.order.clear();
  QString key;
  for (auto &sheet : book.sheets) {
    sheet.id = uid();
    sheet.locked = false;
    sheet.reflow = false;
    for (auto &folder : sheet.folders)
      folder.locked = false;
    for (auto &f : sheet.frames) {
      if (key.isEmpty())
        key = placeholder(book);
      f.id = uid();
      f.asset = key;
      f.caption.clear();
      f.layer.name.clear();
      f.pinned = f.layer.locked = false;
      f.x = f.y = .5;
      f.zoom = 1;
    }
  }
  return book;
}

void applyTemplate(Book &book, int index, const Book &design, int source) {
  require(book.span(index) == design.span(source) &&
              book.height == design.height &&
              (book.span(index) == book.width) ==
                  (design.span(source) == design.width),
          "Choose a matching page size and sheet type.");
  const auto &old = book.sheets.at(index);
  require(!old.locked, "Unlock the destination spread first.");
  for (int id : old.stack(true))
    require(!old.fixed(id), "Unlock and unpin the destination artwork first.");
  auto next = design.sheets.at(source);
  next.id = old.id;
  QString empty;
  for (int i = 0; i < next.frames.size(); ++i) {
    if (i >= old.frames.size() && empty.isEmpty())
      empty = placeholder(book);
    auto &frame = next.frames[i];
    frame.id = uid();
    frame.asset = i < old.frames.size() ? old.frames.at(i).asset : empty;
  }
  book.sheets[index] = next;
}
