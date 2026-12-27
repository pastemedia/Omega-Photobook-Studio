#include "creative.h"
#include <cmath>
#include <numbers>

namespace {
// Intersect a convex cell with the half-plane facing the inward normal.
// Shifting shared boundaries by half the gutter keeps the gap uniform.
QPolygonF cut(const QPolygonF &poly, QPointF point, QPointF normal,
              double inset) {
  QPolygonF result;
  if (poly.empty())
    return result;
  auto distance = [&](QPointF v) {
    return QPointF::dotProduct(v - point, normal) -
           inset * std::hypot(normal.x(), normal.y());
  };
  auto last = poly.last();
  double a = distance(last);
  for (auto v : poly) {
    double b = distance(v);
    if ((a >= 0) != (b >= 0))
      result << last + (v - last) * (a / (a - b));
    if (b >= 0)
      result << v;
    last = v;
    a = b;
  }
  return result;
}
QPolygonF circle(QPointF center, double radius) {
  QPolygonF result;
  for (int i = 0; i < 360; ++i) {
    double t = i * std::numbers::pi / 180;
    result << center + QPointF(std::cos(t), std::sin(t)) * radius;
  }
  return result;
}
Tile tile(QPolygonF polygon) {
  // Avoid expanding a frame past trim for sub-micrometre roundoff.
  for (auto &p : polygon) {
    if (std::abs(p.x() - std::round(p.x())) < 1e-7)
      p.setX(std::round(p.x()));
    if (std::abs(p.y() - std::round(p.y())) < 1e-7)
      p.setY(std::round(p.y()));
  }
  auto box = polygon.boundingRect().toAlignedRect();
  require(polygon.size() >= 3 && box.width() >= 1000 && box.height() >= 1000,
          "Reduce the gap or margin to fit the frames.");
  for (auto &p : polygon)
    p = {qBound(0., (p.x() - box.x()) / box.width(), 1.),
         qBound(0., (p.y() - box.y()) / box.height(), 1.)};
  return {box, polygon};
}
void divide(QList<Tile> &out, QRect area, int n, int gap, int variant) {
  require(area.width() >= 1000 && area.height() >= 1000,
          "Reduce the gap or margin to fit the frames.");
  if (n == 1) {
    out.append(Tile{area, {}});
    return;
  }
  bool vertical = area.width() > area.height() ||
                  (area.width() == area.height() && !(variant & 1));
  int first = n == 2 ? 1 : qMax(1, n * 2 / 5);
  double ratio = n == 2 ? .62 : qBound(.29, double(first) / n + .08, .56);
  if (variant & 1)
    ratio += n == 2 ? .07 : -.05;
  if (variant & 2) {
    first = n - first;
    ratio = 1 - ratio;
  }
  int extent = vertical ? area.width() : area.height();
  int length = qRound((extent - gap) * ratio);
  QRect a = area, b = area;
  if (vertical) {
    a.setWidth(length);
    b.setLeft(a.right() + 1 + gap);
  } else {
    a.setHeight(length);
    b.setTop(a.bottom() + 1 + gap);
  }
  divide(out, a, first, gap, variant + 1);
  divide(out, b, n - first, gap, variant + 2);
}
// Pick a staggered lattice by fitting all candidate row counts to the page.
// Neighbouring centres are one pitch apart along a shared edge normal.
QList<Tile> lattice(QRectF area, int n, int gap, int variation, bool hex) {
  double root = std::sqrt(3.), dy = hex ? root / 2 : .5,
         height = hex ? 2 / root : 1.;
  double pitchGap = hex ? gap : gap * std::sqrt(2.);
  bool transpose = variation % 2;
  if (transpose)
    area = {area.y(), area.x(), area.height(), area.width()};
  QList<QPointF> best;
  double pitch = 0;
  for (int rows = 1; rows <= n; ++rows) {
    QList<QPointF> centers;
    int left = n;
    for (int y = 0; y < rows; ++y) {
      int count = left / (rows - y) + (left % (rows - y) > 0);
      // Prefer longer outer rows when alternating between two lengths.
      if (n % rows && rows > 2 && y % 2 && left % (rows - y))
        --count;
      left -= count;
      for (int x = 0; x < count; ++x)
        centers << QPointF(x + .5 * (y % 2) * (variation >= 2 ? -1 : 1),
                           y * dy);
    }
    QRectF box = QPolygonF(centers).boundingRect();
    double step =
        qMin((area.width() + pitchGap) / (box.width() + 1),
             (area.height() + height * pitchGap) / (box.height() + height));
    if (step > pitch) {
      pitch = step;
      best.clear();
      for (auto c : centers)
        best << area.center() + (c - box.center()) * pitch;
    }
  }
  require(pitch - pitchGap >= 1100, "Reduce the gap or margin.");
  QList<Tile> result;
  int sides = hex ? 6 : 4;
  for (auto c : best) {
    QPolygonF poly;
    for (int i = 0; i < sides; ++i) {
      double a = i * 2 * std::numbers::pi / sides;
      auto v = c + QPointF(std::sin(a), -std::cos(a)) *
                       ((pitch - pitchGap) * height / 2);
      poly << (transpose ? QPointF(v.y(), v.x()) : v);
    }
    result << tile(poly);
  }
  return result;
}
QPolygonF heart(QRectF area) {
  QPainterPath path(QPointF(.5, .19));
  path.cubicTo(.27, -.18, 0, .04, 0, .31);
  path.cubicTo(0, .58, .26, .76, .5, 1);
  path.cubicTo(.74, .76, 1, .58, 1, .31);
  path.cubicTo(1, .04, .73, -.18, .5, .19);
  QPolygonF outline;
  for (int i = 0; i < 256; ++i)
    outline << path.pointAtPercent(i / 256.);
  auto box = outline.boundingRect();
  for (auto &v : outline)
    v = area.topLeft() +
        QPointF(v.x() * area.width(),
                (v.y() - box.top()) * area.height() / box.height());
  return outline;
}
double crossProduct(QPointF u, QPointF v) {
  return u.x() * v.y() - u.y() * v.x();
}
bool separated(const QPolygonF &a, const QPolygonF &b) {
  for (int j = 0; j < 4; ++j) {
    auto v = a[(j + 1) % 4] - a[j];
    bool outside = true;
    for (auto p : b)
      if (crossProduct(v, p - a[j]) > 1e-9)
        outside = false;
    if (outside)
      return true;
  }
  return false;
}
} // namespace

