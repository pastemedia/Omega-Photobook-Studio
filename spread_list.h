#pragma once
#include <QtWidgets>

// Let the editor move the actual spread. Never let QListWidget move or delete
// rows on its own, since the editor rebuilds the thumbnails after each edit.
class SpreadList : public QListWidget {
  int source = -1, marker = -1;
  bool dragging = false;
  QPoint start, here;
  QTimer scroll;
  void clearDrag() {
    if (source < 0)
      return;
    dragging = false;
    source = marker = -1;
    scroll.stop();
    viewport()->unsetCursor();
    viewport()->update();
  }
  void updateMarker() {
    if (destination(source, here, &marker) < 0)
      marker = -1;
    viewport()->setCursor(marker < 0 ? Qt::ForbiddenCursor
                                     : Qt::ClosedHandCursor);
    viewport()->update();
  }

public:
  std::function<bool(int, int)> movable;
  std::function<void(int, int)> reorder;
  SpreadList() {
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(model(), &QAbstractItemModel::modelAboutToBeReset, this,
            [this] { clearDrag(); });
    connect(&scroll, &QTimer::timeout, this, [this] {
      int step = here.y() < 22                           ? -16
                 : here.y() >= viewport()->height() - 22 ? 16
                                                         : 0;
      if (!step || !viewport()->rect().contains(here))
        return;
      auto bar = verticalScrollBar();
      bar->setValue(bar->value() + step);
      updateMarker();
    });
    setToolTip("Drag a spread above or below another thumbnail. Covers and "
               "locked spreads stay fixed.");
  }
  int destination(int from, QPoint point, int *line = nullptr) const {
    if (!viewport()->rect().contains(point))
      return -1;
    auto target = itemAt(point);
    if (!target)
      return -1;
    auto box = visualItemRect(target);
    bool after = point.y() > box.center().y();
    int gap = row(target) + int(after);
    if (line)
      *line = after ? box.bottom() : box.top();
    int to = gap - (gap > from);
    return movable && movable(from, to) ? to : -1;
  }

protected:
  void mousePressEvent(QMouseEvent *e) override {
    clearDrag();
    QListWidget::mousePressEvent(e);
    auto item = itemAt(e->position().toPoint());
    if (e->button() == Qt::LeftButton && item &&
        (item->flags() & Qt::ItemIsDragEnabled)) {
      source = row(item);
      start = e->position().toPoint();
    }
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (source < 0 || !(e->buttons() & Qt::LeftButton)) {
      clearDrag();
      QListWidget::mouseMoveEvent(e);
      return;
    }
    here = e->position().toPoint();
    if (!dragging &&
        (here - start).manhattanLength() < QApplication::startDragDistance())
      return;
    dragging = true;
    updateMarker();
    if (!scroll.isActive())
      scroll.start(90);
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    int from = source;
    int to = dragging && e->button() == Qt::LeftButton
                 ? destination(from, e->position().toPoint())
                 : -1;
    clearDrag();
    QListWidget::mouseReleaseEvent(e);
    if (to >= 0 && reorder)
      reorder(from, to);
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Escape && source >= 0) {
      clearDrag();
      return;
    }
    QListWidget::keyPressEvent(e);
  }
  void focusOutEvent(QFocusEvent *e) override {
    clearDrag();
    QListWidget::focusOutEvent(e);
  }
  void paintEvent(QPaintEvent *e) override {
    QListWidget::paintEvent(e);
    if (marker < 0)
      return;
    QPainter p(viewport());
    p.setPen(QPen(QColor("#118169"), 3));
    p.drawLine(6, marker, viewport()->width() - 6, marker);
  }
};
