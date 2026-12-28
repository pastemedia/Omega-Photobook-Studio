#include "selection.h"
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
QTransform rotation(QRect r, double angle, double shear) {
  QTransform t;
  auto c = QRectF(r).center();
  t.translate(c.x(), c.y());
  t.rotate(angle);
  t.shear(shear, 0);
  t.translate(-c.x(), -c.y());
  return t;
}
// Shape in a fixed reference em to keep line breaks independent of device DPI.
bool drawType(QPainter *p, const Element &e, TextInteraction *editing) {
  auto &a = e.font;
  QFont f(a.family.isEmpty() ? (e.type == 0 ? "Georgia" : "Segoe UI")
                             : a.family);
  // Use a finer reference for mixed fractional runs. Bound the largest
  // glyph when a small base size is paired with large inline lettering.
  double largest = e.points;
  bool finer = false;
  for (auto &run : e.runs) {
    double pt = run.format.fontPointSize();
    largest = qMax(largest, pt);
    finer |=
        pt > 0 && (pt != std::floor(pt) || e.points != std::floor(e.points));
  }
  const int em = qBound(1, int(4096 * e.points / largest), finer ? 1024 : 128);
  f.setPixelSize(em);
  f.setWeight(QFont::Weight(a.weight ? a.weight : (e.type == 0 ? 700 : 400)));
  f.setItalic(a.italic);
  f.setUnderline(a.underline);
  f.setLetterSpacing(QFont::AbsoluteSpacing, double(em) * a.tracking / 1000);
  double k = e.points * 25400. / 72 / em, w = e.rect.width() / k,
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
                             qBound(1, qRound(em * pt / e.points), 4096));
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
    if (!editing && y > h + 2 * em)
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

static QList<VectorGlyphPath> extractLayoutOutlines(
    const QTextLayout &layout, const QPointF &origin, double scale,
    const QPointF &translate, const QRectF &clip, const QColor &defaultColor,
    bool defaultUnderline, const QList<QTextLayout::FormatRange> &formats) {
  QMap<QRgb, QPainterPath> grouped;
  QMap<QRgb, QColor> colors;
  auto addPath = [&](const QColor &c, const QPainterPath &gp) {
    if (gp.isEmpty() || !c.isValid() || c.alpha() == 0)
      return;
    QRgb key = c.rgba();
    grouped[key].addPath(gp);
    colors[key] = c;
  };
  auto runColorAt = [&](int idx) {
    for (const auto &r : formats)
      if (idx >= r.start && idx < r.start + r.length &&
          r.format.hasProperty(QTextFormat::ForegroundBrush))
        return r.format.foreground().color();
    return defaultColor;
  };
  auto runUnderlineAt = [&](int idx) {
    for (const auto &r : formats)
      if (idx >= r.start && idx < r.start + r.length &&
          r.format.hasProperty(QTextFormat::TextUnderlineStyle))
        return r.format.fontUnderline();
    return defaultUnderline;
  };
  for (int li = 0; li < layout.lineCount(); ++li) {
    const QTextLine line = layout.lineAt(li);
    int lineStart = line.textStart();
    int lineEnd = lineStart + line.textLength();
    QList<int> cuts{lineStart, lineEnd};
    for (const auto &r : formats) {
      int rs = qBound(lineStart, r.start, lineEnd);
      int re = qBound(lineStart, r.start + r.length, lineEnd);
      if (rs < re) {
        cuts << rs << re;
      }
    }
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
    for (int si = 0; si + 1 < cuts.size(); ++si) {
      int segStart = cuts[si];
      int segLen = cuts[si + 1] - segStart;
      if (segLen <= 0)
        continue;
      const QColor segColor = runColorAt(segStart);
      const bool segUnderline = runUnderlineAt(segStart);
      for (const QGlyphRun &gr : line.glyphRuns(segStart, segLen)) {
        const auto raw = gr.rawFont();
        const auto ids = gr.glyphIndexes();
        const auto pos = gr.positions();
        for (int i = 0; i < ids.size() && i < pos.size(); ++i) {
          QPainterPath gp = raw.pathForGlyph(ids[i]);
          gp.translate(pos[i] + origin);
          addPath(segColor, gp);
        }
        if (!ids.isEmpty() && !pos.isEmpty() &&
            (gr.underline() || segUnderline)) {
          double thickness = qMax(0.5, raw.lineThickness());
          double y = line.position().y() + line.ascent() +
                     raw.underlinePosition() + origin.y();
          QRectF br = gr.boundingRect();
          QPainterPath ul;
          ul.addRect(QRectF(br.left() + origin.x(), y, br.width(), thickness));
          addPath(segColor, ul);
        }
      }
    }
  }
  QTransform xf;
  xf.translate(translate.x(), translate.y());
  xf.scale(scale, scale);
  QList<VectorGlyphPath> out;
  for (auto it = grouped.cbegin(); it != grouped.cend(); ++it)
    out.append({it.value(), colors[it.key()], clip, xf});
  return out;
}

