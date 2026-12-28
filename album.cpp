#include "album.h"
#include "decor.h"
#include "indian.h"
#include "omega/foundation/geometry.hpp"
#include "photo_detail.h"
QString digest(const QByteArray &data) {
  return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}
static QImage decode(QByteArray data, int bound, QSize *original = nullptr) {
  QBuffer buf(&data);
  buf.open(QIODevice::ReadOnly);
  QImageReader r(&buf);
  require(QList<QByteArray>{"jpeg", "png", "tiff"}.contains(r.format()),
          "Unsupported image");
  QSize s = r.size();
  require(s.width() > 0 && s.height() > 0 &&
              qint64(s.width()) * s.height() <= 62000000,
          "Invalid or oversized image");
  if (original) {
    *original = s;
    if (r.transformation().testFlag(QImageIOHandler::TransformationRotate90))
      original->transpose();
  }
  r.setAutoTransform(true);
  if (bound && qMax(s.width(), s.height()) > bound)
    r.setScaledSize(s.scaled(bound, bound, Qt::KeepAspectRatio));
  auto img = r.read();
  require(!img.isNull(), "Cannot decode image");
  if (img.colorSpace().isValid())
    img.convertToColorSpace(QColorSpace::SRgb);
  return img;
}
static QImage cachedDecode(const Asset &a, const QString &cacheKey, int bound) {
  static QMutex mutex;
  static QCache<QString, QImage> cache(131072); // 128 MiB in KiB
  QString fullKey = cacheKey + ":" + QString::number(bound);
  {
    QMutexLocker lock(&mutex);
    if (auto *hit = cache.object(fullKey))
      return *hit;
  }
  QImage decoded = decode(a.loadBytes(), bound);
  int cost = qMax(1, int(decoded.sizeInBytes() / 1024));
  if (cost <= cache.maxCost()) {
    QMutexLocker lock(&mutex);
    cache.insert(fullKey, new QImage(decoded), cost);
  }
  return decoded;
}
QByteArray Asset::loadBytes() const {
  if (!bytes.isEmpty() || sourcePath.isEmpty())
    return bytes;
  QFile f(sourcePath);
  require(f.open(QIODevice::ReadOnly) && f.size() <= 128 * 1024 * 1024,
          "Linked photo unavailable: " + name);
  return f.readAll();
}
QImage photoDetail(const Asset &a, int longEdge) {
  if (longEdge <= qMax(a.proxy.width(), a.proxy.height()) ||
      a.proxy.size() == a.pixels || a.placeholder())
    return a.proxy;
  try {
    QString key = a.linked() ? a.sourcePath : a.name + QString::number(a.storedSize());
    return cachedDecode(a, key, qBound(384, longEdge, 2560));
  } catch (const std::exception &) {
    return a.proxy;
  }
}
QString Book::add(QString name, QByteArray data) {
  require(data.size() <= 128 * 1024 * 1024, "Image exceeds 128 MiB");
  auto key = digest(data);
  if (assets.contains(key))
    return key;
  qint64 payload = data.size();
  for (const auto &a : std::as_const(assets))
    payload += a.storedSize();
  require(payload <= 1008LL * 1024 * 1024 && order.size() < 10000,
          "Portable album capacity exceeded");
  QSize original;
  auto proxy = decode(data, 384, &original);
  Asset asset{QFileInfo(name).fileName(), data, original, proxy};
  asset.byteSize = data.size();
  assets.insert(key, asset);
  order << key;
  return key;
}
QString Book::addLinked(QString path) {
  QFile f(path);
  require(f.open(QIODevice::ReadOnly) && f.size() <= 128 * 1024 * 1024,
          "Image inaccessible or exceeds 128 MiB");
  QByteArray data = f.readAll();
  auto key = digest(data);
  if (assets.contains(key))
    return key;
  qint64 payload = data.size();
  for (const auto &a : std::as_const(assets))
    payload += a.storedSize();
  require(payload <= 1008LL * 1024 * 1024 && order.size() < 10000,
          "Portable album capacity exceeded");
  QSize original;
  auto proxy = decode(data, 384, &original);
  Asset asset{QFileInfo(path).fileName(), {}, original, proxy};
  asset.sourcePath = QFileInfo(path).absoluteFilePath();
  asset.byteSize = data.size();
  assets.insert(key, asset);
  order << key;
  return key;
}
// Two single-image treatments, three diptychs, three triptychs and two grids.
QList<QRect> recipe(int w, int h, int n, int v) {
  require(n >= 1 && n <= 4, "Select one to four photos");
  int m = qMin(w, h) / 20, g = m / 2;
  QRect a(m, m, w - 2 * m, h - 2 * m);
  auto split = [&](QRect r, bool vertical, int k = 2) {
    QList<QRect> out;
    int length = (vertical ? r.width() : r.height()) + g;
    for (int i = 0; i < k; i++) {
      int start = i * length / k, size = (i + 1) * length / k - start - g;
      out << (vertical ? QRect(r.x() + start, r.y(), size, r.height())
                       : QRect(r.x(), r.y() + start, r.width(), size));
    }
    return out;
  };
  if (n == 1)
    return {v % 2 ? a : QRect(0, 0, w, h)};
  if (n == 2)
    return v % 3 == 2 ? split(a.adjusted(w / 10, 0, -w / 10, 0), true)
                      : split(a, v % 3 == 0);
  if (n == 3 && v % 3 == 2)
    return split(a, true, 3);
  if (n == 4 && v % 2)
    return split(a, true, 4);
  auto halves = split(a, true);
  if (n == 4)
    return split(halves[0], false) + split(halves[1], false);
  return QList<QRect>{halves[v % 2]} + split(halves[1 - v % 2], false);
}
void Book::draft(int seed) {
  require(seed >= 0 && !order.empty(), "Import photos first");
  QStringList remaining;
  for (const auto &key : order)
    if (!assets.constFind(key)->rejected() &&
        !assets.constFind(key)->placeholder())
      remaining << key;
  require(!remaining.empty(),
          "No eligible photographs. Review rejected photos first.");
  QList<int> free;
  for (int i = 0; i < sheets.size(); i++) {
    auto &s = sheets[i];
    bool keep = i == 0 || i == sheets.size() - 1 || s.locked;
    for (auto &f : s.frames)
      keep |= f.pinned || !f.caption.isEmpty() ||
              assets.constFind(f.asset)->rejected();
    if (keep) {
      for (auto &f : s.frames)
        remaining.removeAll(f.asset);
    } else
      free << i;
  }
  require(!free.empty() || remaining.empty(), "Add an unlocked spread first");
  int pos = 0;
  while (pos < remaining.size()) {
    int i;
    if (free.empty()) {
      i = sheets.size() - 1;
      sheets.insert(i, Spread{});
    } else
      i = free.takeFirst();
    auto &s = sheets[i];
    s.frames.clear();
    int n = qMin<qsizetype>(4, (remaining.size() - pos + free.size()) /
                                   (free.size() + 1));
    QList<QRect> best;
    double score = -1;
    for (int t = 0; t < 3; t++) {
      auto boxes = recipe(width * 2, height, n, (seed % 6 + i + t) % 6);
      double quality = 0;
      for (int j = 0; j < n; j++) {
        auto sz = assets.constFind(remaining[pos + j])->pixels;
        double ratio = double(sz.width()) * boxes[j].height() / sz.height() /
                       boxes[j].width();
        quality += qMin(ratio, 1 / ratio);
      }
      if (quality > score) {
        score = quality;
        best = boxes;
      }
    }
    for (auto box : best)
      s.frames.append(Frame{remaining[pos++], box});
  }
  for (int i : free)
    sheets[i].frames.clear();
}
static double scaleFor(const Frame &f, QSize size) {
  return f.zoom * qMax(double(f.rect.width()) / size.width(),
                       double(f.rect.height()) / size.height());
}
QStringList Book::check(int ppi) const {
  QStringList issues;
  for (int i = 0; i < sheets.size(); i++) {
    auto &s = sheets[i];
    auto valid = [](Decoration a, Art role) {
      require(a.style >= 0 && a.style <= designs(role).size() &&
                  a.ink.isValid() && a.opacity >= 0 && a.opacity <= 100,
              "Invalid design asset");
    };
    valid(s.paper, Art::Paper);
    valid(s.texture, Art::Texture);
    valid(s.border, Art::Border);
    for (const auto &f : s.frames)
      if (f.trim.style)
        valid(f.trim, Art::Trim);
    require(s.folders.size() <= 1024 && s.frames.size() < Spread::folderBase,
            "Too many layers");
    for (auto it = s.folders.cbegin(); it != s.folders.cend(); ++it)
      require(it.key() >= Spread::folderBase &&
                  s.ancestors(it.value()).size() < 16,
              "Invalid folder depth");
    s.ancestors(s.heading);
    for (auto &e : s.elements)
      s.ancestors(e.layer);
    for (auto &f : s.frames)
      s.ancestors(f.layer);
    bool visible =
        !s.hidden(s.heading) && (!s.title.isEmpty() || !s.subtitle.isEmpty());
    for (auto &e : s.elements)
      visible |= !s.hidden(e.layer);
    for (auto &f : s.frames)
      visible |= !s.hidden(f.layer);
    if (!visible)
      issues << QString("Sheet %1 is blank").arg(i + 1);
    for (auto &e : s.elements)
      require(e.type >= 0 &&
                  (e.type <= 7 || (e.type == 8 && e.motif > 0 &&
                                   e.motif <= designs(Art::Motif).size())) &&
                  e.points >= .01 && e.points <= 500 && e.color.isValid() &&
                  e.rect.isValid() &&
                  QRect(0, 0, span(i), height).contains(e.rect),
              "Invalid element");
    for (auto &e : s.elements)
      if (!s.hidden(e.layer) && e.type < 3 && !drawType(nullptr, e))
        issues << QString("Sheet %1: text overflows its box").arg(i + 1);
    for (int k : s.stack())
      if (k && !s.hidden(s.layer(k)) &&
          (s.layer(k).angle != 0 || s.layer(k).shear != 0)) {
        auto r = s.bounds(k);
        QRectF area(0, 0, span(i), height);
        if (!area.adjusted(-1, -1, 1, 1)
                 .contains(rotation(r, s.layer(k).angle, s.layer(k).shear)
                               .mapRect(QRectF(r))))
          issues << QString(
                        "Sheet %1: rotated artwork crosses the outside edge")
                        .arg(i + 1);
      }
    for (auto &f : s.frames) {
      require(assets.contains(f.asset) && f.rect.width() > 0 &&
                  f.rect.height() > 0 &&
                  QRect(0, 0, span(i), height).contains(f.rect) &&
                  f.zoom >= 1 && f.zoom <= 10 && f.x >= 0 && f.x <= 1 &&
                  f.y >= 0 && f.y <= 1,
              "Invalid frame or missing asset");
      if (s.hidden(f.layer))
        continue;
      if (assets.constFind(f.asset)->placeholder())
        issues << QString("Sheet %1: replace template photo").arg(i + 1);
      double effective = 25400 / scaleFor(f, assets.constFind(f.asset)->pixels);
      if (effective < ppi)
        issues << QString("Sheet %1: %2 ppi").arg(i + 1).arg(int(effective));
    }
  }
  return issues;
}
static QPainterPath mount(QString name, QRectF r) {
  QPainterPath path;
  if (name == "Garden arch") {
    double y = r.top() + r.height() * .42;
    path.moveTo(r.bottomLeft());
    path.lineTo(r.left(), y);
    path.cubicTo(r.left(), r.top() - r.height() * .14, r.right(),
                 r.top() - r.height() * .14, r.right(), y);
    path.lineTo(r.bottomRight());
    path.closeSubpath();
  } else if (name == "Cameo")
    path.addEllipse(r);
  else if (name == "Heirloom")
    path.addRect(r);
  return path;
}
static void sprig(QPainter &p, QPointF root, double length, QColor color) {
  p.save();
  p.translate(root);
  p.scale(length / 100, length / 100);
  p.setRenderHint(QPainter::Antialiasing);
  for (int sign : {-1, 1}) {
    p.save();
    p.scale(sign, 1);
    p.setPen(QPen(color, 1.1));
    p.setBrush(Qt::NoBrush);
    QPainterPath stem;
    stem.moveTo(0, 0);
    stem.quadTo(53, -3, 97, -55);
    p.drawPath(stem);
    for (int i = 1; i <= 6; i++) {
      double t = i / 7.;
      p.save();
      p.translate(106 * t - 9 * t * t, -6 * t - 49 * t * t);
      p.rotate((i % 2 ? 18 : -55) - t * 42);
      QPainterPath leaf;
      leaf.moveTo(0, 0);
      leaf.quadTo(8, -8, 20, -2);
      leaf.quadTo(9, 4, 0, 0);
      p.fillPath(leaf, color);
      p.restore();
    }
    p.restore();
  }
  p.restore();
}

