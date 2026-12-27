#include "flipbook.h"
#include "photo_detail.h"
#include <cmath>

Flipbook::Flipbook(QWidget *parent, const Book &album, int start)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), book(album),
      current(start), from(start) {
  setWindowTitle("Album preview");
  setStyleSheet("QDialog {background:#101c1c} QLabel,QCheckBox {color:#cee1dd} "
                "QPushButton "
                "{background:#294342;color:white;border-radius:6px;padding:9px "
                "15px} QPushButton:hover {background:#35645d} "
                "QPushButton:disabled {color:#71908a} "
                "QSlider::groove:horizontal{height:4px;background:#45615c} "
                "QSlider::sub-page:horizontal{background:#86cfb5} "
                "QSlider::handle:horizontal{width:12px;margin:-5px "
                "0;border-radius:6px;background:#e6fff4}");
  auto layout = new QVBoxLayout(this);
  layout->setContentsMargins(22, 12, 22, 14);
  header = new QWidget;
  footer = new QWidget;
  auto top = new QHBoxLayout(header);
  top->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(header);
  top->addWidget(new QLabel("<b>ALBUM PREVIEW</b>"));
  top->addStretch();
  play = new QPushButton;
  play->setAutoDefault(false);
  play->setMinimumWidth(108);
  play->setToolTip("Play or pause the slideshow (P)");
  play->setStyleSheet("QPushButton{background:#abe8cd;color:#123a32;font-"
                      "weight:bold} QPushButton:hover{background:#d2f9e6}");
  speed = new QComboBox;
  speed->setAccessibleName("Seconds per spread");
  speed->setStyleSheet("QComboBox{background:#294342;color:white;padding:6px "
                       "12px;border-radius:5px} "
                       "QAbstractItemView{background:#294342;color:white;"
                       "selection-background-color:#417568}");
  for (int seconds : {2, 3, 5, 8, 10, 15, 30})
    speed->addItem(QString("%1 sec").arg(seconds), seconds);
  speed->setCurrentIndex(2);
  repeat = new QCheckBox("Loop");
  top->addWidget(play);
  top->addWidget(speed);
  top->addWidget(repeat);
  clock.setSingleShot(true);
  connect(&clock, &QTimer::timeout, this, [this] {
    if (current == last()) {
      if (repeat->isChecked())
        go(0, false);
      else
        setPlaying(false);
    } else
      go(current + 1);
  });
  connect(play, &QPushButton::clicked, this, [this] { setPlaying(!playing); });
  connect(speed, &QComboBox::currentIndexChanged, this, [this] { schedule(); });
  connect(this, &QDialog::finished, this, [this] { setPlaying(false); });
  for (auto widget : findChildren<QWidget *>())
    widget->setMouseTracking(true);
  auto pause = new QShortcut(QKeySequence(Qt::Key_P), this);
  connect(pause, &QShortcut::activated, this, [this] { setPlaying(!playing); });
  setMouseTracking(true);
  inactivity.setSingleShot(true);
  connect(&inactivity, &QTimer::timeout, this, [this] {
    if (!playing)
      return;
    if (speed->view()->isVisible() || progress->isSliderDown()) {
      revealControls();
      return;
    }
    header->hide();
    footer->hide();
    setCursor(Qt::BlankCursor);
  });
  animatePages = new QCheckBox("Page flips");
  animatePages->setChecked(true);
  top->addWidget(animatePages);
  auto close = new QPushButton("Exit   Esc");
  top->addWidget(close);
  connect(close, &QPushButton::clicked, this, &QDialog::reject);
  layout->addStretch();
  auto bottom = new QHBoxLayout(footer);
  bottom->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(footer);
  back = new QPushButton("‹  Previous");
  next = new QPushButton("Next  ›");
  counter = new QLabel;
  counter->setMinimumWidth(170);
  counter->setAlignment(Qt::AlignCenter);
  progress = new QSlider(Qt::Horizontal);
  progress->setRange(0, last());
  progress->setToolTip("Jump to a cover or spread");
  bottom->addWidget(back);
  bottom->addWidget(progress, 1);
  bottom->addWidget(counter);
  bottom->addWidget(next);
  for (auto btn : {back, next, close})
    btn->setAutoDefault(false);
  connect(progress, &QSlider::valueChanged, this,
          [this](int i) { go(i, false); });
  connect(back, &QPushButton::clicked, this, [this] { go(current - 1); });
  connect(next, &QPushButton::clicked, this, [this] { go(current + 1); });
  turn.setDuration(430);
  turn.setStartValue(0.);
  turn.setEndValue(1.);
  turn.setEasingCurve(QEasingCurve::InOutCubic);
  connect(&turn, &QVariantAnimation::valueChanged, this, [this] { update(); });
  connect(&turn, &QVariantAnimation::finished, this, [this] {
    previous = {};
    schedule();
    update();
  });
  for (auto key : {Qt::Key_Left, Qt::Key_Right, Qt::Key_Home, Qt::Key_End,
                   Qt::Key_PageDown, Qt::Key_PageUp, Qt::Key_Space}) {
    auto shortcut = new QShortcut(QKeySequence(key), this);
    connect(shortcut, &QShortcut::activated, this, [this, key] {
      QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
      keyPressEvent(&event);
    });
  }
  controls();
  setPlaying(false);
}
void Flipbook::revealControls() {
  header->show();
  footer->show();
  unsetCursor();
  if (playing)
    inactivity.start(3000);
  else
    inactivity.stop();
}
void Flipbook::mouseMoveEvent(QMouseEvent *) { revealControls(); }
void Flipbook::schedule() {
  clock.stop();
  if (playing && turn.state() != QAbstractAnimation::Running)
    clock.start(1000 * speed->currentData().toInt());
}
void Flipbook::setPlaying(bool on) {
  playing = on;
  revealControls();
  if (on && current == last())
    go(0, false);
  play->setText(on ? "Ⅱ   Pause" : "▶   Play");
  schedule();
}
void Flipbook::controls() {
  QSignalBlocker block(progress);
  progress->setValue(current);
  back->setEnabled(current > 0);
  next->setEnabled(current < last());
  counter->setText(current == 0        ? "Front cover"
                   : current == last() ? "Back cover"
                                       : QString("Pages %1 – %2   /   %3")
                                             .arg(2 * current)
                                             .arg(2 * current + 1)
                                             .arg(book.pages()));
}
QPixmap Flipbook::renderSheet(int i) {
  auto size = QSize(book.width * 2, book.height)
                  .scaled(qMax(2, width() - 84), qMax(2, height() - 150),
                          Qt::KeepAspectRatio);
  int pw = qMax(1, size.width() / 2);
  QPixmap result(pw * 2, qMax(1, size.height()));
  result.fill(Qt::transparent);
  QPainter p(&result);
  if (i == 0)
    p.translate(pw, 0);
  p.scale(double(pw) / book.width, double(result.height()) / book.height);
  p.setClipRect(0, 0, book.span(i), book.height);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  Book display = book;
  // Only upgrade photos large enough to benefit on this spread.
  int remaining = 12000000;
  QMap<QString, int> sizes;
  for (const auto &f : book.sheets.at(i).frames) {
    if (book.sheets.at(i).hidden(f.layer))
      continue;
    const auto &a = book.assets.constFind(f.asset).value();
    double scale = qMax(double(f.rect.width()) / a.pixels.width(),
                        double(f.rect.height()) / a.pixels.height());
    int edge = qCeil(qMax(a.pixels.width(), a.pixels.height()) * scale *
                     f.zoom * pw / book.width);
    sizes[f.asset] = qMax(sizes.value(f.asset), edge);
  }
  for (auto it = sizes.cbegin(); it != sizes.cend() && remaining > 384 * 384;
       ++it) {
    auto &a = display.assets[it.key()];
    auto detail =
        photoDetail(a, qMin(it.value(), int(std::sqrt(double(remaining)))));
    if (detail.size() == a.proxy.size())
      continue;
    remaining -= detail.width() * detail.height();
    a.proxy = detail;
  }
  display.draw(p, i, true);
  return result;
}
void Flipbook::go(int target, bool animate) {
  target = qBound(0, target, last());
  if (target == current)
    return;
  turn.stop();
  previous = sheet;
  from = current;
  current = target;
  sheet = renderSheet(current);
  controls();
  if (animate && animatePages->isChecked() && qAbs(from - current) == 1 &&
      !previous.isNull())
    turn.start();
  else
    previous = {};
  schedule();
  update();
}
void Flipbook::resizeEvent(QResizeEvent *e) {
  QDialog::resizeEvent(e);
  turn.stop();
  previous = {};
  sheet = renderSheet(current);
  schedule();
}
void Flipbook::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), QColor("#101c1c"));
  if (sheet.isNull())
    sheet = renderSheet(current);
  const double w = sheet.width() / 2., h = sheet.height();
  double t = previous.isNull() ? 1. : turn.currentValue().toDouble();
  auto offset = [&](int i) {
    return i == 0 ? -w / 2 : i == last() ? w / 2 : 0.;
  };
  p.translate(width() / 2. + offset(from) * (1 - t) + offset(current) * t,
              (height() - h) / 2.);
  auto half = [&](const QPixmap &image, bool left) {
    p.drawPixmap(QRectF(left ? -w : 0, 0, w, h), image,
                 QRectF(left ? 0 : w, 0, w, h));
  };
  if (previous.isNull())
    p.drawPixmap(QPointF(-w, 0), sheet);
  else {
    bool forward = current > from;
    half(previous, forward);
    half(sheet, !forward);
    // The visible side changes at the spine. Lift the outer edge as the leaf
    // turns.
    double angle = t * std::acos(-1.);
    double extent = w * std::abs(std::cos(angle)),
           lift = .045 * h * std::sin(angle);
    bool left = forward == (t >= .5);
    if (extent > 1) {
      auto &face = t < .5 ? previous : sheet;
      p.save();
      double edge = left ? -extent : extent;
      QPolygonF quad{{0, 0}, {edge, -lift}, {edge, h + lift}, {0, h}};
      QTransform transform;
      if (QTransform::quadToQuad(QPolygonF{{0, 0}, {1, 0}, {1, 1}, {0, 1}},
                                 quad, transform)) {
        p.setTransform(transform, true);
        if (left) {
          p.translate(1, 0);
          p.scale(-1, 1);
        }
        p.drawPixmap(QRectF(0, 0, 1, 1), face, QRectF(left ? 0 : w, 0, w, h));
      }
      p.restore();
      QLinearGradient shade(0, 0, edge, 0);
      shade.setColorAt(0, QColor(0, 0, 0, 100 * std::sin(angle)));
      shade.setColorAt(.75, QColor(0, 0, 0, 0));
      shade.setColorAt(1, QColor(255, 255, 255, 48 * std::sin(angle)));
      p.setPen(Qt::NoPen);
      p.setBrush(shade);
      p.drawPolygon(quad);
    }
  }
  if (current > 0 && current < last() &&
      turn.state() == QAbstractAnimation::Stopped) {
    QLinearGradient fold(-12, 0, 12, 0);
    fold.setColorAt(0, Qt::transparent);
    fold.setColorAt(.5, QColor(0, 0, 0, 40));
    fold.setColorAt(1, Qt::transparent);
    p.fillRect(QRectF(-12, 0, 24, h), fold);
  }
}
void Flipbook::keyPressEvent(QKeyEvent *e) {
  switch (e->key()) {
  case Qt::Key_Home:
    go(0, false);
    break;
  case Qt::Key_End:
    go(last(), false);
    break;
  case Qt::Key_Left:
  case Qt::Key_PageUp:
    go(current - 1);
    break;
  case Qt::Key_Space:
  case Qt::Key_Right:
  case Qt::Key_PageDown:
    go(current + 1);
    break;
  case Qt::Key_F11:
  case Qt::Key_Escape:
    reject();
    break;
  default:
    QDialog::keyPressEvent(e);
  }
}
void Flipbook::mousePressEvent(QMouseEvent *e) { press = e->position(); }
void Flipbook::mouseReleaseEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton)
    return;
  auto dx = e->position().x() - press.x();
  go(current + ((qAbs(dx) > 40 ? dx < 0 : press.x() > width() / 2) ? 1 : -1));
}
void Flipbook::wheelEvent(QWheelEvent *e) {
  if (e->angleDelta().y() && (!wheel.isValid() || wheel.elapsed() > 300)) {
    wheel.start();
    go(current + (e->angleDelta().y() < 0 ? 1 : -1));
  }
}
