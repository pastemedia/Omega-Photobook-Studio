#pragma once
#include "tools_ui.h"
#include <QtWidgets>
class Canvas : public QWidget {
public:
  Book *book = nullptr;
  int sheet = 1, selected = -1, element = -1;
  QRect ghost, original;
  std::function<void(int, bool)> pick;
  std::function<void()> inspect;
  std::function<void(QRect, double)> moveItem;
  std::function<void(int, QLineF)> guideChange;
  QTransform view;
  double zoom = 1;
  QPointF pan, lastPan;
  bool hand = false, panning = false;
  std::function<void(int)> zoomChanged;
  QPointF centerPoint() const { return {width() / 2. + 8, height() / 2. + 8}; }
  void zoomTo(double value, QPointF anchor) {
    cancel();
    double next = qBound(.25, value, 8.);
    auto offset = anchor - centerPoint();
    pan = offset - (offset - pan) * (next / zoom);
    zoom = next;
    if (typing)
      placeTextBar();
    if (zoomChanged)
      zoomChanged(qRound(100 * zoom));
    update();
  }
  void fit() {
    pan = {};
    zoomTo(1, centerPoint());
  }
  void resizeEvent(QResizeEvent *) override {
    if (typing)
      placeTextBar();
  }
  void wheelEvent(QWheelEvent *e) override {
    double amount = e->angleDelta().y();
    if (!amount)
      amount = e->pixelDelta().y();
    if (amount && !panning)
      zoomTo(zoom * std::pow(1.2, amount / 120.), e->position());
    e->accept();
  }
  void keyReleaseEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
      hand = false;
      if (!panning)
        unsetCursor();
    } else
      QWidget::keyReleaseEvent(e);
  }
  void focusOutEvent(QFocusEvent *e) override {
    hand = panning = false;
    unsetCursor();
    QWidget::focusOutEvent(e);
  }
  int handle = -1, guide = -1;
  bool drawing = false;
  QPointF start;
  double angle = 0, initial = 0;
  QLineF line;
  // Qt handles editing, selection, clipboard and undo. Paint its document
  // through the same layout as export, including rotation and tracking.
  QTextEdit *input = new QTextEdit(this);
  QFrame *textBar = new QFrame(this);
  QLabel *textStatus = new QLabel;
  bool typing = false, selecting = false;
  Element draft;
  std::function<void(bool)> textMode;
  std::function<void(int, const Element &)> saveText;
  void formatText(int key) {
    auto old = input->currentCharFormat();
    QTextCharFormat f;
    auto &a = draft.font;
    if (key == Qt::Key_B) {
      int weight = old.hasProperty(QTextFormat::FontWeight) ? old.fontWeight()
                   : a.weight                               ? a.weight
                   : draft.type == 0                        ? 700
                                                            : 400;
      f.setFontWeight(weight >= 600 ? 400 : 700);
    } else if (key == Qt::Key_I)
      f.setFontItalic(!(old.hasProperty(QTextFormat::FontItalic)
                            ? old.fontItalic()
                            : a.italic));
    else
      f.setFontUnderline(!(old.hasProperty(QTextFormat::TextUnderlineStyle)
                               ? old.fontUnderline()
                               : a.underline));
    input->mergeCurrentCharFormat(f);
    input->setFocus();
  }
  void finishText(bool apply) {
    if (!typing)
      return;
    if (apply && draft.text.trimmed().isEmpty()) {
      textStatus->setText("Enter text or cancel");
      input->setFocus();
      return;
    }
    typing = selecting = false;
    textBar->hide();
    input->hide();
    unsetCursor();
    setFocus();
    if (textMode)
      textMode(false);
    if (apply && input->document()->isModified() && saveText)
      saveText(key(), draft);
    update();
  }
  bool eventFilter(QObject *object, QEvent *event) override {
    if (typing && object == input) {
      if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
      }
      if (event->type() == QEvent::KeyPress) {
        auto e = static_cast<QKeyEvent *>(event);
        int k = e->key();
        bool ctrl = e->modifiers() & Qt::ControlModifier;
        if (k == Qt::Key_Escape ||
            (ctrl && (k == Qt::Key_Return || k == Qt::Key_Enter))) {
          finishText(k != Qt::Key_Escape);
          return true;
        }
        if (ctrl && (k == Qt::Key_B || k == Qt::Key_I || k == Qt::Key_U)) {
          formatText(k);
          return true;
        }
      }
    }
    return QWidget::eventFilter(object, event);
  }
  QPointF textPoint(QPointF pt) const {
    return rotation(draft.rect, draft.layer.angle, draft.layer.shear)
        .inverted()
        .map(view.inverted().map(pt));
  }
  void placeCaret(QPointF pt, bool extend) {
    TextInteraction state;
    state.hit = textPoint(pt);
    drawType(nullptr, draft, &state);
    auto c = input->textCursor();
    c.setPosition(state.cursor,
                  extend ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
    input->setTextCursor(c);
    input->setFocus();
    update();
  }
  void placeTextBar() {
    auto center = view.map(QRectF(draft.rect).center());
    auto size = textBar->sizeHint().boundedTo(QSize(width() - 8, 60));
    textBar->setGeometry(
        (width() - size.width()) / 2,
        center.y() < height() / 2 ? height() - size.height() - 8 : 26,
        size.width(), size.height());
  }
  void beginText(std::optional<QPointF> pt = {}) {
    if (typing || element < 0 || page().fixed(key()) ||
        page().hidden(page().layer(key())) ||
        page().elements[element].type >= 3)
      return;
    cancel();
    draft = page().elements[element];
    loadText(*input, draft);
    input->document()->setModified(false);
    typing = true;
    if (textMode)
      textMode(true);
    textStatus->setText(drawType(nullptr, draft) ? "Edit text" : "Overflow");
    placeTextBar();
    textBar->show();
    input->show();
    input->setFocus();
    setCursor(Qt::IBeamCursor);
    if (pt)
      placeCaret(*pt, false);
    else
      input->selectAll();
    update();
  }
  Canvas() {
    input->hide();
    input->setGeometry(-10, -10, 2, 2);
    input->setAcceptRichText(false);
    input->setTabChangesFocus(false);
    input->setLineWrapMode(QTextEdit::NoWrap);
    input->installEventFilter(this);
    connect(input, &QTextEdit::textChanged, this, [this] {
      if (!typing)
        return;
      draft.text = input->toPlainText();
      draft.runs = inlineFormats(*input);
      textStatus->setText(drawType(nullptr, draft) ? "Edit text" : "Overflow");
      placeTextBar();
      update();
    });
    connect(input, &QTextEdit::cursorPositionChanged, this,
            [this] { update(); });
    connect(input, &QTextEdit::selectionChanged, this, [this] { update(); });
    textBar->hide();
    textBar->setObjectName("inlineType");
    textBar->setStyleSheet(
        "QFrame#inlineType{background:#183f38;border-radius:7px;} "
        "QLabel{color:white;padding:3px;} "
        "QPushButton{background:#eff8f4;color:#173f36;padding:5px "
        "8px;border-radius:4px;} QPushButton:hover{background:#b9e9d7;}");
    auto row = new QHBoxLayout(textBar);
    row->setContentsMargins(7, 6, 7, 6);
    row->setSpacing(4);
    textStatus->setMinimumWidth(0);
    textStatus->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    row->addWidget(textStatus);
    for (QString name : {"B", "I", "U", "Cancel", "Done"}) {
      auto button = new QPushButton(name);
      button->setFocusPolicy(Qt::NoFocus);
      auto f = button->font();
      f.setBold(name == "B");
      f.setItalic(name == "I");
      f.setUnderline(name == "U");
      button->setFont(f);
      button->setToolTip(name == "Done"     ? "Apply • Ctrl+Enter"
                         : name == "Cancel" ? "Discard • Esc"
                                            : "Ctrl+" + name);
      connect(button, &QPushButton::clicked, this, [this, name] {
        if (name.size() == 1)
          formatText(name.at(0).unicode());
        else
          finishText(name == "Done");
      });
      row->addWidget(button);
    }
    setAcceptDrops(true);
    setMinimumSize(320, 240);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setToolTip("Drag from a ruler for a guide. Ctrl-drag across the page for "
               "any angle. Shift snaps rotation to 15°.");
  }
  const Spread &page() const { return book->sheets.at(sheet); }
  int folder = 0;
  std::function<void(int, QRect, double)> moveGroup;
  QRect groupBox() const {
    if (!folder || !page().folders.contains(folder) ||
        page().hidden(page().layer(folder)))
      return {};
    return folderBounds(page(), folder);
  }
  int key() const { return element >= 0 ? -element - 1 : selected + 1; }
  void cancel() {
    ghost = {};
    original = {};
    guide = handle = -1;
    drawing = false;
    line = {};
    update();
  }
  void select(int k) {
    cancel();
    folder = k >= Spread::folderBase ? k : 0;
    selected = !folder && k > 0 ? k - 1 : -1;
    element = k < 0 ? -k - 1 : -1;
  }
  QRect paper() const { return {0, 0, book->span(sheet), book->height}; }
  QPointF project(QPointF pt, QLineF l) const {
    auto d = l.p2() - l.p1();
    return l.p1() + d * (QPointF::dotProduct(pt - l.p1(), d) /
                         QPointF::dotProduct(d, d));
  }
  QList<QPointF> grips(QRect r, double a) const {
    QRectF b(r);
    auto c = b.center();
    QList<QPointF> pts = {b.topLeft(),
                          {c.x(), b.top()},
                          b.topRight(),
                          {b.right(), c.y()},
                          b.bottomRight(),
                          {c.x(), b.bottom()},
                          b.bottomLeft(),
                          {b.left(), c.y()},
                          {c.x(), b.top() - 23 / view.m11()}};
    auto t = rotation(r, a, key() ? page().layer(key()).shear : 0);
    for (auto &pt : pts)
      pt = view.map(t.map(pt));
    return pts;
  }
  int grip(QPointF pos) const {
    if (folder) {
      auto box = groupBox();
      if (!box.isValid() || page().fixed(folder))
        return -1;
      auto points = grips(box, 0);
      for (int i = 8; i >= 0; --i)
        if (QLineF(pos, points[i]).length() < 8)
          return i;
      return -1;
    }
    int k = key();
    if (!k || page().fixed(k) || page().hidden(page().layer(k)))
      return -1;
    auto pts = grips(page().bounds(k), page().layer(k).angle);
    for (int i = 8; i >= 0; i--)
      if (QLineF(pos, pts[i]).length() < 7)
        return i;
    return -1;
  }
  int nearLine(QPointF pos) const {
    if (!book->guides)
      return -1;
    for (int i = page().lines.size() - 1; i >= 0; i--)
      if (QLineF(pos, project(pos, page().lines[i])).length() * view.m11() < 5)
        return i;
    return -1;
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#dce3df"));
    p.setRenderHint(QPainter::Antialiasing);
    int w = paper().width(), h = paper().height();
    double s = zoom * qMin((width() - 88.) / w, (height() - 88.) / h);
    // Leave a reachable edge of the spread after dragging or resizing the
    // window.
    double mx = (width() + w * s) / 2 - 64, my = (height() + h * s) / 2 - 64;
    pan = {qBound(-mx, pan.x(), mx), qBound(-my, pan.y(), my)};
    p.translate(centerPoint() + pan - QPointF(w * s / 2, h * s / 2));
    p.scale(s, s);
    view = p.transform();
    p.fillRect(paper().translated(0, 4 / s), QColor("#c7d2cc"));
    QString feedback;
    bool invalid = false;
    if (typing) {
      Book preview = *book;
      preview.sheets[sheet].layer(key()).hidden = true;
      preview.draw(p, sheet, true);
    } else if (folder && ghost.isValid()) {
      try {
        Book preview = *book;
        preview.sheets[sheet] =
            transformFolder(page(), folder, ghost, angle, paper());
        preview.draw(p, sheet, true);
        feedback =
            handle == 8 ? QString::number(angle, 'f', 1) + "°"
            : handle >= 0
                ? QString("W %1%   ×   H %2%")
                      .arg(100. * ghost.width() / original.width(), 0, 'f', 1)
                      .arg(100. * ghost.height() / original.height(), 0, 'f', 1)
                : QString("Move group");
      } catch (const std::exception &ex) {
        invalid = true;
        feedback = QString::fromUtf8(ex.what());
        book->draw(p, sheet, true);
      }
    } else
      book->draw(p, sheet, true);
    if (page().frames.empty() && page().elements.empty() &&
        page().title.isEmpty()) {
      p.save();
      p.resetTransform();
      p.setPen(QColor("#28564b"));
      p.drawText(rect().translated(w > book->width ? -int(w * s * .25) : 0, 0),
                 Qt::AlignCenter,
                 book->assets.empty()
                     ? "Import photos to start your album"
                     : "Drag photos here or choose Page layouts");
      p.restore();
    }
    if (book->grid) {
      p.setPen(QPen(QColor(30, 106, 116, 85), 0));
      for (int x = book->spacing; x < w; x += book->spacing)
        p.drawLine(x, 0, x, h);
      for (int y = book->spacing; y < h; y += book->spacing)
        p.drawLine(0, y, w, y);
    }
    if (book->guides || drawing) {
      p.setPen(QPen(QColor("#199d9b"), 0, Qt::DashLine));
      if (w > book->width)
        p.drawLine(w / 2, 0, w / 2, h);
      int m = book->margin;
      for (int x = 0; x < w; x += book->width)
        p.drawRect(QRect(x + m, m, book->width - 2 * m, h - 2 * m));
      p.save();
      p.setClipRect(paper());
      auto draw = [&](QLineF g, QColor color) {
        if (g.length() < 1)
          return;
        auto d = g.unitVector().p2() - g.p1();
        auto c = project(QRectF(paper()).center(), g);
        p.setPen(QPen(color, 1.2 / s));
        p.drawLine(c - d * (w + h), c + d * (w + h));
      };
      for (int i = 0; i < page().lines.size(); i++)
        if (i != guide)
          draw(page().lines[i], QColor("#9461cd"));
      draw(line, QColor("#eb6632"));
      p.restore();
    }
    p.resetTransform();
    p.fillRect(0, 0, width(), 20, QColor("#f6f8f6"));
    p.fillRect(0, 0, 20, height(), QColor("#f6f8f6"));
    p.setPen(QColor("#547167"));
    QFont f = font();
    f.setPixelSize(10);
    p.setFont(f);
    double base = factor(book->unit);
    double step = base / 10;
    for (int power = 0; power < 6; ++power) {
      double unit = base * std::pow(10., power - 1);
      step = unit;
      if (step * s >= 42)
        break;
      step = unit * 2;
      if (step * s >= 42)
        break;
      step = unit * 5;
      if (step * s >= 42)
        break;
    }
    for (double x = 0; x <= w; x += step) {
      int a = view.map(QPointF(x, 0)).x();
      p.drawLine(a, 14, a, 20);
      p.drawText(a + 2, 12, QString::number(x / factor(book->unit)));
    }
    p.save();
    p.rotate(-90);
    for (double y = 0; y <= h; y += step) {
      int a = -view.map(QPointF(0, y)).y();
      p.drawLine(a, 14, a, 20);
      p.drawText(a + 1, 12, QString::number(y / factor(book->unit)));
    }
    p.restore();
    p.drawText(2, 13, units[book->unit]);
    if (typing) {
      placeTextBar();
      p.setTransform(
          rotation(draft.rect, draft.layer.angle, draft.layer.shear) * view);
      p.setPen(QPen(QColor("#14998b"), 0));
      p.setBrush(Qt::NoBrush);
      p.drawRect(draft.rect);
      auto c = input->textCursor();
      TextInteraction state{c.position(), c.anchor(), {}};
      drawType(&p, draft, &state);
      return;
    }
    int k = folder ? folder : key();
    if (k && !page().hidden(page().layer(k))) {
      auto bounds = folder ? groupBox() : page().bounds(k);
      if (!bounds.isValid())
        return;
      auto pts = ghost.isValid()
                     ? grips(ghost, angle)
                     : grips(bounds, folder ? 0 : page().layer(k).angle);
      QColor edge(invalid ? "#ac3c36" : "#14785f");
      p.setPen(QPen(edge, 1.5, folder ? Qt::DashLine : Qt::SolidLine));
      p.setBrush(Qt::NoBrush);
      p.drawPolygon(QPolygonF{pts[0], pts[2], pts[4], pts[6]});
      if (!page().fixed(k)) {
        p.setPen(QPen(edge, 1.5));
        p.setBrush(Qt::white);
        p.drawLine(pts[1], pts[8]);
        for (int i = 0; i < 8; ++i)
          p.drawRect(QRectF(pts[i] - QPointF(4, 4), QSizeF(8, 8)));
        p.setBrush(QColor("#f7b457"));
        p.drawEllipse(pts[8], 5, 5);
      }
      if (!feedback.isEmpty()) {
        p.setFont(QWidget::font());
        int w = qMin(width() - 44,
                     p.fontMetrics().horizontalAdvance(feedback) + 28);
        QRect badge((width() - w) / 2, height() - 42, w, 30);
        p.setPen(Qt::NoPen);
        p.setBrush(edge);
        p.drawRoundedRect(badge, 6, 6);
        p.setPen(Qt::white);
        p.drawText(
            badge, Qt::AlignCenter,
            p.fontMetrics().elidedText(feedback, Qt::ElideRight, w - 10));
      }
    }
  }
  int hit(QPointF pt, bool photosOnly = false) const {
    auto pos = view.inverted().map(pt);
    int chosen = 0;
    for (int k : page().stack())
      if (k && (!photosOnly || k > 0) && !page().hidden(page().layer(k))) {
        auto r = page().bounds(k);
        if (QRectF(r).contains(
                rotation(r, page().layer(k).angle, page().layer(k).shear)
                    .inverted()
                    .map(pos)))
          chosen = k;
      }
    return chosen;
  }
  void mousePressEvent(QMouseEvent *e) override {
    cancel();
    auto pt = e->position();
    if (typing) {
      if (!QRectF(draft.rect).contains(textPoint(pt)))
        finishText(true);
      else {
        selecting = true;
        placeCaret(pt, e->modifiers().testFlag(Qt::ShiftModifier));
      }
      return;
    }
    if (e->button() == Qt::MiddleButton ||
        (hand && e->button() == Qt::LeftButton)) {
      panning = true;
      lastPan = pt;
      setCursor(Qt::ClosedHandCursor);
      return;
    }
    start = view.inverted().map(pt);
    if (e->button() == Qt::RightButton) {
      int n = nearLine(start);
      if (n >= 0 && !page().locked) {
        QMenu menu;
        auto remove = menu.addAction("Delete guide");
        if (menu.exec(e->globalPosition().toPoint()) == remove)
          guideChange(n, {});
      }
      return;
    }
    if (e->button() != Qt::LeftButton)
      return;
    handle = grip(pt);
    if (handle < 0 && !page().locked) {
      if (pt.y() < 20 || pt.x() < 20 ||
          e->modifiers().testFlag(Qt::ControlModifier)) {
        drawing = true;
        guide = pt.y() < 20 ? -2 : pt.x() < 20 ? -3 : -4;
        return;
      }
      if (!(e->modifiers() & Qt::AltModifier) &&
          (guide = nearLine(start)) >= 0) {
        drawing = true;
        line = page().lines[guide];
        return;
      }
    }
    if (folder && handle >= 0) {
      original = groupBox();
      initial = angle = 0;
      return;
    }
    if (handle < 0) {
      if (folder && groupBox().contains(start.toPoint()) &&
          !e->modifiers().testFlag(Qt::AltModifier)) {
        initial = angle = 0;
        if (!page().fixed(folder))
          original = groupBox();
        return;
      }
      int k = hit(pt, e->modifiers().testFlag(Qt::AltModifier));
      select(k);
      pick(selected, false);
    }
    if (key() && !page().fixed(key())) {
      original = page().bounds(key());
      initial = angle = page().layer(key()).angle;
    }
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    if (typing) {
      auto c = input->textCursor();
      c.select(QTextCursor::WordUnderCursor);
      input->setTextCursor(c);
      selecting = false;
      return;
    }
    int id = hit(e->position());
    if (id < 0 && page().elements[-id - 1].type < 3 && !page().fixed(id)) {
      select(id);
      if (pick)
        pick(selected, false);
      beginText(e->position());
      return;
    }
    cancel();
    if (key())
      inspect();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (typing) {
      if (selecting)
        placeCaret(e->position(), true);
      return;
    }
    if (panning) {
      pan += e->position() - lastPan;
      lastPan = e->position();
      update();
      return;
    }
    if (hand && !e->buttons()) {
      setCursor(Qt::OpenHandCursor);
      return;
    }
    auto screen = e->position(), pos = view.inverted().map(screen);
    if (!(e->buttons() & Qt::LeftButton)) {
      int g = grip(screen);
      setCursor(g == 8                         ? Qt::OpenHandCursor
                : folder && (g == 1 || g == 5) ? Qt::SizeVerCursor
                : folder && (g == 3 || g == 7) ? Qt::SizeHorCursor
                : folder && (g == 0 || g == 4) ? Qt::SizeFDiagCursor
                : folder && (g == 2 || g == 6) ? Qt::SizeBDiagCursor
                : g >= 0                       ? Qt::CrossCursor
                : nearLine(pos) >= 0           ? Qt::SizeAllCursor
                                               : Qt::ArrowCursor);
      return;
    }
    if (drawing) {
      if (guide >= 0)
        line = page().lines[guide].translated(pos - start);
      else if (guide == -2)
        line = {0, pos.y(), double(paper().width()), pos.y()};
      else if (guide == -3)
        line = {pos.x(), 0, pos.x(), double(paper().height())};
      else {
        if (e->modifiers() & Qt::ShiftModifier) {
          if (qAbs(pos.x() - start.x()) > qAbs(pos.y() - start.y()))
            pos.setY(start.y());
          else
            pos.setX(start.x());
        }
        line = {start, pos};
      }
      update();
      return;
    }
    if (!original.isValid())
      return;
    if (QLineF(pos, start).length() * view.m11() < 2) {
      ghost = {};
      update();
      return;
    }
    auto c = QRectF(original).center();
    QRectF r = original;
    if (handle == 8) {
      angle = std::remainder(
          initial + QLineF(c, start).angle() - QLineF(c, pos).angle(), 360.);
      if (e->modifiers() & Qt::ShiftModifier)
        angle = 15 * qRound(angle / 15);
    } else if (folder && handle >= 0 && handle % 2 == 0 &&
               !e->modifiers().testFlag(Qt::ShiftModifier)) {
      // Project the pointer onto the diagonal from the stationary corner.
      auto points = grips(original, 0);
      auto anchor = view.inverted().map(points[(handle + 4) % 8]);
      auto diagonal = view.inverted().map(points[handle]) - anchor;
      double ratio = QPointF::dotProduct(pos - anchor, diagonal) /
                     QPointF::dotProduct(diagonal, diagonal);
      double limit = qMin(double(paper().width()) / r.width(),
                          double(paper().height()) / r.height());
      int w = qBound(1, qRound(r.width() * qBound(0., ratio, limit)),
                     paper().width());
      int h = qMax(1, qRound(r.height() * w / r.width()));
      ghost =
          QRect(anchor.toPoint() - QPoint(handle == 0 || handle == 6 ? w : 0,
                                          handle <= 2 ? h : 0),
                QSize(w, h));
      update();
      return;
    } else if (handle >= 0) {
      auto local = folder
                       ? pos
                       : rotation(original, initial, page().layer(key()).shear)
                             .inverted()
                             .map(pos);
      double min = 8 / view.m11();
      if (handle == 0 || handle >= 6)
        r.setLeft(qMin(local.x(), r.right() - min));
      if (handle >= 2 && handle <= 4)
        r.setRight(qMax(local.x(), r.left() + min));
      if (handle <= 2)
        r.setTop(qMin(local.y(), r.bottom() - min));
      if (handle >= 4 && handle <= 6)
        r.setBottom(qMax(local.y(), r.top() + min));
      if (!folder && (e->modifiers() & Qt::ShiftModifier) && handle % 2 == 0) {
        double height = r.width() * original.height() / original.width();
        if (handle == 0 || handle == 2)
          r.setTop(r.bottom() - height);
        else
          r.setBottom(r.top() + height);
      }
      if (!folder)
        r.moveCenter(rotation(original, initial, page().layer(key()).shear)
                         .map(r.center()));
    } else {
      r.translate(pos - start);
      if (book->snap && !(e->modifiers() & Qt::AltModifier)) {
        auto a = r.topLeft();
        double unit = book->spacing;
        QPointF change(qRound(a.x() / unit) * unit - a.x(),
                       qRound(a.y() / unit) * unit - a.y());
        if (book->guides) {
          double nearest = 7 / view.m11();
          for (auto point :
               {a, r.center(), r.bottomRight(), r.bottomLeft(), r.topRight()})
            for (auto l : page().lines) {
              auto v = project(point, l) - point;
              double length = std::hypot(v.x(), v.y());
              if (length < nearest) {
                nearest = length;
                change = v;
              }
            }
        }
        r.translate(change);
      }
    }
    ghost = r.toRect();
    if (folder && (handle == 8 || ghost.width() > paper().width() ||
                   ghost.height() > paper().height())) {
      update();
      return;
    }
    ghost.setSize(
        ghost.size().boundedTo(paper().size()).expandedTo(QSize(1, 1)));
    ghost.moveLeft(qBound(0, ghost.left(), paper().width() - ghost.width()));
    ghost.moveTop(qBound(0, ghost.top(), paper().height() - ghost.height()));
    update();
  }
  void mouseReleaseEvent(QMouseEvent *) override {
    if (typing) {
      selecting = false;
      return;
    }
    if (panning) {
      panning = false;
      setCursor(hand ? Qt::OpenHandCursor : Qt::ArrowCursor);
      return;
    }

    auto r = ghost;
    auto g = line;
    int idx = guide;
    bool was = drawing;
    cancel();
    if (was && g.length() >= 1)
      guideChange(idx, g);
    else if (folder && r.isValid())
      moveGroup(folder, r, angle);
    else if (r.isValid())
      moveItem(r, angle);
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Space) {
      hand = true;
      if (!panning)
        setCursor(Qt::OpenHandCursor);
      return;
    }
    if (e->key() == Qt::Key_Escape)
      cancel();
    else
      QWidget::keyPressEvent(e);
  }
  void dragEnterEvent(QDragEnterEvent *e) override {
    if (!typing && qobject_cast<QListWidget *>(e->source()))
      e->acceptProposedAction();
  }
  void dropEvent(QDropEvent *e) override {
    select(hit(e->position(), true));
    pick(selected, true);
    e->acceptProposedAction();
  }
};
