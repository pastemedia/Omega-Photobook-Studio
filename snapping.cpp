#include "snapping.h"
#include "tools_ui.h"

QSet<int> selectionLeaves(const Spread &s, const QList<int> &ids) {
  QSet<int> leaves(ids.begin(), ids.end());
  for (int id : ids)
    if (id >= Spread::folderBase) {
      leaves.remove(id);
      for (int k : s.stack())
        if (s.ancestors(s.layer(k)).contains(id))
          leaves.insert(k);
    }
  return leaves;
}
Spread translateSelection(const Spread &s, const QList<int> &ids, QPoint delta,
                          QRect paper) {
  Spread result = s;
  for (int k : selectionLeaves(s, ids)) {
    require(k && !s.fixed(k),
            "Unlock or unpin selected artwork and exclude fixed titles.");
    auto r = s.bounds(k).translated(delta);
    require(paper.contains(r), "Keep selected frames on the spread.");
    if (k < 0)
      result.elements[-k - 1].rect = r;
    else
      result.frames[k - 1].rect = r;
  }
  return result;
}

SnapResult smartSnap(const Book &book, int sheet, const QSet<int> &moving,
                     QRectF box, double tolerance, int handle) {
  const auto &s = book.sheets.at(sheet);
  QList<QRectF> targets;
  for (int k : s.stack())
    if (k && !moving.contains(k) && !s.hidden(s.layer(k)))
      targets << visualBounds(s, k);
  // Solve each axis independently. Transpose for the vertical pass.
  auto axis = [&](bool vertical) {
    SnapMatch best;
    double nearest = tolerance;
    auto transpose = [&](QRectF r) {
      return vertical ? QRectF(r.y(), r.x(), r.height(), r.width()) : r;
    };
    auto line = [&](double x, double y, double u, double v) {
      return vertical ? QLineF(y, x, v, u) : QLineF(x, y, u, v);
    };
    auto r = transpose(box);
    bool low =
        vertical ? handle <= 2 : handle == 0 || handle == 6 || handle == 7;
    bool high =
        vertical ? handle >= 4 && handle <= 6 : handle >= 2 && handle <= 4;
    if (handle >= 0 && !low && !high)
      return best;
    auto candidate = [&](double stop, QRectF reference, QString label) {
      for (double point : {r.left(), r.right(), r.center().x()}) {
        if (handle >= 0 && point != (low ? r.left() : r.right()))
          continue;
        double d = stop - point;
        if (qAbs(d) >= nearest)
          continue;
        nearest = qAbs(d);
        best = {d,
                {line(stop, qMin(reference.top(), r.top()), stop,
                      qMax(reference.bottom(), r.bottom()))},
                label};
      }
    };
    std::optional<double> left, right;
    for (auto target : targets) {
      auto t = transpose(target);
      candidate(t.center().x(), t, "Center");
      candidate(t.left(), t, "Edge");
      candidate(t.right(), t, "Edge");
      if (t.bottom() <= r.top() || t.top() >= r.bottom())
        continue;
      if (t.right() <= r.left() && (!left || t.right() > *left))
        left = t.right();
      if (t.left() >= r.right() && (!right || t.left() < *right))
        right = t.left();
    }
    if (handle < 0 && left && right) {
      double d = (*left + *right) / 2 - r.center().x(),
             gap = r.left() + d - *left;
      if (gap > 0 && qAbs(d) <= nearest) {
        nearest = qAbs(d);
        double mid = r.center().y();
        best = {d,
                {line(*left, mid, r.left() + d, mid),
                 line(r.right() + d, mid, *right, mid)},
                QString("%1 %2")
                    .arg(gap / factor(book.unit), 0, 'f', 2)
                    .arg(units[book.unit])};
      }
    }
    auto paper =
        transpose({0, 0, double(book.span(sheet)), double(book.height)});
    candidate(paper.center().x(), paper, "Spread center");
    double step = vertical ? book.height : book.width;
    for (double x = 0; x < paper.width(); x += step) {
      candidate(x, paper, "Trim");
      candidate(x + step, paper, "Trim");
      candidate(x + step / 2, paper, "Page center");
      if (book.guides) {
        candidate(x + book.margin, paper, "Margin");
        candidate(x + step - book.margin, paper, "Margin");
      }
    }
    return best;
  };
  return {axis(false), axis(true)};
}

void SnapResult::paint(QPainter &p, const QTransform &view) const {
  p.save();
  p.resetTransform();
  auto area = p.viewport().adjusted(22, 22, -3, -3);
  p.setClipRect(area);
  QColor plum("#a32277");
  QFont font = p.font();
  font.setPixelSize(11);
  font.setBold(true);
  p.setFont(font);
  QList<QRect> tags;
  for (auto match : {&x, &y}) {
    if (match->lines.empty())
      continue;
    for (auto segment : match->lines) {
      auto l = view.map(segment);
      p.setPen(QPen(QColor(255, 255, 255, 165), 3));
      p.drawLine(l);
      p.setPen(QPen(plum, 1.3));
      p.drawLine(l);
      auto tick = QLineF::fromPolar(4, l.angle() + 90).p2();
      for (auto pt : {l.p1(), l.p2()})
        p.drawLine(pt - tick, pt + tick);
    }
    int width = p.fontMetrics().horizontalAdvance(match->label) + 14;
    for (auto segment : match->lines) {
      auto l = view.map(segment);
      if (!area.intersects(QRectF(l.p1(), l.p2())
                               .normalized()
                               .adjusted(-2, -2, 2, 2)
                               .toAlignedRect()))
        continue;
      QPointF pos = l.p1() + QPointF(6, 6);
      if (match->lines.size() == 2)
        pos = l.center() +
              (match == &x ? QPointF(-width / 2., -26) : QPointF(7, -10));
      QRect tag(qBound(area.left(), int(pos.x()), area.right() - width),
                qBound(area.top(), int(pos.y()), area.bottom() - 20), width,
                20);
      for (const auto &prior : tags)
        if (prior.intersects(tag))
          tag.translate(0, tag.bottom() + 23 < area.bottom() ? 23 : -23);
      tags << tag;
      p.setPen(Qt::NoPen);
      p.setBrush(plum);
      p.drawRoundedRect(tag, 4, 4);
      p.setPen(Qt::white);
      p.drawText(tag, Qt::AlignCenter, match->label);
    }
  }
  p.restore();
}
