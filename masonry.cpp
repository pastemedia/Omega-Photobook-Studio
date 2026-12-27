#include "masonry.h"
#include <cmath>

QList<QRect> masonryGrid(QRect page, const QList<QSize> &photos, int columns,
                         int margin, int gap) {
  int n = photos.size();
  require(n > 0 && n <= 12 && margin >= 0 && gap >= 0 && columns >= 0 &&
              columns <= 6,
          "Choose 1–12 photos and up to six columns per page.");
  auto area = page.adjusted(margin, margin, -margin, -margin);
  require(area.isValid(), "Reduce the margin.");
  // Fill the shortest column first. Cap extreme aspect ratios so panoramas
  // cannot reduce a neighbouring frame to a sliver.
  QList<double> ratios;
  double sum = 0;
  for (auto size : photos) {
    require(size.width() > 0 && size.height() > 0, "Missing photo dimensions.");
    double ratio = qBound(.28, double(size.height()) / size.width(), 3.5);
    ratios << ratio;
    sum += ratio;
  }
  if (!columns)
    columns = qBound(qMin(n, 2),
                     qRound(std::sqrt(sum * area.width() / area.height())),
                     qMin(n, 6));
  columns = qMin(columns, n);
  int usable = area.width() - gap * (columns - 1);
  require(usable >= columns * 1000, "Reduce the gap or column count.");
  QList<QList<int>> stacks(columns);
  QList<double> heights(columns, 0.);
  for (int i = 0; i < n; ++i) {
    int c = int(std::min_element(heights.cbegin(), heights.cend()) -
                heights.cbegin());
    stacks[c] << i;
    heights[c] += ratios[i] + double(gap) * columns / usable;
  }
  QList<QRect> result(n);
  for (int c = 0; c < columns; ++c) {
    const auto &stack = stacks.at(c);
    int left = area.x() + usable * c / columns + c * gap;
    int w = usable * (c + 1) / columns - usable * c / columns;
    int h = area.height() - gap * (stack.size() - 1);
    require(h >= 1000 * stack.size(),
            "Reduce the gap or increase the column count.");
    // Equal aspect ratios would otherwise collapse into a regular grid.
    bool equal = true;
    for (int id : stack)
      equal &= qAbs(ratios[id] - ratios[stack.first()]) < .05;
    if (equal && stack.size() > 1 && columns > 1) {
      ratios[stack.first()] *= c % 2 ? .78 : 1.22;
      ratios[stack.last()] *= c % 2 ? 1.22 : .78;
    }
    double total = 0, used = 0;
    for (int id : stack)
      total += ratios[id];
    int top = 0;
    for (int j = 0; j < stack.size(); ++j) {
      int id = stack[j];
      used += ratios[id];
      int bottom = qRound(h * used / total);
      require(bottom - top >= 1000, "Reduce the margin or gap.");
      result[id] = QRect(left, area.y() + top + j * gap, w, bottom - top);
      top = bottom;
    }
  }
  return result;
}

Spread photoLayout(const Book &book, int sheet, int side, QList<Frame> input,
                   bool full, int columns, int margin, int gap, GridStyle style,
                   int variant, const Mesh &mesh) {
  const auto &old = book.sheets.at(sheet);
  require(!old.locked, "Unlock this sheet first.");
  bool pair = book.span(sheet) > book.width;
  require(side >= 0 && side <= 3 && (pair || side == 0) &&
              (!full || (pair && side == 0)),
          "Full spread requires two interior pages.");
  int pages = pair && !side ? 2 : 1;
  int width = side == 3 ? book.span(sheet) : book.width;
  int start = side == 2 ? book.width : 0;
  Spread result = old;
  result.frames.clear();
  for (const auto &f : old.frames) {
    if (f.rect.right() < start || f.rect.left() >= start + pages * width) {
      result.frames << f;
      continue;
    }
    require(!f.pinned && !old.blocked(f.layer),
            "Unlock and unpin affected photos first.");
    require(f.rect.left() >= start && f.rect.right() < start + pages * width,
            "Choose both pages to replace a crossing photo.");
  }
  require(full ? input.size() == 1
               : input.size() >= pages && input.size() <= 12 * pages,
          full ? "Choose one photograph."
               : QString("Choose %1–%2 photos for this area.")
                     .arg(pages)
                     .arg(pages * 12));
  QList<Tile> tiles;
  if (full)
    tiles.append(Tile{{0, 0, book.span(sheet), book.height}, {}});
  else {
    int index = 0;
    for (int p = 0; p < pages; ++p) {
      int count = (input.size() + pages - 1 - p) / pages;
      QRect area(start + p * width, 0, width, book.height);
      if (style == GridStyle::Custom && !mesh.empty()) {
        require(mesh.size() == input.size(),
                "Reset grid to match the photo count.");
        tiles.append(customTiles(area, mesh.mid(tiles.size(), count), margin,
                                 gap, variant));
        continue;
      }
      if (style != GridStyle::Masonry) {
        tiles.append(creativeGrid(area, count, style, margin, gap, variant));
        continue;
      }
      QList<QSize> sizes;
      for (int j = 0; j < count; ++j) {
        auto it = book.assets.constFind(input.at(index++).asset);
        require(it != book.assets.cend(), "Missing photograph.");
        sizes << it->pixels;
      }
      for (auto box : masonryGrid(area, sizes, columns, margin, gap))
        tiles.append(Tile{box, {}});
    }
  }
  for (int i = 0; i < input.size(); ++i) {
    auto &f = input[i];
    require(book.assets.contains(f.asset) && !old.hidden(f.layer),
            "Show the chosen photo first.");
    f.rect = tiles.at(i).rect;
    f.mask = tiles.at(i).mask;
    f.cell = tiles.at(i).cell;
    if (f.cell)
      f.cell->across = side == 3;
    f.layer.angle = f.layer.shear = 0;
    result.frames << f;
  }
  result.reflow = false;
  result.layout =
      full ? "Full spread"
           : gridNames.at(int(style)) + QString(" · %1").arg(input.size());
  return result;
}
