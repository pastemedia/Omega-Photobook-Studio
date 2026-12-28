#pragma once
#include "photo_detail.h"
#include "production.h"
#include "selection.h"
#include "tools_ui.h"
#include <QtWidgets>
class Canvas : public QWidget {
public:
  bool dark = false;
  bool softProof = false, gamutWarning = false;
  QString proofIcc;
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
  QImage cropImage;
  std::optional<Frame> cropDraft;
  std::optional<QPointF> cropDrag;
  std::function<void(bool)> cropMode;
  std::function<void(int)> cropLevel;
  std::function<void(int, Frame)> commitCrop;
  std::function<void(int)> swapClick;
  std::function<void(int, int)> swapPhotos;
  std::function<void(bool)> swapMode;
  bool swapping = false;
  int swapFrom = 0;
  QPointF swapPoint;
  void setSwap(bool enabled) {
    if (enabled && (cropDraft || typing))
      return;
    cancel();
    swapping = enabled;
    swapFrom = 0;
    if (swapMode)
      swapMode(enabled);
    if (enabled) {
      setFocus();
      setCursor(Qt::CrossCursor);
    } else
      unsetCursor();
    update();
  }
  bool canCrop(int id) const {
    return id > 0 && id <= page().frames.size() && !page().fixed(id) &&
           !page().hidden(page().layer(id)) &&
           !book->assets.constFind(page().frames[id - 1].asset)->placeholder();
  }
  void beginCrop(int id) {
    if (typing || cropDraft || !canCrop(id))
      return;
    setSwap(false);
    selectIds({id});
    cropDraft = page().frames[id - 1];
    cropImage =
        photoDetail(book->assets.constFind(cropDraft->asset).value(), 2560);
    if (cropMode)
      cropMode(true);
    if (cropLevel)
      cropLevel(qRound(cropDraft->zoom * 100));
    setFocus();
    setCursor(Qt::OpenHandCursor);
    update();
  }
  void finishCrop(bool save) {
    if (!cropDraft)
      return;
    Frame f = *cropDraft;
    int id = key();
    cropDraft.reset();
    cropImage = {};
    cropDrag.reset();
    if (cropMode)
      cropMode(false);
    unsetCursor();
    setFocus();
    const auto &old = page().frames.at(id - 1);
    if (save && commitCrop &&
        (f.x != old.x || f.y != old.y || f.zoom != old.zoom))
      commitCrop(id, f);
    update();
  }
  QPointF localPhoto(QPointF pt) const {
    const auto &f = *cropDraft;
    return rotation(f.rect, f.layer.angle, f.layer.shear)
               .inverted()
               .map(view.inverted().map(pt)) -
           f.rect.topLeft();
  }
  void adjustCrop(double zoom, QPointF anchor = {}, QPointF motion = {}) {
    if (!cropDraft)
      return;
    auto &f = *cropDraft;
    auto pixels = book->assets.constFind(f.asset)->pixels;
    double scale = qMax(double(f.rect.width()) / pixels.width(),
                        double(f.rect.height()) / pixels.height());
    zoom = qBound(1., zoom, 10.);
    // Preserve the image point under the cursor while magnifying.
    auto axis = [&](double p, double size, double frame, double cursor,
                    double delta) {
      double travel = size * zoom - frame;
      if (travel < 1e-6)
        return .5;
      double position = ((size * f.zoom - frame) * p + cursor) * zoom / f.zoom -
                        cursor - delta;
      return qBound(0., position / travel, 1.);
    };
    f.x = axis(f.x, pixels.width() * scale, f.rect.width(), anchor.x(),
               motion.x());
    f.y = axis(f.y, pixels.height() * scale, f.rect.height(), anchor.y(),
               motion.y());
    f.zoom = zoom;
    if (cropLevel)
      cropLevel(qRound(zoom * 100));
    update();
  }
  void centerZoom(double value) {
    if (cropDraft)
      adjustCrop(value, QPointF(cropDraft->rect.width() / 2.,
                                cropDraft->rect.height() / 2.));
  }
  void resetCrop() {
    if (!cropDraft)
      return;
    cropDraft->x = cropDraft->y = .5;
    centerZoom(1);
  }
  void wheelEvent(QWheelEvent *e) override {
    double amount = e->angleDelta().y();
    if (!amount)
      amount = e->pixelDelta().y();
    if (cropDraft) {
      auto pos = localPhoto(e->position());
      if (QRectF(QPointF(), cropDraft->rect.size()).contains(pos))
        adjustCrop(cropDraft->zoom * std::pow(1.12, amount / 120.), pos);
      else
        centerZoom(cropDraft->zoom * std::pow(1.12, amount / 120.));
      e->accept();
      return;
    }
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
    cropDrag.reset();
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
    if (cropDraft || typing || element < 0 || page().fixed(key()) ||
        page().hidden(page().layer(key())) ||
        page().elements[element].type >= 3)
      return;
    if (swapping)
      setSwap(false);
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
    setToolTip("Shift-click to toggle artwork. Drag blank space to select. Alt "
               "bypasses snapping. Ctrl-drag draws a guide.");
  }
  const Spread &page() const { return book->sheets.at(sheet); }
  bool smartGuides = true, objectSnap = true;
  int snapPixels = 6;
  SnapResult matches;
  QList<int> many, marqueeHits;
  bool marquee = false, extendMarquee = false;
  QRectF rubber;
  int background = 0;
  std::function<void(QList<int>)> selectionChanged;
  std::function<void(QList<int>, QPoint)> moveSelection;
  QList<int> ids() const {
    if (!many.empty())
      return many;
    int k = folder ? folder : key();
    return k ? QList<int>{k} : QList<int>{};
  }
  void selectIds(QList<int> items, bool notify = true) {
    select(items.size() == 1 ? items.first() : 0);
    if (items.size() > 1)
      many = items;
    if (notify && selectionChanged)
      selectionChanged(items);
  }
  QRectF selectionBox(const QList<int> &items) const {
    QRectF bounds;
    for (int id : items)
      if (id && !page().hidden(page().layer(id)))
        bounds |= visualBounds(page(), id);
    return bounds;
  }
  QPolygonF outline(int k) const {
    if (k >= Spread::folderBase)
      return QPolygonF(visualBounds(page(), k));
    auto &l = page().layer(k);
    auto r = page().bounds(k);
    return rotation(r, l.angle, l.shear)
        .map(k > 0 ? page().frames.at(k - 1).outline() : QPolygonF(QRectF(r)));
  }
  void toggleSelection(int under) {
    auto items = ids();
    if (!items.removeAll(under) &&
        !selectionLeaves(page(), items).contains(under))
      items << under;
    selectIds(items);
  }
  void updateMarquee(QPointF pos) {
    rubber = QRectF(start, pos).normalized();
    marqueeHits = extendMarquee ? ids() : QList<int>{};
    auto included = selectionLeaves(page(), marqueeHits);
    QPolygonF region(rubber);
    for (int k : page().stack()) {
      if (!k || page().fixed(k) || page().hidden(page().layer(k)) ||
          included.contains(k))
        continue;
      if (region.intersects(outline(k)))
        marqueeHits << k;
    }
    update();
  }
  void paintSelection(QPainter &p) const {
    p.save();
    p.setTransform(view);
    p.setClipRect(paper());
    if (marquee) {
      p.setBrush(QColor(15, 135, 105, 30));
      p.setPen(QPen(QColor("#14785f"), 0, Qt::DashLine));
      p.drawRect(rubber);
    }
    auto items = marquee ? marqueeHits : many;
    if (ghost.isValid() && !many.empty())
      p.translate(ghost.topLeft() - original.topLeft());
    p.setBrush(Qt::NoBrush);
    for (int id : items) {
      if (!id || page().hidden(page().layer(id)))
        continue;
      auto polygon = outline(id);
      p.setPen(QPen(Qt::white, 3 / view.m11()));
      p.drawPolygon(polygon);
      p.setPen(QPen(QColor("#107f68"), 1.5 / view.m11()));
      p.drawPolygon(polygon);
    }
    p.setPen(QPen(QColor("#12534a"), 1 / view.m11(), Qt::DashLine));
    if (items.size() > 1)
      p.drawRect(selectionBox(items));
    p.restore();
  }
  bool collective() const { return folder || !many.empty(); }
  bool editableSelection() const {
    if (many.empty())
      return folder && !page().fixed(folder);
    for (int k : many)
      if (!k || page().hidden(page().layer(k)))
        return false;
    for (int k : selectionLeaves(page(), many))
      if (!k || page().fixed(k))
        return false;
    return true;
  }
  std::function<void(QList<int>, QRect, double)> resizeSelection;
  int folder = 0;
  std::function<void(int, QRect, double)> moveGroup;
  QRect groupBox() const {
    if (!many.empty())
      return artworkBounds(page(), selectionLeaves(page(), many));
    if (!folder || !page().folders.contains(folder) ||
        page().hidden(page().layer(folder)))
      return {};
    return folderBounds(page(), folder);
  }
  int key() const { return element >= 0 ? -element - 1 : selected + 1; }
  void cancel() {
    swapFrom = 0;
    marquee = false;
    marqueeHits.clear();
    rubber = {};
    matches = {};
    background = 0;
    ghost = {};
    original = {};
    guide = handle = -1;
    drawing = false;
    line = {};
    update();
  }
  void select(int k) {
    many.clear();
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
    if (collective()) {
      auto box = groupBox();
      if (!box.isValid() || !editableSelection())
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
    p.fillRect(rect(), QColor(dark ? "#101922" : "#e4ebef"));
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
    p.fillRect(paper().translated(0, 4 / s),
               QColor(dark ? "#080f15" : "#c5cfd5"));
    QString feedback;
    bool invalid = false;
    if (cropDraft) {
      Book preview = *book;
      preview.sheets[sheet].frames[selected] = *cropDraft;
      preview.assets[cropDraft->asset].proxy = cropImage;
      preview.draw(p, sheet, true);
      p.resetTransform();
      QPainterPath shade;
      shade.addRect(rect());
      shade.addPolygon(view.map(outline(key())));
      p.fillPath(shade, QColor(9, 28, 26, 128));
      p.setTransform(rotation(cropDraft->rect, cropDraft->layer.angle,
                              cropDraft->layer.shear) *
                     view);
      auto r = QRectF(cropDraft->rect);
      p.setPen(QPen(Qt::white, 2 / s));
      auto edge = cropDraft->outline();
      p.drawPolygon(edge);
      QPainterPath clip;
      clip.addPolygon(edge);
      clip.closeSubpath();
      p.setClipPath(clip, Qt::IntersectClip);
      p.setPen(QPen(QColor(255, 255, 255, 160), 1 / s));
      for (int i : {1, 2}) {
        double x = r.x() + i * r.width() / 3, y = r.y() + i * r.height() / 3;
        p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
      }
      return;
    }
    auto drawSpread = [&](const Book &src) {
      if (!softProof || proofIcc.isEmpty()) {
        src.draw(p, sheet, true);
        return;
      }
      const double dpr = devicePixelRatioF();
      const QSize pxSize(qBound(1, qRound(w * s * dpr), 2800),
                         qBound(1, qRound(h * s * dpr), 2800));
      QImage buf(pxSize, QImage::Format_RGB32);
      if (buf.isNull()) {
        src.draw(p, sheet, true);
        return;
      }
      buf.fill(Qt::white);
      QPainter bp(&buf);
      bp.setRenderHint(QPainter::Antialiasing);
      bp.setRenderHint(QPainter::SmoothPixmapTransform);
      bp.scale(double(pxSize.width()) / w, double(pxSize.height()) / h);
      src.draw(bp, sheet, true);
      bp.end();
      QString desc;
      QImage proofed = softProofImage(buf, proofIcc, gamutWarning, &desc);
      p.drawImage(QRectF(0, 0, w, h), proofed);
    };
    if (typing) {
      Book preview = *book;
      preview.sheets[sheet].layer(key()).hidden = true;
      drawSpread(preview);
    } else if (ghost.isValid() &&
               ((!many.empty() && handle < 0) || (!folder && key()))) {
      Book preview = *book;
      auto &s = preview.sheets[sheet];
      if (!many.empty()) {
        s = translateSelection(page(), many,
                               ghost.topLeft() - original.topLeft(), paper());
      } else {
        if (key() > 0)
          s.frames[selected].rect = ghost;
        else
          s.elements[element].rect = ghost;
        s.layer(key()).angle = angle;
      }
      drawSpread(preview);
    } else if (collective() && ghost.isValid()) {
      try {
        Book preview = *book;
        preview.sheets[sheet] = transformArtwork(
            page(), selectionLeaves(page(), ids()), ghost, angle, paper());
        drawSpread(preview);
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
        drawSpread(*book);
      }
    } else
      drawSpread(*book);
    if (page().frames.empty() && page().elements.empty() &&
        page().title.isEmpty()) {
      p.save();
      p.resetTransform();
      auto bounds = view.mapRect(QRectF(0, 0, book->width, h));
      if (bounds.width() >= 160 && bounds.height() >= 140) {
        p.setClipRect(bounds);
        p.translate(bounds.center());
        p.setPen(QPen(QColor("#23775f"), 2, Qt::SolidLine, Qt::RoundCap,
                      Qt::RoundJoin));
        p.setBrush(QColor("#e5f3eb"));
        p.drawRoundedRect(QRectF(-23, -55, 46, 34), 5, 5);
        p.drawEllipse(QPointF(10, -45), 3., 3.);
        p.drawPolyline(
            QPolygonF{{-22, -28}, {-9, -41}, {4, -29}, {12, -35}, {22, -26}});
        QFont title = font();
        title.setBold(true);
        title.setPixelSize(16);
        p.setFont(title);
        p.setPen(QColor("#22493e"));
        p.drawText(QRectF(-150, -11, 300, 28), Qt::AlignCenter,
                   "Drop photos here");
        title.setBold(false);
        title.setPixelSize(12);
        p.setFont(title);
        p.setPen(QColor("#516b64"));
        p.drawText(
            QRectF(-bounds.width() / 2 + 12, 20, bounds.width() - 24, 48),
            Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
            book->assets.empty()
                ? "Import photos with Ctrl+I to get started"
                : "Select library photos to preview smart layouts");
      }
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
    if (marquee || (!many.empty() && (handle < 0 || !ghost.isValid())))
      paintSelection(p);
    p.resetTransform();
    p.fillRect(0, 0, width(), 20, QColor(dark ? "#253847" : "#f6f8f6"));
    p.fillRect(0, 0, 20, height(), QColor(dark ? "#253847" : "#f6f8f6"));
    p.setPen(QColor(dark ? "#afc6cb" : "#547167"));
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
    if (softProof && !proofIcc.isEmpty()) {
      QString tag = gamutWarning ? "CMYK Soft Proof • Gamut"
                                 : "CMYK Soft Proof";
      QFont bf = QWidget::font();
      bf.setBold(true);
      bf.setPointSize(9);
      p.setFont(bf);
      int tw = p.fontMetrics().horizontalAdvance(tag) + 18;
      QRect pill(width() - tw - 12, 26, tw, 22);
      p.setPen(Qt::NoPen);
      p.setBrush(gamutWarning ? QColor(145, 24, 128, 220)
                              : QColor(23, 40, 53, 215));
      p.drawRoundedRect(pill, 6, 6);
      p.setPen(gamutWarning ? QColor("#ffe3fb") : QColor("#86edd1"));
      p.drawText(pill, Qt::AlignCenter, tag);
    }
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
    if (swapping) {
      int target = hit(swapPoint, true);
      for (int i = 1; i <= page().frames.size(); ++i) {
        if (page().hidden(page().layer(i)))
          continue;
        QColor c = page().fixed(i) ? QColor("#b54941")
                   : i == swapFrom ? QColor("#ffaa44")
                                   : QColor("#068b71");
        p.setPen(QPen(c, i == target || i == swapFrom ? 3 : 1.5, Qt::DashLine));
        c.setAlpha(i == target ? 80 : 12);
        p.setBrush(c);
        p.drawPolygon(view.map(outline(i)));
      }
      if (swapFrom) {
        p.setOpacity(.85);
        auto photo =
            book->assets.constFind(page().frames.at(swapFrom - 1).asset)
                ->proxy.scaled(110, 85, Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
        p.drawImage(swapPoint + QPointF(12, 12), photo);
      }
      return;
    }
    if (hoverPhoto) {
      int id = hit(*hoverPhoto, true);
      bool locked = id && page().fixed(id);
      QColor color(locked ? "#a33f33" : "#08785c");
      p.setPen(QPen(color, 3));
      p.setBrush(QColor(63, 160, 130, 60));
      if (id)
        p.drawPolygon(view.map(outline(id)));
      else
        p.drawEllipse(*hoverPhoto, 15, 15);
      QRect badge((width() - 300) / 2, height() - 48, 300, 32);
      p.setBrush(color);
      p.drawRoundedRect(badge, 6, 6);
      p.setPen(Qt::white);
      p.setFont(QWidget::font());
      p.drawText(badge, Qt::AlignCenter,
                 locked ? "Locked or pinned"
                 : !id  ? "Add new frames here"
                 : book->assets.constFind(page().frames.at(id - 1).asset)
                         ->placeholder()
                     ? "Fill placeholder"
                     : "Replace photo");
      return;
    }
    if (smartGuides && !invalid)
      matches.paint(p, view);
    if (marquee || (!many.empty() && feedback.isEmpty())) {
      p.setFont(QWidget::font());
      p.setPen(Qt::white);
      p.setBrush(QColor("#15574a"));
      int badgeWidth = marquee ? 140 : 240;
      QRect badge((width() - badgeWidth) / 2, height() - 39, badgeWidth, 28);
      p.drawRoundedRect(badge, 6, 6);
      p.drawText(badge, Qt::AlignCenter,
                 QString(marquee ? "%1 selected"
                                 : "%1 selected   •   Ctrl+E properties")
                     .arg(marquee ? marqueeHits.size() : many.size()));
      if (marquee)
        return;
    }
    int k = folder ? folder : key();
    if (!many.empty() || (k && !page().hidden(page().layer(k)))) {
      auto bounds = collective() ? groupBox() : page().bounds(k);
      if (!bounds.isValid())
        return;
      auto pts = ghost.isValid()
                     ? grips(ghost, angle)
                     : grips(bounds, collective() ? 0 : page().layer(k).angle);
      QColor edge(invalid ? "#ac3c36" : "#14785f");
      p.setPen(QPen(edge, 1.5, collective() ? Qt::DashLine : Qt::SolidLine));
      p.setBrush(Qt::NoBrush);
      p.drawPolygon(QPolygonF{pts[0], pts[2], pts[4], pts[6]});
      if (collective() ? editableSelection() : !page().fixed(k)) {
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
        auto local = rotation(r, page().layer(k).angle, page().layer(k).shear)
                         .inverted()
                         .map(pos);
        if (QRectF(r).contains(local) &&
            (k < 0 || page().frames.at(k - 1).mask.isEmpty() ||
             page().frames.at(k - 1).outline().containsPoint(local,
                                                             Qt::OddEvenFill)))
          chosen = k;
      }
    return chosen;
  }
  void mousePressEvent(QMouseEvent *e) override {
    cancel();
    auto pt = e->position();
    if (cropDraft) {
      if (e->button() == Qt::LeftButton) {
        auto local = localPhoto(pt);
        if (QRectF(QPointF(), cropDraft->rect.size()).contains(local)) {
          cropDrag = local;
          setCursor(Qt::ClosedHandCursor);
        } else
          finishCrop(true);
      }
      return;
    }
    if (!typing && e->button() == Qt::LeftButton &&
        (swapping || (e->modifiers().testFlag(Qt::AltModifier) &&
                      e->modifiers().testFlag(Qt::ShiftModifier)))) {
      setSwap(true);
      swapPoint = pt;
      int id = hit(pt, true);
      if (id && !page().fixed(id))
        swapFrom = id;
      return;
    }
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
    int under = hit(pt);
    bool shift = e->modifiers().testFlag(Qt::ShiftModifier);
    handle = grip(pt);
    if (handle < 0 && shift && !e->modifiers().testFlag(Qt::ControlModifier) &&
        pt.x() >= 20 && pt.y() >= 20) {
      if (under && !page().fixed(under)) {
        toggleSelection(under);
      } else {
        marquee = extendMarquee = true;
        marqueeHits = ids();
        update();
      }
      return;
    }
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
    if (collective() && handle >= 0) {
      original = groupBox();
      initial = angle = 0;
      return;
    }
    if (handle < 0) {
      if (!many.empty() && selectionLeaves(page(), many).contains(under)) {
        for (int id : selectionLeaves(page(), many))
          if (!id || page().fixed(id) || page().hidden(page().layer(id)))
            return;
        original = selectionBox(many).toAlignedRect();
        initial = angle = 0;
        return;
      }
      if (folder && groupBox().contains(start.toPoint()) &&
          !e->modifiers().testFlag(Qt::AltModifier)) {
        initial = angle = 0;
        if (!page().fixed(folder))
          original = groupBox();
        return;
      }
      int k = under;
      if (e->modifiers().testFlag(Qt::AltModifier)) {
        int photo = hit(pt, true);
        if (photo)
          k = photo;
      }
      if (!k || page().fixed(k)) {
        marquee = true;
        background = k;
        update();
        return;
      }
      select(k);
      if (pick)
        pick(selected, false);
    }
    if (key() && !page().fixed(key())) {
      original = page().bounds(key());
      initial = angle = page().layer(key()).angle;
    }
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    if (cropDraft || swapping)
      return;
    if (typing) {
      auto c = input->textCursor();
      c.select(QTextCursor::WordUnderCursor);
      input->setTextCursor(c);
      selecting = false;
      return;
    }
    int id = hit(e->position());
    if (canCrop(id) && e->button() == Qt::LeftButton) {
      beginCrop(id);
      return;
    }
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
    if (cropDraft) {
      if (cropDrag && (e->buttons() & Qt::LeftButton)) {
        auto here = localPhoto(e->position());
        adjustCrop(cropDraft->zoom, {}, here - *cropDrag);
        cropDrag = here;
      }
      return;
    }
    if (swapping) {
      swapPoint = e->position();
      update();
      return;
    }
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
      setCursor(g == 8                               ? Qt::OpenHandCursor
                : collective() && (g == 1 || g == 5) ? Qt::SizeVerCursor
                : collective() && (g == 3 || g == 7) ? Qt::SizeHorCursor
                : collective() && (g == 0 || g == 4) ? Qt::SizeFDiagCursor
                : collective() && (g == 2 || g == 6) ? Qt::SizeBDiagCursor
                : g >= 0                             ? Qt::CrossCursor
                : nearLine(pos) >= 0                 ? Qt::SizeAllCursor
                                                     : Qt::ArrowCursor);
      return;
    }
    if (marquee) {
      if (QLineF(pos, start).length() * view.m11() >= 3)
        updateMarquee(pos);
      else {
        rubber = {};
        marqueeHits = extendMarquee ? ids() : QList<int>{};
        update();
      }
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
    matches = {};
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
    } else if (collective() && handle >= 0 && handle % 2 == 0 &&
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
      auto local = collective()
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
      if (!collective() && (e->modifiers() & Qt::ShiftModifier) &&
          handle % 2 == 0) {
        double height = r.width() * original.height() / original.width();
        if (handle == 0 || handle == 2)
          r.setTop(r.bottom() - height);
        else
          r.setBottom(r.top() + height);
      }
      if (!collective())
        r.moveCenter(rotation(original, initial, page().layer(key()).shear)
                         .map(r.center()));

      if ((collective() || (initial == 0 && page().layer(key()).shear == 0)) &&
          !(e->modifiers() & Qt::AltModifier) &&
          !(handle % 2 == 0 && !collective() &&
            (e->modifiers() & Qt::ShiftModifier)) &&
          (smartGuides || objectSnap)) {
        matches = smartSnap(*book, sheet, selectionLeaves(page(), ids()), r,
                            snapPixels / view.m11(), handle);
        if (objectSnap) {
          auto d = matches.offset();
          if (handle == 0 || handle >= 6)
            r.setLeft(r.left() + d.x());
          else
            r.setRight(r.right() + d.x());
          if (handle <= 2)
            r.setTop(r.top() + d.y());
          else
            r.setBottom(r.bottom() + d.y());
        }
      }
    } else {
      r.translate(pos - start);
      if (!(e->modifiers() & Qt::AltModifier)) {
        QRectF visual = selectionBox(ids()).translated(pos - start);
        QPointF change;
        if (smartGuides || objectSnap)
          matches = smartSnap(*book, sheet, selectionLeaves(page(), ids()),
                              visual, snapPixels / view.m11());
        if (book->snap) {
          auto a = r.topLeft();
          double unit = book->spacing;
          change = {qRound(a.x() / unit) * unit - a.x(),
                    qRound(a.y() / unit) * unit - a.y()};
        }
        if (objectSnap) {
          if (!matches.x.lines.empty())
            change.setX(matches.x.correction);
          if (!matches.y.lines.empty())
            change.setY(matches.y.correction);
        }
        if (book->snap && book->guides) {
          double nearest = 7 / view.m11();
          for (auto point :
               {visual.topLeft(), visual.center(), visual.bottomRight(),
                visual.bottomLeft(), visual.topRight()})
            for (auto l : page().lines) {
              auto v = project(point, l) - point;
              double distance = std::hypot(v.x(), v.y());
              if (distance < nearest) {
                nearest = distance;
                change = v;
                matches = {};
              }
            }
        }
        if (!objectSnap && book->snap)
          matches =
              smartSnap(*book, sheet, selectionLeaves(page(), ids()),
                        visual.translated(change), snapPixels / view.m11());
        r.translate(change);
      }
      if (!many.empty()) {
        auto delta = r.toRect().topLeft() - original.topLeft();
        QRect bounds;
        for (int id : selectionLeaves(page(), many))
          bounds |= page().bounds(id);
        QPoint limited(
            qBound(-bounds.x(), delta.x(), paper().right() - bounds.right()),
            qBound(-bounds.y(), delta.y(), paper().bottom() - bounds.bottom()));
        if (limited != delta)
          matches = {};
        ghost = original.translated(limited);
        update();
        return;
      }
    }
    ghost = r.toRect();
    if (collective() && (handle == 8 || ghost.width() > paper().width() ||
                         ghost.height() > paper().height())) {
      update();
      return;
    }
    auto requested = ghost;
    ghost.setSize(
        ghost.size().boundedTo(paper().size()).expandedTo(QSize(1, 1)));
    ghost.moveLeft(qBound(0, ghost.left(), paper().width() - ghost.width()));
    ghost.moveTop(qBound(0, ghost.top(), paper().height() - ghost.height()));
    if (ghost != requested)
      matches = {};
    update();
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (cropDraft) {
      cropDrag.reset();
      setCursor(Qt::OpenHandCursor);
      return;
    }
    if (swapping) {
      int from = swapFrom, to = hit(e->position(), true);
      if (from && from == to && swapClick) {
        swapFrom = 0;
        swapClick(to);
        update();
        return;
      }
      setSwap(false);
      if (from && to && to != from && !page().fixed(to) && swapPhotos)
        swapPhotos(from, to);
      return;
    }
    if (typing) {
      selecting = false;
      return;
    }
    if (panning) {
      panning = false;
      setCursor(hand ? Qt::OpenHandCursor : Qt::ArrowCursor);
      return;
    }

    if (marquee) {
      auto items = marqueeHits;
      if (rubber.isNull() && background)
        items = {background};
      selectIds(items);
      return;
    }
    bool transforming = handle >= 0;
    auto delta = ghost.topLeft() - original.topLeft();
    auto r = ghost;
    auto g = line;
    int idx = guide;
    bool was = drawing;
    cancel();
    if (was && idx == -4 && g.length() * view.m11() < 3) {
      int k = hit(view.map(start));
      if (k && !page().fixed(k))
        toggleSelection(k);
      return;
    }
    if (was && g.length() >= 1)
      guideChange(idx, g);
    else if (!many.empty() && r.isValid()) {
      if (transforming && resizeSelection)
        resizeSelection(many, r, angle);
      else if (!delta.isNull() && moveSelection)
        moveSelection(many, delta);
    } else if (folder && r.isValid())
      moveGroup(folder, r, angle);
    else if (r.isValid())
      moveItem(r, angle);
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (cropDraft) {
      auto k = e->key();
      if (k == Qt::Key_Escape)
        finishCrop(false);
      else if (k == Qt::Key_Return || k == Qt::Key_Enter)
        finishCrop(true);
      else if (k == Qt::Key_Plus || k == Qt::Key_Equal)
        centerZoom(cropDraft->zoom * 1.12);
      else if (k == Qt::Key_Minus)
        centerZoom(cropDraft->zoom / 1.12);
      else if (k == Qt::Key_0)
        resetCrop();
      return;
    }
    if (swapping && e->key() == Qt::Key_Escape) {
      setSwap(false);
      return;
    }
    if (e->key() == Qt::Key_Space) {
      hand = true;
      if (!panning)
        setCursor(Qt::OpenHandCursor);
      return;
    }
    if (e->key() >= Qt::Key_Left && e->key() <= Qt::Key_Down && moveSelection &&
        !ids().empty() && !drawing && !marquee && !original.isValid()) {
      int step = book->unit == 2 ? 254 : 100;
      if (e->modifiers() & Qt::ShiftModifier)
        step *= 10;
      int k = e->key();
      moveSelection(ids(), {k == Qt::Key_Left    ? -step
                            : k == Qt::Key_Right ? step
                                                 : 0,
                            k == Qt::Key_Up     ? -step
                            : k == Qt::Key_Down ? step
                                                : 0});
      return;
    }
    if (e->key() == Qt::Key_Escape) {
      if (!marquee && !drawing && !original.isValid())
        selectIds({});
      else
        cancel();
    } else
      QWidget::keyPressEvent(e);
  }
  QListWidget *library = nullptr;
  std::function<bool(int, QPoint, QStringList)> dropPhotos;
  std::optional<QPointF> hoverPhoto;
  bool acceptsPhotos(QDropEvent *e) const {
    if (typing || cropDraft || swapping || !dropPhotos || page().locked ||
        !(e->possibleActions() & Qt::CopyAction))
      return false;
    if (library && e->source() == library)
      return true;
    if (!e->mimeData()->hasUrls())
      return false;
    for (auto url : e->mimeData()->urls())
      if (!url.isLocalFile() ||
          !QStringList{"jpg", "jpeg", "png", "tif", "tiff"}.contains(
              QFileInfo(url.toLocalFile()).suffix(), Qt::CaseInsensitive))
        return false;
    return true;
  }
  void dragEnterEvent(QDragEnterEvent *e) override {
    if (acceptsPhotos(e)) {
      e->setDropAction(Qt::CopyAction);
      e->accept();
    }
  }
  void dragMoveEvent(QDragMoveEvent *e) override {
    hoverPhoto.reset();
    update();
    if (!acceptsPhotos(e) ||
        !paper().contains(view.inverted().map(e->position()).toPoint())) {
      e->ignore();
      return;
    }
    hoverPhoto = e->position();
    int id = hit(*hoverPhoto, true);
    if (id && page().fixed(id)) {
      e->ignore();
      return;
    }
    e->setDropAction(Qt::CopyAction);
    e->accept();
  }
  void dragLeaveEvent(QDragLeaveEvent *e) override {
    hoverPhoto.reset();
    update();
    e->accept();
  }
  void dropEvent(QDropEvent *e) override {
    hoverPhoto.reset();
    update();
    auto point = view.inverted().map(e->position()).toPoint();
    if (!acceptsPhotos(e) || !paper().contains(point))
      return;
    int id = hit(e->position(), true);
    if (id && page().fixed(id))
      return;
    QStringList paths;
    if (!library || e->source() != library)
      for (auto url : e->mimeData()->urls())
        paths << url.toLocalFile();
    if (dropPhotos(id, point, paths)) {
      e->setDropAction(Qt::CopyAction);
      e->accept();
    }
  }
};