QList<VectorGlyphPath> vectorTextOutlines(const Element &e) {
  if (e.text.isEmpty() || !e.color.isValid())
    return {};
  auto &a = e.font;
  QFont f(a.family.isEmpty() ? (e.type == 0 ? "Georgia" : "Segoe UI")
                             : a.family);
  double largest = e.points;
  bool finer = false;
  for (auto &run : e.runs) {
    double pt = run.format.fontPointSize();
    largest = qMax(largest, pt);
    finer |=
        pt > 0 && (pt != std::floor(pt) || e.points != std::floor(e.points));
  }
  const int em = qBound(1, int(4096 * e.points / largest), finer ? 1024 : 128);
  f.setPixelSize(em);
  f.setWeight(QFont::Weight(a.weight ? a.weight : (e.type == 0 ? 700 : 400)));
  f.setItalic(a.italic);
  f.setUnderline(a.underline);
  f.setLetterSpacing(QFont::AbsoluteSpacing, double(em) * a.tracking / 1000);
  double k = e.points * 25400. / 72 / em, w = e.rect.width() / k,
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
                             qBound(1, qRound(em * pt / e.points), 4096));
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
    if (y > h + 2 * em)
      break;
  }
  text.endLayout();
  QPointF origin(0, qMax(0., h - total) * a.vertical / 2);
  return extractLayoutOutlines(text, origin, k, e.rect.topLeft(), QRectF(e.rect),
                               e.color, a.underline, formats);
}

QList<VectorGlyphPath> vectorSimpleTextOutlines(const QFont &font,
                                                const QRectF &rect,
                                                int flags,
                                                const QString &text,
                                                const QColor &color) {
  if (text.isEmpty() || !rect.isValid() || !color.isValid())
    return {};
  double px = font.pixelSize() > 0 ? font.pixelSize()
                                   : font.pointSizeF() * 96.0 / 72.0;
  if (px <= 0)
    return {};
  const double em = 128.0;
  double k = px / em;
  QFont f = font;
  f.setPixelSize(int(em));
  QString str = text;
  str.replace('\n', QChar::LineSeparator);
  QTextLayout layout(str, f);
  QTextOption option;
  option.setAlignment(Qt::Alignment(flags & Qt::AlignHorizontal_Mask));
  option.setWrapMode((flags & Qt::TextWordWrap) ? QTextOption::WordWrap
                                                : QTextOption::NoWrap);
  layout.setTextOption(option);
  double w = rect.width() / k, h = rect.height() / k;
  layout.beginLayout();
  double y = 0, total = 0;
  while (true) {
    auto line = layout.createLine();
    if (!line.isValid())
      break;
    line.setLineWidth(w);
    line.setPosition({0, y});
    total = y + line.height();
    y += line.height();
    if (flags & Qt::TextSingleLine)
      break;
  }
  layout.endLayout();
  double vAlign = 0;
  if (flags & Qt::AlignVCenter)
    vAlign = 0.5;
  else if (flags & Qt::AlignBottom)
    vAlign = 1.0;
  QPointF origin(0, qMax(0.0, h - total) * vAlign);
  return extractLayoutOutlines(layout, origin, k, rect.topLeft(), rect, color,
                               font.underline(), {});
}