Mesh gridMesh(QSize size, int n, int variant) {
  require(n >= 1 && n <= 12 && size.isValid() && !size.isEmpty(),
          "Choose 1–12 photos.");
  int rows =
      qBound(1, qRound(std::sqrt(double(n) * size.height() / size.width())), n);
  if (variant == 1)
    rows = qMax(1, rows - 1);
  if (variant == 2)
    rows = qMin(n, rows + 1);
  Mesh result;
  for (int y = 0; y < rows; ++y) {
    int count = n / rows + (y < n % rows);
    for (int x = 0; x < count; ++x) {
      auto at = [&](int i, int j) {
        double u = double(i) / count;
        if (variant == 3 && i && i < count)
          u += ((j % 2) ? .18 : -.18) / count;
        return QPointF(u, double(j) / rows);
      };
      result << QPolygonF{at(x, y), at(x + 1, y), at(x + 1, y + 1),
                          at(x, y + 1)};
    }
  }
  return result;
}
QList<Tile> customTiles(QRect page, const Mesh &mesh, int margin, int gap,
                        int variant) {
  auto area = page.adjusted(margin, margin, -margin, -margin);
  require(area.isValid() && margin >= 0 && gap >= 0,
          "Reduce the margin or gap.");
  QList<Tile> out;
  for (int i = 0; i < mesh.size(); ++i) {
    const auto &cell = mesh[i];
    require(cell.size() == 4, "Invalid grid cell.");
    QPolygonF corners;
    for (int j = 0; j < 4; ++j) {
      auto p = cell[j], v = cell[(j + 1) % 4] - p, w = cell[(j + 2) % 4] - p;
      require(QRectF(0, 0, 1, 1).contains(p) && crossProduct(v, w) > .001,
              "Keep corners inside the grid and avoid folded cells.");
      corners << QPointF(area.x() + p.x() * area.width(),
                         area.y() + p.y() * area.height());
    }
    for (int k = 0; k < i; ++k)
      require(separated(cell, mesh[k]) || separated(mesh[k], cell),
              "Keep cells apart.");
    auto poly = corners;
    for (int j = 0; j < 4; ++j) {
      auto a = corners[j], v = corners[(j + 1) % 4] - a;
      auto u = cell[j], t = cell[(j + 1) % 4];
      bool rim = (u.x() == t.x() && (u.x() == 0 || u.x() == 1)) ||
                 (u.y() == t.y() && (u.y() == 0 || u.y() == 1));
      if (!rim && gap)
        poly = cut(poly, a, {-v.y(), v.x()}, gap * .5);
    }
    auto frame = tile(poly);
    frame.cell = GridCell{cell, margin, gap, variant};
    out << frame;
  }
  return out;
}