static void composite(bool preview, QPainter &out, QRect rect, Fade fade,
                      const std::function<void(QPainter &)> &paint) {
  if (!fade.mode) {
    out.save();
    out.setOpacity(fade.start / 100.);
    paint(out);
    out.restore();
    return;
  }
  double density =
      qMin(300. / 25400, std::hypot(out.combinedTransform().m11(),
                                    out.combinedTransform().m12()));
  if (preview)
    density = qMin(density, 4096. / qMax(rect.width(), rect.height()));
  QSize size(qMax(1, qRound(rect.width() * density)),
             qMax(1, qRound(rect.height() * density)));
  require(qint64(size.width()) * size.height() <= 85000000,
          "Opacity layer is too large");
  QImage layer(size, QImage::Format_ARGB32_Premultiplied);
  require(!layer.isNull(), "Insufficient memory for fade");
  layer.fill(Qt::transparent);
  QPainter p(&layer);
  p.setRenderHints(out.renderHints());
  p.scale(double(size.width()) / rect.width(),
          double(size.height()) / rect.height());
  p.translate(-rect.topLeft());
  paint(p);
  p.resetTransform();
  p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
  QGradient mask = QLinearGradient(0, 0, fade.mode == 1 ? size.width() : 0,
                                   fade.mode == 2 ? size.height() : 0);
  if (fade.mode == 3) {
    mask = QRadialGradient(.5, .5, .5);
    mask.setCoordinateMode(QGradient::ObjectBoundingMode);
  }
  mask.setColorAt(0, QColor(0, 0, 0, qRound(fade.start * 2.55)));
  mask.setColorAt(1, QColor(0, 0, 0, qRound(fade.end * 2.55)));
  p.fillRect(layer.rect(), mask);
  p.end();
  out.drawImage(rect, layer);
}

