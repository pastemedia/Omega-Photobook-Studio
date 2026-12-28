#include "studio_icons.h"

QIcon commandIcon(const QString &name) {
  QPixmap icon(48, 48);
  icon.fill(Qt::transparent);
  QPainter p(&icon);
  p.scale(2., 2.);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(
      QPen(QColor("#d5eee4"), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  auto line = [&](int x, int y, int a, int b) { p.drawLine(x, y, a, b); };
  if (name == "New") {
    p.drawRoundedRect(5, 2, 14, 20, 2, 2);
    line(9, 12, 15, 12);
    line(12, 9, 12, 15);
  }
  if (name == "Open") {
    p.drawPolygon(
        QPolygon{{2, 5}, {9, 5}, {12, 8}, {21, 8}, {21, 19}, {2, 19}});
    line(3, 11, 21, 11);
  }
  if (name == "Save") {
    p.drawRoundedRect(3, 3, 18, 18, 2, 2);
    p.drawRect(7, 3, 9, 6);
    p.drawRect(7, 14, 10, 7);
  }
  if (name == "Import photos") {
    p.drawRoundedRect(2, 4, 20, 16, 2, 2);
    p.drawEllipse(6, 7, 3, 3);
    p.drawPolyline(QPolygon{{3, 18}, {9, 13}, {12, 16}, {17, 10}, {22, 15}});
  }
  if (name == "Undo") {
    line(3, 9, 8, 4);
    line(3, 9, 8, 14);
    line(3, 9, 15, 9);
    p.drawArc(9, 9, 12, 12, -90 * 16, 180 * 16);
  }
  if (name == "Wedding templates" || name == "Indian weddings") {
    p.drawRoundedRect(2, 5, 20, 14, 1, 1);
    line(12, 5, 12, 19);
    line(12, 12, 22, 12);
  }
  if (name == "Assets") {
    p.drawEllipse(QPoint(12, 12), 3, 3);
    for (int i = 0; i < 8; ++i) {
      p.translate(12, 12);
      p.rotate(45);
      p.translate(-12, -12);
      p.drawEllipse(QRectF(10, 2, 4, 7));
    }
  }
  if (name == "Auto design") {
    line(4, 20, 16, 8);
    line(10, 4, 10, 9);
    line(7, 6, 13, 6);
    line(18, 12, 18, 18);
    line(15, 15, 21, 15);
  }
  if (name == "Add spread") {
    p.drawRoundedRect(2, 5, 20, 14, 1, 1);
    line(12, 5, 12, 19);
    line(15, 12, 19, 12);
    line(17, 10, 17, 14);
  }
  if (name == "Title") {
    line(4, 5, 20, 5);
    line(12, 5, 12, 20);
    line(9, 20, 15, 20);
  }
  if (name == "Crop / caption") {
    line(6, 2, 6, 18);
    line(6, 18, 22, 18);
    line(2, 6, 18, 6);
    line(18, 6, 18, 22);
  }
  if (name == "Preflight") {
    p.drawEllipse(3, 3, 18, 18);
    line(7, 12, 10, 15);
    line(10, 15, 17, 9);
  }
  if (name == "Proof PDF") {
    line(12, 2, 12, 15);
    line(7, 10, 12, 15);
    line(12, 15, 17, 10);
    line(3, 15, 3, 21);
    line(3, 21, 21, 21);
    line(21, 21, 21, 15);
  }
  p.end();
  return QIcon(icon);
}

QIcon toolIcon(const QString &name) {
  QPixmap icon(48, 48);
  icon.fill(Qt::transparent);
  QPainter p(&icon);
  p.scale(2., 2.);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(
      QPen(QColor("#d5eee4"), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  auto line = [&](qreal x, qreal y, qreal a, qreal b) {
    p.drawLine(QPointF(x, y), QPointF(a, b));
  };
  if (name == "Page layouts") {
    p.drawRoundedRect(3, 3, 18, 18, 2, 2);
    line(12, 3, 12, 21);
    line(3, 12, 21, 12);
  } else if (name == "Align") {
    line(4, 3, 4, 21);
    p.drawRoundedRect(8, 6, 12, 4, 1, 1);
    p.drawRoundedRect(8, 14, 8, 4, 1, 1);
  } else if (name == "Text") {
    line(5, 5, 19, 5);
    line(12, 5, 12, 19);
    line(9, 19, 15, 19);
  } else if (name == "Shapes") {
    p.drawEllipse(QPointF(10, 10), 6, 6);
    p.drawRoundedRect(12, 12, 8, 8, 1.5, 1.5);
  } else if (name == "Properties / opacity") {
    p.drawEllipse(QPointF(12, 12), 8, 8);
    p.setBrush(QColor("#d5eee4"));
    p.drawChord(QRectF(4, 4, 16, 16), 90 * 16, 180 * 16);
  } else if (name == "Grid / units") {
    p.drawRoundedRect(3, 5, 18, 14, 1.5, 1.5);
    line(7, 5, 7, 10);
    line(12, 5, 12, 12);
    line(17, 5, 17, 10);
  } else if (name == "Grid on/off") {
    p.drawRect(4, 4, 16, 16);
    line(9.3, 4, 9.3, 20);
    line(14.6, 4, 14.6, 20);
    line(4, 9.3, 20, 9.3);
    line(4, 14.6, 20, 14.6);
  } else if (name == "Guides") {
    line(8, 3, 8, 21);
    line(16, 3, 16, 21);
    line(3, 8, 21, 8);
    line(3, 16, 21, 16);
  } else if (name == "Add guide") {
    line(4, 20, 20, 4);
    line(17, 13, 17, 21);
    line(13, 17, 21, 17);
  }
  p.end();
  return QIcon(icon);
}

ElidedLabel::ElidedLabel(const QString &text, QWidget *parent)
    : QLabel(parent), full(text) {
  setMinimumWidth(0);
  setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  setToolTip(full);
  updateElided();
}

void ElidedLabel::setText(const QString &text) {
  full = text;
  setToolTip(full);
  updateElided();
}

void ElidedLabel::resizeEvent(QResizeEvent *event) {
  QLabel::resizeEvent(event);
  updateElided();
}

void ElidedLabel::updateElided() {
  int avail = contentsRect().width();
  QLabel::setText(
      avail > 0 ? fontMetrics().elidedText(full, Qt::ElideRight, avail) : full);
}
