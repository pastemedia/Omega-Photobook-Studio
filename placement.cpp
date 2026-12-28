#include "placement.h"
#include "production.h"
#include <cmath>

static bool editable(const Spread &s, int frame) {
  return !s.fixed(frame + 1) && !s.hidden(s.frames.at(frame).layer);
}
static void replacePhoto(Frame &frame, const QString &key) {
  frame.asset = key;
  frame.zoom = 1;
  frame.x = frame.y = .5;
  frame.caption.clear();
  frame.tone = {};
}
static void protectFrameFaces(const Book &book, int sheetIdx, Frame &f) {
  if (f.pinned || !book.assets.contains(f.asset))
    return;
  const auto &asset = book.assets.constFind(f.asset).value();
  if (asset.placeholder())
    return;
  auto faces = cachedDetectFaces(f.asset, asset.proxy);
  if (!faces.isEmpty())
    positionFaces(f, asset.pixels, faces,
                  book.span(sheetIdx) > book.width ? book.width : 0);
}

FillPlan planFill(const Book &book, int index, QStringList candidates,
                  bool bestFit, bool unusedOnly) {
  FillPlan result;
  QSet<QString> excluded;
  if (unusedOnly)
    for (const auto &sheet : book.sheets)
      for (const auto &f : sheet.frames)
        excluded.insert(f.asset);
  struct Candidate {
    QString id;
    double ratio;
  };
  QList<Candidate> pool;
  for (const auto &id : std::as_const(candidates)) {
    auto asset = book.assets.constFind(id);
    if (asset == book.assets.end() || excluded.contains(id) ||
        asset->placeholder() || (unusedOnly && asset->rejected()))
      continue;
    excluded.insert(id);
    pool.append(
        Candidate{id, double(asset->pixels.width()) / asset->pixels.height()});
  }
  for (int i = 0; i < book.sheets.size(); ++i) {
    if (index >= 0 && index != i)
      continue;
    const auto &sheet = book.sheets.at(i);
    for (int j = 0; j < sheet.frames.size(); ++j) {
      const auto &frame = sheet.frames.at(j);
      if (!book.assets.constFind(frame.asset)->placeholder())
        continue;
      ++result.empty;
      if (!editable(sheet, j)) {
        ++result.protectedCount;
        continue;
      }
      if (pool.empty())
        continue;
      int pick = 0;
      if (bestFit) {
        double ratio = double(frame.rect.width()) / frame.rect.height(),
               best = 0;
        for (int k = 0; k < pool.size(); ++k) {
          double fit = qMin(ratio / pool.at(k).ratio, pool.at(k).ratio / ratio);
          if (fit > best) {
            best = fit;
            pick = k;
          }
          if (best == 1)
            break;
        }
      }
      result.changes.append(PhotoSlot{i, j, pool.takeAt(pick).id});
    }
  }
  return result;
}
void applyFill(Book &book, const FillPlan &plan) {
  for (const auto &change : plan.changes) {
    auto &s = book.sheets[change.sheet];
    auto &f = s.frames[change.frame];
    require(editable(s, change.frame) &&
                book.assets.constFind(f.asset)->placeholder() &&
                book.assets.contains(change.asset),
            "The frame or photo changed. Try filling again.");
    replacePhoto(f, change.asset);
    protectFrameFaces(book, change.sheet, f);
  }
}
QList<int> placePhotos(Book &b, int index, int target, QPoint point,
                       QStringList keys) {
  auto &s = b.sheets[index];
  keys.removeDuplicates();
  require(!keys.isEmpty() && !s.locked, "Select photos and unlock this sheet.");
  for (const auto &id : std::as_const(keys))
    require(b.assets.contains(id) && !b.assets.constFind(id)->placeholder(),
            "Choose library photos.");
  QList<int> ids;
  if (target) {
    require(target > 0 && target <= s.frames.size() && editable(s, target - 1),
            "Unlock or unpin this photo first.");
    replacePhoto(s.frames[target - 1], keys.takeFirst());
    protectFrameFaces(b, index, s.frames[target - 1]);
    ids << target;
    auto fill = planFill(b, index, keys, false, false);
    applyFill(b, fill);
    for (const auto &c : fill.changes)
      ids << c.frame + 1;
    return ids;
  }
  require(keys.size() <= 36, "Drop up to 36 photos at once or use Auto fill.");
  int page = b.width, h = b.height;
  int x0 = point.x() >= page && b.span(index) > page ? page : 0;
  int cols = qCeil(std::sqrt(double(keys.size()))),
      rows = (keys.size() + cols - 1) / cols;
  int w = page * (keys.size() == 1 ? .55 : .85),
      height = h * (keys.size() == 1 ? .55 : .85);
  int left = qBound(x0, point.x() - w / 2, x0 + page - w),
      top = qBound(0, point.y() - height / 2, h - height);
  int z = 0;
  for (int k : s.stack(true))
    if (!s.layer(k).parent)
      s.layer(k).z = z++;
  for (int i = 0; i < keys.size(); ++i) {
    auto sz = b.assets.constFind(keys.at(i))->pixels;
    QSize cell(w / cols, height / rows);
    if (keys.size() > 1)
      cell *= .96;
    auto size = sz.scaled(cell, Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
    QRect rect(QPoint(), size);
    rect.moveCenter(
        keys.size() == 1
            ? point
            : QPoint(left + (2 * (i % cols) + 1) * w / (2 * cols),
                     top + (2 * (i / cols) + 1) * height / (2 * rows)));
    rect.moveLeft(qBound(x0, rect.left(), x0 + page - rect.width()));
    rect.moveTop(qBound(0, rect.top(), h - rect.height()));
    Frame f{keys.at(i), rect};
    f.layer.z = z++;
    protectFrameFaces(b, index, f);
    s.frames << f;
    ids << int(s.frames.size());
  }
  return ids;
}

static void exchangeContents(Frame &a, Frame &b) {
  std::swap(a.asset, b.asset);
  std::swap(a.caption, b.caption);
  std::swap(a.x, b.x);
  std::swap(a.y, b.y);
  std::swap(a.zoom, b.zoom);
  std::swap(a.tone, b.tone);
}

void swapFramePhotos(Spread &s, int first, int second) {
  require(first != second && first > 0 && second > 0 &&
              first <= s.frames.size() && second <= s.frames.size() &&
              editable(s, first - 1) && editable(s, second - 1),
          "Choose two visible, unlocked and unpinned photo frames.");
  auto &a = s.frames[first - 1], &b = s.frames[second - 1];
  exchangeContents(a, b);
}
static void importOriginal(Book &target, const Book &source,
                           const QString &key) {
  if (target.assets.contains(key))
    return;
  const auto &asset = source.assets.constFind(key).value();
  require((asset.linked() ? target.addLinked(asset.sourcePath)
                          : target.add(asset.name, asset.bytes)) == key,
          "Photo data does not match this album.");
  target.assets[key] = asset;
}

void swapAcross(Book &one, int first, int frame, Book &two, int second,
                int other) {
  auto eligible = [](const Book &book, int index, int id) {
    if (index < 0 || index >= book.sheets.size())
      return false;
    const auto &s = book.sheets.at(index);
    return id > 0 && id <= s.frames.size() && editable(s, id - 1);
  };
  require(eligible(one, first, frame) && eligible(two, second, other),
          "Choose visible, unlocked and unpinned frames.");
  if (&one == &two) {
    if (first == second)
      swapFramePhotos(one.sheets[first], frame, other);
    else
      exchangeContents(one.sheets[first].frames[frame - 1],
                       one.sheets[second].frames[other - 1]);
    return;
  }
  // Stage both imports so a failed decode or capacity check changes neither
  // tab.
  Book left = one, right = two;
  auto &a = left.sheets[first].frames[frame - 1],
       &b = right.sheets[second].frames[other - 1];
  importOriginal(left, two, b.asset);
  importOriginal(right, one, a.asset);
  exchangeContents(a, b);
  left.check();
  right.check();
  one = std::move(left);
  two = std::move(right);
}

bool canMoveSpread(const Book &b, int from, int to) {
  if (from == to || qMin(from, to) < 1 || qMax(from, to) >= b.sheets.size() - 1)
    return false;
  for (int i = qMin(from, to); i <= qMax(from, to); ++i)
    if (b.sheets.at(i).locked)
      return false;
  return true;
}
void moveSpread(Book &b, int from, int to) {
  require(canMoveSpread(b, from, to),
          "Covers and locked spreads stay in place.");
  b.sheets.move(from, to);
}
