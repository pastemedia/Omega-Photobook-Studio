#pragma once
#include "album.h"
#include <QtWidgets>

class Flipbook : public QDialog {
public:
  Flipbook(QWidget *, const Book &, int);
  int index() const { return current; }
  void setPlaying(bool);
  bool isPlaying() const { return playing; }
  void go(int target, bool animate = true);

protected:
  void paintEvent(QPaintEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void wheelEvent(QWheelEvent *) override;

private:
  const Book &book;
  int current, from;
  QPixmap sheet, previous;
  QVariantAnimation turn;
  QTimer clock, inactivity;
  QWidget *header, *footer;
  void revealControls();
  QPushButton *play;
  QCheckBox *repeat;
  QComboBox *speed;
  bool playing = false;
  void schedule();
  QSlider *progress;
  QPushButton *back, *next;
  QLabel *counter;
  QCheckBox *animatePages;
  QPointF press;
  QElapsedTimer wheel;
  int last() const { return int(book.sheets.size()) - 1; }
  QPixmap renderSheet(int);
  void controls();
};