QList<Tile> creativeGrid(QRect page, int n, GridStyle style, int margin,
                         int gap, int variation) {
  require(n >= 1 && n <= 12 && margin >= 0 && gap >= 0 && variation >= 0 &&
              variation < 4,
          "Choose 1–12 photos per area.");
  QRect area = page.adjusted(margin, margin, -margin, -margin);
  require(area.isValid(), "Reduce the margin.");
  QList<Tile> out;
  if (style == GridStyle::Asymmetric) {
    divide(out, area, n, gap, variation);
    return out;
  }
  QRectF r(area);
  double half = gap * .5;
  if (style == GridStyle::Custom)
    return customTiles(page, gridMesh(area.size(), n, variation), margin, gap,
                       variation);
  if (style == GridStyle::Honeycomb || style == GridStyle::Diamonds)
    return lattice(r, n, gap, variation, style == GridStyle::Honeycomb);
  if (style == GridStyle::Slices ||
      (style == GridStyle::Hearts && variation < 2)) {
    auto disk = circle(r.center(), qMin(r.width(), r.height()) / 2);
    if (style == GridStyle::Hearts)
      disk = heart(disk.boundingRect());
    auto radial = [&](int i) {
      double a = (i + variation * .25) * 2 * std::numbers::pi / n -
                 std::numbers::pi / 2;
      return QPointF(-std::sin(a), std::cos(a));
    };
    for (int i = 0; i < n; ++i) {
      auto wedge = disk;
      if (n > 1) {
        wedge = cut(wedge, r.center(), radial(i), half);
        wedge = cut(wedge, r.center(), -radial(i + 1), half);
      }
      out << tile(wedge);
    }
    return out;
  }
  if (style == GridStyle::Diagonal) {
    bool vertical = !(variation & 1);
    double span = vertical ? r.width() : r.height(),
           cross = vertical ? r.height() : r.width();
    double step = span / n,
           slope = (variation & 2 ? -1 : 1) * .75 * step / cross;
    QPointF normal = vertical ? QPointF(1, -slope) : QPointF(-slope, 1);
    auto at = [&](int i) {
      return vertical ? QPointF(r.left() + step * i, r.center().y())
                      : QPointF(r.center().x(), r.top() + step * i);
    };
    for (int i = 0; i < n; ++i) {
      QPolygonF panel(r);
      if (i)
        panel = cut(panel, at(i), normal, half);
      if (i + 1 < n)
        panel = cut(panel, at(i + 1), -normal, half);
      out << tile(panel);
    }
    return out;
  }
  int rows = qBound(1, qRound(std::sqrt(n * r.height() / r.width())), n);
  if (style == GridStyle::Circles || style == GridStyle::Hearts) {
    rows = qBound(1, rows + (variation == 1 ? 1 : variation == 2 ? -1 : 0), n);
    int cols = (n + rows - 1) / rows;
    bool stagger = variation == 3 && rows > 1;
    double span = cols + (stagger ? .5 : 0.);
    double size = qMin((r.width() - (span - 1) * gap) / span,
                       (r.height() - (rows - 1) * gap) / rows);
    require(size >= 1000, "Reduce the gap or margin.");
    for (int y = 0; y < rows; ++y) {
      int count = n / rows + ((variation == 3 ? rows - 1 - y : y) < n % rows);
      for (int x = 0; x < count; ++x) {
        double offset = stagger ? (y % 2 ? .25 : -.25) : 0.;
        auto c = r.center() +
                 QPointF(x - (count - 1) * .5 + offset, y - (rows - 1) * .5) *
                     (size + gap);
        out << tile(style == GridStyle::Hearts
                        ? heart(QRectF(c - QPointF(size / 2, size / 2),
                                       QSizeF(size, size)))
                        : circle(c, size * .5));
      }
    }
    return out;
  }
  require(style == GridStyle::Polygonal, "Unknown layout.");
  // Deterministic Voronoi seeds in staggered rows.
  QList<QPointF> seeds;
  for (int y = 0; y < rows; ++y) {
    int count = n / rows + (y < n % rows);
    for (int x = 0; x < count; ++x) {
      double k = seeds.size() + 1 + variation * 13;
      seeds << QPointF(
          r.x() + r.width() * (x + .5 + .23 * std::sin(k * 2.4)) / count,
          r.y() + r.height() * (y + .5 + .21 * std::cos(k * 4.1)) / rows);
    }
  }
  for (auto center : seeds) {
    QPolygonF cell(r);
    for (auto other : seeds)
      if (center != other)
        cell = cut(cell, (center + other) * .5, center - other, half);
    out << tile(cell);
  }
  return out;
}
