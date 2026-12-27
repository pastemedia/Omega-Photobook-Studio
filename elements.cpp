#include "album.h"
// Choose a row count by aspect ratio, then distribute the remainder
// over full rows. A mixed page reserves its upper band for a lead photo.
QList<QRect> pageGrid(int width, int height, int count, int style) {
  require(count >= 1 && count <= 12 && style >= 0 && style <= 3,
          "Choose 1–12 photos per page.");
  int gap = qMin(width, height) / 50;
  QRect a(gap * 2, gap * 2, width - gap * 4, height - gap * 4);
  QList<QRect> boxes;
  if (style == 3 && count >= 3) {
    int band = a.height() * (count <= 5 ? 46 : 33) / 100;
    boxes << QRect(a.x(), a.y(), a.width(), band);
    a.setTop(a.top() + band + gap);
    --count;
  }
  double target = style == 1 ? 1.6 : style == 2 ? .67 : 1.;
  double best = 1e9;
  int rows = 1;
  for (int n = 1; n <= count; n++) {
    double ratio = double(a.width()) * n * n / (count * a.height());
    double cost = qAbs(std::log(ratio / target)) + (count % n ? .15 : 0);
    if (cost < best) {
      best = cost;
      rows = n;
    }
  }
  for (int y = 0; y < rows; y++) {
    int cols = count / rows + (y < count % rows);
    for (int x = 0; x < cols; x++) {
      int l = (a.width() + gap) * x / cols, t = (a.height() + gap) * y / rows;
      QRect r(a.x() + l, a.y() + t,
              (a.width() + gap) * (x + 1) / cols - l - gap,
              (a.height() + gap) * (y + 1) / rows - t - gap);
      if (style == 1 && r.width() < r.height() * 1.45)
        r.adjust(0, (r.height() - int(r.width() / 1.45)) / 2, 0,
                 -(r.height() - int(r.width() / 1.45)) / 2);
      if (style == 2 && r.height() < r.width() * 1.35)
        r.adjust((r.width() - int(r.height() / 1.35)) / 2, 0,
                 -(r.width() - int(r.height() / 1.35)) / 2, 0);
      boxes << r;
    }
  }
  return boxes;
}