QRect folderBounds(const Spread &s, int folder) {
  QRectF box;
  for (int id : s.stack()) {
    if (!id || !s.ancestors(s.layer(id)).contains(folder))
      continue;
    auto r = s.bounds(id);
    box |= rotation(r, s.layer(id).angle, s.layer(id).shear).mapRect(QRectF(r));
  }
  return box.toAlignedRect();
}

// Decompose the transformed local axes into rotation, shear and frame size.
// This keeps even tilted frames editable after a nonuniform resize.
Spread transformFolder(const Spread &s, int folder, QRect target,
                       double degrees, QRect paper) {
  require(s.folders.contains(folder) && !s.fixed(folder),
          "Unlock this folder first.");
  return transformArtwork(s, selectionLeaves(s, {folder}), target, degrees,
                          paper);
}

Spread transformArtwork(const Spread &s, const QSet<int> &leaves, QRect target,
                        double degrees, QRect paper) {
  auto src = artworkBounds(s, leaves);
  require(src.isValid() && target.isValid(), "Choose artwork to transform.");
  double sx = double(target.width()) / src.width(),
         sy = double(target.height()) / src.height();
  if (qAbs(target.height() - src.height() * sx) < 0.501)
    sy = sx;
  QTransform t;
  auto center = QRectF(target).center(), pivot = QRectF(src).center();
  t.translate(center.x(), center.y());
  t.rotate(degrees);
  t.scale(sx, sy);
  t.translate(-pivot.x(), -pivot.y());
  Spread result = s;
  for (int id : leaves) {
    require(id != 0, "Exclude the fixed template title first.");
    require(!s.fixed(id), "Unlock or unpin selected artwork first.");
    auto r = s.bounds(id);
    auto &layer = result.layer(id);
    double w = sx, h = sy;
    if (sx != sy) {
      auto rad = qDegreesToRadians(layer.angle);
      QPointF axis(sx * std::cos(rad), sy * std::sin(rad));
      QPointF normal =
          axis * layer.shear + QPointF(-sx * std::sin(rad), sy * std::cos(rad));
      w = std::hypot(axis.x(), axis.y());
      h = sx * sy / w;
      layer.shear = QPointF::dotProduct(axis, normal) / (w * h);
      require(qAbs(layer.shear) <= 100,
              "Reduce the difference between width and height.");
      layer.angle = qRadiansToDegrees(std::atan2(axis.y(), axis.x()));
    }
    QSizeF size(r.width() * w, r.height() * h);
    QRectF moved(QPointF(), size);
    moved.moveCenter(t.map(QRectF(r).center()));
    QRect box = moved.toRect();
    require(box.isValid() && paper.contains(box),
            "Keep every frame on the spread.");
    layer.angle = std::remainder(layer.angle + degrees, 360.);
    if (id > 0)
      result.frames[id - 1].rect = box;
    else {
      auto &e = result.elements[-1 - id];
      e.rect = box;
      if (e.type < 3 || e.type == 7) {
        e.points *= h;
        require(e.points >= .01 && e.points <= 500,
                "Keep text and line sizes between 0.01 and 500 pt.");
        for (auto &run : e.runs)
          if (run.format.fontPointSize() > 0) {
            double pt = run.format.fontPointSize() * h;
            require(pt >= .01 && pt <= 500,
                    "Keep inline sizes between 0.01 and 500 pt.");
            run.format.setFontPointSize(pt);
          }
      }
    }
  }
  return result;
}