static bool textOpaque(Fade f) { return !f.mode && f.start >= 100; }

static bool isOccluded(const Spread &s, int key, const QRectF &bounds) {
  auto order = s.stack();
  int idx = order.indexOf(key);
  if (idx < 0)
    return true;
  for (int j = idx + 1; j < order.size(); ++j) {
    int other = order[j];
    const auto &ol = s.layer(other);
    if (s.hidden(ol))
      continue;
    if (other == 0) {
      if (!s.title.isEmpty() || !s.subtitle.isEmpty())
        return true;
      continue;
    }
    auto ob = rotation(s.bounds(other), ol.angle, ol.shear)
                  .mapRect(QRectF(s.bounds(other)));
    if (ob.intersects(bounds))
      return true;
  }
  return false;
}

static bool textEligible(const Spread &s, int key, Fade fade,
                         const QRectF &bounds) {
  return !s.border.style && textOpaque(fade) && bounds.isValid() &&
         !isOccluded(s, key, bounds);
}

void Book::draw(QPainter &p, int i, bool preview, bool skipVectorText) const {
  p.save();
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  const auto &style = themes().at(sheets[i].theme);
  p.fillRect(QRect(0, 0, span(i), height), QColor(style.paper));
  auto &s = sheets[i];
  auto surface = [&](Art role, Decoration a) {
    if (a.style)
      for (int x = 0; x < span(i); x += width)
        drawDecor(p, QRectF(x, 0, width, height), role, a);
  };
  surface(Art::Paper, s.paper);
  surface(Art::Texture, s.texture);
  if (s.theme >= firstIndianTheme &&
      (!s.border.style || s.layout == "Keepsake"))
    weddingPaper(p, s.theme, width, height, span(i) > width,
                 s.layout == "Keepsake", !s.border.style);
  auto label = [&](QPainter &p, QRect r, QString str, int size, bool drawText) {
    if (str.isEmpty())
      return;
    p.save();
    QColor paper(style.paper);
    paper.setAlpha(235);
    p.fillRect(r, paper);
    if (drawText) {
      p.setPen(QColor(style.ink));
      QFont font(style.font);
      font.setPixelSize(size);
      p.setFont(font);
      p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap, str);
    }
    p.restore();
  };
  p.setClipRect(QRect(0, 0, span(i), height), Qt::IntersectClip);
  for (int key : s.stack()) {
    const Layer &layer = s.layer(key);
    if (s.hidden(layer))
      continue;
    p.save();
    if (key)
      p.setTransform(rotation(s.bounds(key), layer.angle, layer.shear), true);
    if (key > 0) {
      const auto &f = s.frames[key - 1];
      composite(preview, p, f.rect, f.fade, [&](QPainter &p) {
        auto &a = assets.constFind(f.asset).value();
        bool illustrated = s.theme >= firstIndianTheme && a.placeholder();
        auto im = preview || illustrated ? a.proxy : cachedDecode(a, f.asset, 0);
        double scale = scaleFor(f, a.pixels);
        double w = f.rect.width() / scale / a.pixels.width() * im.width(),
               h = f.rect.height() / scale / a.pixels.height() * im.height();
        if (!f.mask.isEmpty()) {
          QPainterPath shape;
          shape.addPolygon(f.outline());
          shape.closeSubpath();
          p.setRenderHint(QPainter::Antialiasing);
          p.setClipPath(shape, Qt::IntersectClip);
        }
        auto path = f.mask.isEmpty() ? mount(s.layout, f.rect) : QPainterPath();
        p.save();
        if (!path.isEmpty()) {
          p.setRenderHint(QPainter::Antialiasing);
          p.setClipPath(path, Qt::IntersectClip);
        }
        if (illustrated)
          weddingPlaceholder(p, s.theme, f.rect);
        else
          p.drawImage(
              QRectF(f.rect), im,
              QRectF((im.width() - w) * f.x, (im.height() - h) * f.y, w, h));
        p.restore();
        if (!path.isEmpty()) {
          p.save();
          p.setRenderHint(QPainter::Antialiasing);
          double unit = qMin(height, width);
          for (double margin : {unit / 125, unit / 75}) {
            p.setPen(QPen(QColor(style.accent),
                          margin == unit / 125 ? unit / 470 : unit / 1050));
            p.drawPath(mount(s.layout, QRectF(f.rect).adjusted(
                                           -margin, -margin, margin, margin)));
          }
          if (s.layout != "Heirloom")
            sprig(p, QPointF(width * .5, f.rect.bottom() + unit * .026),
                  unit * .17, QColor(style.accent));
          p.restore();
        }
        if (f.trim.style)
          drawDecor(p, f.rect, Art::Trim, f.trim,
                    path.isEmpty() ? f.outline() : path.toFillPolygon());
        int cap = f.rect.height() / 6;
        QRect capRect(f.rect.x(), f.rect.bottom() + 1 - cap, f.rect.width(),
                      cap);
        QRectF capBounds =
            rotation(f.rect, layer.angle, layer.shear).mapRect(QRectF(capRect));
        bool vecCap =
            skipVectorText && f.mask.isEmpty() && path.isEmpty() &&
            textEligible(s, key, f.fade, capBounds);
        label(p, capRect, f.caption, qMin(cap / 2, height / 45), !vecCap);
      });
    } else if (!key)
      composite(
          preview, p, QRect(0, 0, span(i), height), s.titleFade,
          [&](QPainter &p) {
            if (s.theme) {
              const int unit = qMin(height, width);
              bool facing = span(i) > width;
              bool side = facing && s.frames.size() == 1 &&
                          (s.frames[0].rect.right() < width ||
                           s.frames[0].rect.left() >= width);
              int cx = facing && (!side || s.frames[0].rect.x() < width)
                           ? 3 * width / 2
                           : width / 2;
              int cy =
                  side || s.frames.empty() ? height / 2 : height - height / 12;
              bool text = !s.title.isEmpty() || !s.subtitle.isEmpty();
              if (text && !side && !s.frames.isEmpty())
                p.fillRect(QRect(cx - width / 2, height - height / 6, width,
                                 height / 6),
                           QColor(style.paper));
              if (side)
                sprig(p, QPointF(cx, cy + unit * .16), unit * .14,
                      QColor(style.accent));
              if (text || side) {
                p.setRenderHint(QPainter::Antialiasing);
                p.setPen(QPen(QColor(style.accent), unit / 900.));
                int y = cy - (text ? unit / 15 : 0), d = unit / 105;
                for (int sign : {-1, 1})
                  p.drawLine(cx + sign * d * 2, y, cx + sign * unit / 9, y);
                p.drawPolygon(QPolygon{
                    {cx - d, y}, {cx, y - d}, {cx + d, y}, {cx, y + d}});
                auto line = [&](QString str, QString family, int size,
                                int center, QColor color, bool italic) {
                  if (str.isEmpty())
                    return;
                  QRect tr(cx - width / 2, center - size, width, 2 * size);
                  if (skipVectorText &&
                      textEligible(s, 0, s.titleFade, QRectF(tr)))
                    return;
                  QFont f(family);
                  f.setItalic(italic);
                  f.setPixelSize(size);
                  double length = QFontMetricsF(f).horizontalAdvance(str);
                  if (length > .86 * width)
                    f.setPixelSize(qMax(1, int(size * .86 * width / length)));
                  p.setFont(f);
                  p.setPen(color);
                  p.drawText(tr, Qt::AlignCenter | Qt::TextSingleLine, str);
                };
                line(s.title, style.font, unit / 18,
                     cy - (s.subtitle.isEmpty() ? 0 : unit / 100),
                     QColor(style.ink), s.theme == 3);
                line(s.subtitle, "Segoe UI", unit / 42, cy + unit / 23,
                     QColor(style.ink), false);
              }
              return;
            }
            int band = height / 7;
            QRect tr(0, s.frames.empty() ? (height - band) / 2 : height - band,
                     span(i), band);
            bool vecTitle =
                skipVectorText && textEligible(s, 0, s.titleFade, QRectF(tr));
            label(p, tr, s.title, height / 20, !vecTitle);
          });
    else {
      const auto &e = s.elements[-key - 1];
      bool vecElem =
          skipVectorText && e.type < 3 &&
          textEligible(s, key, e.fade,
                       rotation(e.rect, layer.angle, layer.shear)
                           .mapRect(QRectF(e.rect)));
      if (vecElem) {
        p.restore();
        continue;
      }
      composite(preview, p, e.rect, e.fade, [&](QPainter &p) {
        p.setRenderHint(QPainter::Antialiasing);
        p.setClipRect(e.rect, Qt::IntersectClip);
        p.setPen(Qt::NoPen);
        p.setBrush(e.color);
        auto r = e.rect;
        if (e.type == 8)
          drawDecor(p, r, Art::Motif, {e.motif, e.color});
        else if (e.type < 3) {
          drawType(&p, e);
        } else if (e.type == 3)
          p.drawRect(r);
        else if (e.type == 4)
          p.drawEllipse(r);
        else if (e.type == 5)
          p.drawPolygon(QPolygon{QPoint(r.center().x(), r.top()),
                                 r.bottomLeft(), r.bottomRight()});
        else if (e.type == 6)
          p.drawRoundedRect(r, r.height() * .16, r.height() * .16);
        else {
          p.setPen(QPen(e.color, e.points * 25400. / 72));
          p.drawLine(r.left(), r.center().y(), r.right(), r.center().y());
        }
      });
    }
    p.restore();
  }
  surface(Art::Border, s.border);
  p.restore();
}

