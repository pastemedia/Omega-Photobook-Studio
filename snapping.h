#pragma once
#include "album.h"

struct SnapMatch {
  double correction = 0;
  QList<QLineF> lines;
  QString label;
};
struct SnapResult {
  SnapMatch x, y;
  QPointF offset() const { return {x.correction, y.correction}; }
  void paint(QPainter &, const QTransform &) const;
};
SnapResult smartSnap(const Book &, int sheet, const QSet<int> &moving,
                     QRectF box, double tolerance, int handle = -1);
QSet<int> selectionLeaves(const Spread &, const QList<int> &);
Spread translateSelection(const Spread &, const QList<int> &, QPoint, QRect);
