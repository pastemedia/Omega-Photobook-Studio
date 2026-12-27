#include "album.h"
// Choose a row count by aspect ratio, then distribute the remainder
// over full rows. A mixed page reserves its upper band for a lead photo.
QList<QRect> pageGrid(int width, int height, int count, int style) {
  require(count >= 1 && count <= 12 && style >= 0 && style <= 3,
          "Choose 1–12 photos per page.");
  int gap = qMin(width, height) / 50;
  QRect a(gap * 2, gap * 2, width - gap * 4, height - gap * 4);
  QList<QRect> boxes;
  if (style == 3 && count >= 3) {
    int band = a.height() * (count <= 5 ? 46 : 33) / 100;
    boxes << QRect(a.x(), a.y(), a.width(), band);
    a.setTop(a.top() + band + gap);
    --count;
  }
  double target = style == 1 ? 1.6 : style == 2 ? .67 : 1.;
  double best = 1e9;
  int rows = 1;
  for (int n = 1; n <= count; n++) {
    double ratio = double(a.width()) * n * n / (count * a.height());
    double cost = qAbs(std::log(ratio / target)) + (count % n ? .15 : 0);
    if (cost < best) {
      best = cost;
      rows = n;
    }
  }
  for (int y = 0; y < rows; y++) {
    int cols = count / rows + (y < count % rows);
    for (int x = 0; x < cols; x++) {
      int l = (a.width() + gap) * x / cols, t = (a.height() + gap) * y / rows;
      QRect r(a.x() + l, a.y() + t,
              (a.width() + gap) * (x + 1) / cols - l - gap,
              (a.height() + gap) * (y + 1) / rows - t - gap);
      if (style == 1 && r.width() < r.height() * 1.45)
        r.adjust(0, (r.height() - int(r.width() / 1.45)) / 2, 0,
                 -(r.height() - int(r.width() / 1.45)) / 2);
      if (style == 2 && r.height() < r.width() * 1.35)
        r.adjust((r.width() - int(r.height() / 1.35)) / 2, 0,
                 -(r.width() - int(r.height() / 1.35)) / 2, 0);
      boxes << r;
    }
  }
  return boxes;
}

QList<int> Spread::stack(bool includeFolders) const {
  QList<int> keys;
  for (int i = 1; i <= frames.size(); i++)
    keys << i;
  keys << 0;
  for (int i = 1; i <= elements.size(); i++)
    keys << -i;
  keys.append(folders.keys());
  std::stable_sort(keys.begin(), keys.end(),
                   [&](int a, int b) { return layer(a).z < layer(b).z; });
  if (folders.empty())
    return keys;
  QMap<int, QList<int>> children;
  for (int k : keys)
    children[layer(k).parent] << k;
  QList<int> order;
  auto visit = [&](auto &&self, int parent) -> void {
    for (int k : std::as_const(children)[parent]) {
      if (k >= folderBase)
        self(self, k);
      if (k < folderBase || includeFolders)
        order << k;
    }
  };
  visit(visit, 0);
  return order;
}
QTransform rotation(QRect r, double angle) {
  QTransform t;
  auto c = QRectF(r).center();
  t.translate(c.x(), c.y());
  t.rotate(angle);
  t.translate(-c.x(), -c.y());
  return t;
}
// Shape in a fixed reference em to keep line breaks independent of device DPI.
bool drawType(QPainter *p, const Element &e, TextInteraction *editing) {
  auto &a = e.font;
  QFont f(a.family.isEmpty() ? (e.type == 0 ? "Georgia" : "Segoe UI")
                             : a.family);
  f.setPixelSize(128);
  f.setWeight(QFont::Weight(a.weight ? a.weight : (e.type == 0 ? 700 : 400)));
  f.setItalic(a.italic);
  f.setUnderline(a.underline);
  f.setLetterSpacing(QFont::AbsoluteSpacing, 128. * a.tracking / 1000);
  double k = e.points * 25400. / 72 / 128, w = e.rect.width() / k,
         h = e.rect.height() / k;
  QString str = e.text;
  str.replace('\n', QChar::LineSeparator);
  QTextLayout text(str, f);
  QTextOption option;
  option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
  option.setAlignment(QList<Qt::Alignment>{Qt::AlignLeft, Qt::AlignHCenter,
                                           Qt::AlignRight, Qt::AlignJustify}
                          .at(a.align));
  text.setTextOption(option);
  auto formats = e.runs;
  for (auto &run : formats) {
    double pt = run.format.fontPointSize();
    if (pt > 0) {
      run.format.clearProperty(QTextFormat::FontPointSize);
      run.format.setProperty(QTextFormat::FontPixelSize,
                             qMax(1, qRound(128 * pt / e.points)));
    }
  }
  text.setFormats(formats);
  text.beginLayout();
  double y = 0, total = 0;
  while (true) {
    auto l = text.createLine();
    if (!l.isValid())
      break;
    l.setLineWidth(w);
    l.setPosition({0, y});
    total = y + l.height();
    y += l.height() * a.leading / 100.;
    if (!editing && y > h + 256)
      break;
  }
  text.endLayout();
  QPointF origin(0, qMax(0., h - total) * a.vertical / 2);
  if (editing && editing->hit) {
    auto point = (*editing->hit - QPointF(e.rect.topLeft())) / k - origin;
    for (int i = 0; i < text.lineCount(); ++i) {
      auto line = text.lineAt(i);
      if (i + 1 == text.lineCount() || point.y() < text.lineAt(i + 1).y()) {
        editing->cursor = line.xToCursor(point.x());
        break;
      }
    }
  }
  if (p) {
    p->save();
    p->translate(e.rect.topLeft());
    p->scale(k, k);
    p->setPen(e.color);
    QList<QTextLayout::FormatRange> selection;
    if (editing && editing->anchor != editing->cursor) {
      QTextCharFormat highlight;
      highlight.setBackground(QColor("#17685b"));
      highlight.setForeground(Qt::white);
      selection.append({qMin(editing->anchor, editing->cursor),
                        qAbs(editing->anchor - editing->cursor), highlight});
    }
    text.draw(p, origin, selection);
    if (editing && selection.isEmpty()) {
      p->setPen(QColor("#14998b"));
      text.drawCursor(p, origin, editing->cursor,
                      qMax(1, qRound(1.6 / std::hypot(p->transform().m11(),
                                                      p->transform().m12()))));
    }
    p->restore();
  }
  return total <= h;
}

