#pragma once
#include "creative.h"
#include <QtWidgets>

// Mesh coordinates are local to one page (or one continuous spread).
class GridPreview final : public QLabel {
  struct Handle {
    int page;
    QPointF a, b;
    double position = .5;
    bool corner() const { return a == b; }
    bool vertical() const {
      return std::abs(b.y() - a.y()) > std::abs(b.x() - a.x());
    }
  };
  std::optional<Handle> active;
  QPointF start;
  Mesh original;
  QRectF pageBox(int page) const {
    auto size = pixmap().deviceIndependentSize();
    auto target =
        QRectF((width() - size.width()) / 2, (height() - size.height()) / 2,
               size.width(), size.height());
    auto r = areas.at(page);
    return {target.left() + r.x() * target.width() / sheet.width(),
            target.top() + r.y() * target.height() / sheet.height(),
            r.width() * target.width() / sheet.width(),
            r.height() * target.height() / sheet.height()};
  }
  QPointF point(const Handle &h) const {
    auto box = pageBox(h.page);
    auto p = h.a + (h.b - h.a) * h.position;
    return box.topLeft() + QPointF(p.x() * box.width(), p.y() * box.height());
  }
  QList<Handle> handles() const {
    QList<Handle> result;
    if (!enabled || pixmap().isNull())
      return result;
    for (int i = 0; i < mesh.size(); ++i) {
      int page = i < split ? 0 : 1;
      auto &cell = mesh.at(i);
      for (int j = 0; j < 4; ++j) {
        auto a = cell[j], b = cell[(j + 1) % 4];
        result << Handle{page, a, a};
        // Only draw a divider for the bottom and right edges of each cell.
        if ((j == 1 && (a.x() != 1 || b.x() != 1)) ||
            (j == 2 && (a.y() != 1 || b.y() != 1)))
          result << Handle{page, a, b};
      }
    }
    // A T-junction may sit at the midpoint of a horizontal divider.
    // Leave its corner accessible by shifting the grip along the line.
    for (auto &edge : result) {
      if (edge.corner())
        continue;
      for (double position : {.5, .28, .72}) {
        edge.position = position;
        auto c = point(edge);
        if (std::none_of(
                result.cbegin(), result.cend(), [&](const Handle &node) {
                  return node.corner() && QLineF(c, point(node)).length() < 16;
                }))
          break;
      }
    }
    return result;
  }
  std::optional<Handle> nearest(QPointF pos) const {
    double limit = 11;
    std::optional<Handle> closest;
    for (auto h : handles()) {
      double distance = QLineF(pos, point(h)).length();
      if (distance < limit) {
        closest = h;
        limit = distance;
      }
    }
    return closest;
  }

public:
  bool enabled = false;
  int split = 0;
  QSize sheet;
  QList<QRect> areas;
  Mesh mesh;
  QList<Mesh> history;
  std::function<bool()> redraw;
  GridPreview() {
    setMouseTracking(true);
    setObjectName("gridPreview");
    setAccessibleName("Live layout preview");
  }
  void paintEvent(QPaintEvent *e) override {
    QLabel::paintEvent(e);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (auto h : handles()) {
      auto c = point(h);
      p.setPen(QPen(Qt::white, 2));
      p.setBrush(QColor(h.corner() ? "#116551" : "#bd541b"));
      if (h.corner())
        p.drawEllipse(c, 4.7, 4.7);
      else {
        QSizeF size = h.vertical() ? QSizeF(9, 20) : QSizeF(20, 9);
        p.drawRoundedRect(
            QRectF(c - QPointF(size.width(), size.height()) / 2, size), 4, 4);
      }
    }
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    active = nearest(e->position());
    start = e->position();
    original = mesh;
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (!active) {
      auto h = nearest(e->position());
      setCursor(!h              ? Qt::ArrowCursor
                : h->corner()   ? Qt::SizeAllCursor
                : h->vertical() ? Qt::SizeHorCursor
                                : Qt::SizeVerCursor);
      return;
    }
    auto h = *active;
    auto box = pageBox(h.page);
    auto delta = e->position() - start;
    double dx = delta.x() / box.width(), dy = delta.y() / box.height();
    if (!h.corner()) {
      if (h.vertical())
        dy = 0;
      else
        dx = 0;
    }
    auto last = mesh;
    mesh = original;
    int first = h.page ? split : 0, end = h.page ? int(mesh.size()) : split;
    // Keep a T-junction on its horizontal seam. The orange grip moves
    // the whole seam, while its green node slides along it.
    if (h.corner()) {
      for (int k = first; k < end; ++k)
        for (int j : {0, 2}) {
          auto a = mesh[k][j], b = mesh[k][j + 1];
          if (a.y() == h.a.y() && b.y() == a.y() &&
              h.a.x() > qMin(a.x(), b.x()) && h.a.x() < qMax(a.x(), b.x()))
            dy = 0;
        }
    }
    // A row boundary can have different numbers of columns on either side.
    // Move the entire seam vertically to keep T-junctions connected.
    for (int k = first; k < end; ++k)
      for (auto &p : mesh[k]) {
        bool match = p == h.a || p == h.b;
        bool row = !h.corner() && !h.vertical() && h.a.y() == h.b.y() &&
                   p.y() == h.a.y();
        if (match || row)
          p = {qBound(0., p.x() + (match ? dx : 0.), 1.),
               qBound(0., p.y() + dy, 1.)};
      }
    if (!redraw()) {
      mesh = last;
      redraw();
      setCursor(Qt::ForbiddenCursor);
    } else
      setCursor(Qt::ClosedHandCursor);
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (!active || e->button() != Qt::LeftButton)
      return;
    if (original != mesh) {
      if (history.size() >= 50)
        history.removeFirst();
      history << original;
    }
    active.reset();
    unsetCursor();
    redraw();
  }
};