QList<VectorGlyphPath> Book::collectVectorText(int i) const {
  QList<VectorGlyphPath> result;
  const auto &s = sheets[i];
  const auto &style = themes().at(s.theme);
  QRectF sheetClip(0, 0, span(i), height);
  for (int key : s.stack()) {
    const Layer &layer = s.layer(key);
    if (s.hidden(layer))
      continue;
    if (key > 0) {
      const auto &f = s.frames[key - 1];
      if (f.caption.isEmpty() || !f.mask.isEmpty() ||
          !mount(s.layout, f.rect).isEmpty())
        continue;
      int cap = f.rect.height() / 6;
      QRectF capRect(f.rect.x(), f.rect.bottom() + 1 - cap, f.rect.width(),
                     cap);
      QTransform rot = rotation(f.rect, layer.angle, layer.shear);
      if (!textEligible(s, key, f.fade, rot.mapRect(capRect)))
        continue;
      QFont font(style.font);
      font.setPixelSize(qMin(cap / 2, height / 45));
      for (auto &vg : vectorSimpleTextOutlines(
               font, capRect, Qt::AlignCenter | Qt::TextWordWrap, f.caption,
               QColor(style.ink))) {
        vg.transform = vg.transform * rot;
        vg.clip &= sheetClip;
        result.append(vg);
      }
    } else if (!key) {
      if (s.theme) {
        const int unit = qMin(height, width);
        bool facing = span(i) > width;
        bool side = facing && s.frames.size() == 1 &&
                    (s.frames[0].rect.right() < width ||
                     s.frames[0].rect.left() >= width);
        int cx = facing && (!side || s.frames[0].rect.x() < width)
                     ? 3 * width / 2
                     : width / 2;
        int cy = side || s.frames.empty() ? height / 2 : height - height / 12;
        auto emitLine = [&](QString str, QString family, int size, int center,
                            QColor color, bool italic) {
          if (str.isEmpty())
            return;
          QRectF tr(cx - width / 2, center - size, width, 2 * size);
          if (!textEligible(s, 0, s.titleFade, tr))
            return;
          QFont f(family);
          f.setItalic(italic);
          f.setPixelSize(size);
          double length = QFontMetricsF(f).horizontalAdvance(str);
          if (length > .86 * width)
            f.setPixelSize(qMax(1, int(size * .86 * width / length)));
          for (auto &vg : vectorSimpleTextOutlines(
                   f, tr, Qt::AlignCenter | Qt::TextSingleLine, str, color))
            result.append(vg);
        };
        emitLine(s.title, style.font, unit / 18,
                 cy - (s.subtitle.isEmpty() ? 0 : unit / 100),
                 QColor(style.ink), s.theme == 3);
        emitLine(s.subtitle, "Segoe UI", unit / 42, cy + unit / 23,
                 QColor(style.ink), false);
      } else if (!s.title.isEmpty()) {
        int band = height / 7;
        QRectF tr(0, s.frames.empty() ? (height - band) / 2 : height - band,
                  span(i), band);
        if (textEligible(s, 0, s.titleFade, tr)) {
          QFont font(style.font);
          font.setPixelSize(height / 20);
          for (auto &vg : vectorSimpleTextOutlines(
                   font, tr, Qt::AlignCenter | Qt::TextWordWrap, s.title,
                   QColor(style.ink)))
            result.append(vg);
        }
      }
    } else {
      const auto &e = s.elements[-key - 1];
      if (e.type >= 3 || e.text.isEmpty())
        continue;
      QTransform rot = rotation(e.rect, layer.angle, layer.shear);
      if (!textEligible(s, key, e.fade, rot.mapRect(QRectF(e.rect))))
        continue;
      for (auto &vg : vectorTextOutlines(e)) {
        vg.transform = vg.transform * rot;
        result.append(vg);
      }
    }
  }
  return result;
}
void Book::proof(QString path, bool spreads) const {
  check();
  QSaveFile out(path);
  require(out.open(QIODevice::WriteOnly), "Cannot open PDF output");
  {
    QPdfWriter pdf(&out);
    pdf.setResolution(300);
    require(pdf.setPageSize(QPageSize(QSizeF(width / 1000., height / 1000.),
                                      QPageSize::Millimeter, "Album",
                                      QPageSize::ExactMatch)) &&
                pdf.setPageMargins(QMarginsF()),
            "Invalid paper size");
    QPainter p;
    require(p.begin(&pdf), "Cannot start PDF");
    for (int i = 0; i < sheets.size(); i++)
      for (int side = 0; side < (spreads ? 1 : span(i) / width); side++) {
        int paper = spreads ? span(i) : width;
        if (spreads && i)
          require(pdf.setPageSize(QPageSize(
                      QSizeF(paper / 1000., height / 1000.),
                      QPageSize::Millimeter, "Sheet", QPageSize::ExactMatch)),
                  "Invalid paper");
        if (i || side)
          require(pdf.newPage(), "Cannot add page");
        p.save();
        p.scale(double(pdf.width()) / paper, double(pdf.height()) / height);
        p.translate(-side * width, 0);
        draw(p, i, false);
        p.restore();
      }
    require(p.end(), "Cannot finish PDF");
  }
  require(out.commit(), "Cannot save proof");
}
void Book::lab(QString dir, int dpi, bool singles) const {
  require(check(dpi).empty(),
          "Resolve blank sheets and resolution warnings first");
  require(!QFileInfo::exists(dir), "Choose a new output directory");
  QTemporaryDir temp(QFileInfo(dir).absolutePath() + "/.lab-XXXXXX");
  require(temp.isValid(), "Cannot stage export");
  QJsonObject hashes;
  int serial = 0;
  for (int i = 0; i < sheets.size(); i++) {
    for (int side = 0; side < (singles ? span(i) / width : 1); side++) {
      int paper = singles ? width : span(i);
      auto pixels = [&](int um) {
        return qRound(omega::to_pixels(um / 1000.,
                                       omega::PhysicalUnit::Millimeters, dpi));
      };
      QSize size(pixels(paper), pixels(height));
      require(qint64(size.width()) * size.height() <= 80000000,
              "Spread exceeds memory limit");
      QImage img(size, QImage::Format_RGB32);
      require(!img.isNull(), "Out of memory");
      img.setDotsPerMeterX(qRound(dpi / .0254));
      img.setDotsPerMeterY(img.dotsPerMeterX());
      img.setColorSpace(QColorSpace::SRgb);
      QPainter p(&img);
      p.scale(double(size.width()) / paper, double(size.height()) / height);
      p.translate(-side * width, 0);
      draw(p, i, false);
      p.end();
      QString name = QString("sheet-%1.jpg").arg(++serial, 4, 10, QChar('0'));
      QFile file(temp.filePath(name));
      require(file.open(QIODevice::ReadWrite) && img.save(&file, "JPEG", 98) &&
                  file.seek(0),
              "Image export failed");
      hashes[name] = digest(file.readAll());
    }
  }
  QFile m(temp.filePath("manifest.json"));
  auto data =
      QJsonDocument(QJsonObject{{"dpi", dpi}, {"sha256", hashes}}).toJson();
  require(m.open(QIODevice::WriteOnly) && m.write(data) == data.size() &&
              m.flush(),
          "Manifest write failed");
  m.close();
  require(QDir().rename(temp.path(), dir), "Cannot publish export");
  temp.setAutoRemove(false);
}