QRect folderBounds(const Spread &s, int folder) {
  QRectF box;
  for (int id : s.stack()) {
    if (!id || !s.ancestors(s.layer(id)).contains(folder))
      continue;
    auto r = s.bounds(id);
    box |= rotation(r, s.layer(id).angle).mapRect(QRectF(r));
  }
  return box.toAlignedRect();
}

// Apply a similarity transform once to each descendant, retaining editable
// frame crops, local orientation, rich text and the existing folder tree.
Spread transformFolder(const Spread &s, int folder, QRect target,
                       double degrees, QRect paper) {
  require(s.folders.contains(folder) && !s.fixed(folder),
          "Unlock this folder first.");
  auto src = folderBounds(s, folder);
  require(src.isValid() && target.isValid(), "Choose a folder with artwork.");
  double scale = double(target.width()) / src.width();
  require(qAbs(target.height() - src.height() * scale) <= 1.5,
          "Resize the folder proportionally.");
  QTransform t;
  auto center = QRectF(target).center(), pivot = QRectF(src).center();
  t.translate(center.x(), center.y());
  t.rotate(degrees);
  t.scale(scale, scale);
  t.translate(-pivot.x(), -pivot.y());
  Spread result = s;
  for (int id : s.stack()) {
    if (!s.ancestors(s.layer(id)).contains(folder))
      continue;
    require(id != 0, "Move the fixed template title out of the folder first.");
    require(!s.fixed(id), "Unlock or unpin all folder members first.");
    auto r = s.bounds(id);
    auto size = QSizeF(r.size()) * scale;
    QRectF moved(QPointF(), size);
    moved.moveCenter(t.map(QRectF(r).center()));
    QRect box = moved.toRect();
    require(box.isValid() && paper.contains(box),
            "Keep every frame on the spread.");
    result.layer(id).angle = std::remainder(s.layer(id).angle + degrees, 360.);
    if (id > 0)
      result.frames[id - 1].rect = box;
    else {
      auto &e = result.elements[-1 - id];
      e.rect = box;
      if (e.type < 3 || e.type == 7) {
        e.points = qRound(e.points * scale);
        require(e.points >= 1 && e.points <= 500,
                "Keep text and line sizes between 1 and 500 pt.");
        for (auto &run : e.runs)
          if (run.format.fontPointSize() > 0) {
            double pt = run.format.fontPointSize() * scale;
            require(pt >= 1 && pt <= 500,
                    "Keep inline sizes between 1 and 500 pt.");
            run.format.setFontPointSize(pt);
          }
      }
    }
  }
  return result;
}
