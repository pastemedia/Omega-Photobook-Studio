#include "album.h"
#include "omega/foundation/geometry.hpp"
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
QString Book::add(QString name, QByteArray data) {
  require(data.size() <= 128 * 1024 * 1024, "Image exceeds 128 MiB");
  auto key = digest(data);
  if (assets.contains(key))
    return key;
  qint64 payload = data.size();
  for (const auto &a : std::as_const(assets))
    payload += a.bytes.size();
  require(payload <= 1008LL * 1024 * 1024 && order.size() < 10000,
          "Portable album capacity exceeded");
  QSize original;
  auto proxy = decode(data, 384, &original);
  assets.insert(key, {QFileInfo(name).fileName(), data, original, proxy});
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
  QStringList remaining = order;
  QList<int> free;
  for (int i = 0; i < sheets.size(); i++) {
    auto &s = sheets[i];
    bool keep = i == 0 || i == sheets.size() - 1 || s.locked;
    for (auto &f : s.frames)
      keep |= f.pinned || !f.caption.isEmpty();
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
    if (s.frames.empty() && s.title.isEmpty() && s.subtitle.isEmpty())
      issues << QString("Sheet %1 is blank").arg(i + 1);
    for (auto &f : s.frames) {
      require(assets.contains(f.asset) && f.rect.width() > 0 &&
                  f.rect.height() > 0 &&
                  QRect(0, 0, span(i), height).contains(f.rect) &&
                  f.zoom >= 1 && f.zoom <= 10 && f.x >= 0 && f.x <= 1 &&
                  f.y >= 0 && f.y <= 1,
              "Invalid frame or missing asset");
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

void Book::draw(QPainter &p, int i, bool preview) const {
  p.save();
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  const auto &style = themes().at(sheets[i].theme);
  p.fillRect(QRect(0, 0, span(i), height), QColor(style.paper));
  auto &s = sheets[i];
  auto label = [&](QRect r, QString str, int size) {
    if (str.isEmpty())
      return;
    p.save();
    QColor paper(style.paper);
    paper.setAlpha(235);
    p.fillRect(r, paper);
    p.setPen(QColor(style.ink));
    QFont font(style.font);
    font.setPixelSize(size);
    p.setFont(font);
    p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap, str);
    p.restore();
  };
  for (auto &f : s.frames) {
    auto &a = assets.constFind(f.asset).value();
    auto im = preview ? a.proxy : decode(a.bytes, 0);
    double scale = scaleFor(f, a.pixels);
    double w = f.rect.width() / scale / a.pixels.width() * im.width(),
           h = f.rect.height() / scale / a.pixels.height() * im.height();
    auto path = mount(s.layout, f.rect);
    p.save();
    if (!path.isEmpty()) {
      p.setRenderHint(QPainter::Antialiasing);
      p.setClipPath(path, Qt::IntersectClip);
    }
    p.drawImage(QRectF(f.rect), im,
                QRectF((im.width() - w) * f.x, (im.height() - h) * f.y, w, h));
    p.restore();
    if (!path.isEmpty()) {
      p.save();
      p.setRenderHint(QPainter::Antialiasing);
      double unit = qMin(height, width);
      for (double margin : {unit / 125, unit / 75}) {
        p.setPen(QPen(QColor(style.accent),
                      margin == unit / 125 ? unit / 470 : unit / 1050));
        p.drawPath(mount(s.layout, QRectF(f.rect).adjusted(-margin, -margin,
                                                           margin, margin)));
      }
      if (s.layout != "Heirloom")
        sprig(p, QPointF(width * .5, f.rect.bottom() + unit * .026), unit * .17,
              QColor(style.accent));
      p.restore();
    }
    int cap = f.rect.height() / 6;
    label({f.rect.x(), f.rect.bottom() + 1 - cap, f.rect.width(), cap},
          f.caption, qMin(cap / 2, height / 45));
  }
  if (s.theme) {
    const int unit = qMin(height, width);
    bool facing = span(i) > width;
    bool side =
        facing && s.frames.size() == 1 &&
        (s.frames[0].rect.right() < width || s.frames[0].rect.left() >= width);
    int cx = facing && (!side || s.frames[0].rect.x() < width) ? 3 * width / 2
                                                               : width / 2;
    int cy = side || s.frames.empty() ? height / 2 : height - height / 12;
    bool text = !s.title.isEmpty() || !s.subtitle.isEmpty();
    if (text && !side && !s.frames.isEmpty())
      p.fillRect(QRect(cx - width / 2, height - height / 6, width, height / 6),
                 QColor(style.paper));
    if (side)
      sprig(p, QPointF(cx, cy + unit * .16), unit * .14, QColor(style.accent));
    if (text || side) {
      p.setRenderHint(QPainter::Antialiasing);
      p.setPen(QPen(QColor(style.accent), unit / 900.));
      int y = cy - (text ? unit / 15 : 0), d = unit / 105;
      for (int sign : {-1, 1})
        p.drawLine(cx + sign * d * 2, y, cx + sign * unit / 9, y);
      p.drawPolygon(
          QPolygon{{cx - d, y}, {cx, y - d}, {cx + d, y}, {cx, y + d}});
      auto line = [&](QString str, QString family, int size, int center,
                      QColor color, bool italic) {
        if (str.isEmpty())
          return;
        QFont f(family);
        f.setItalic(italic);
        f.setPixelSize(size);
        double length = QFontMetricsF(f).horizontalAdvance(str);
        if (length > .86 * width)
          f.setPixelSize(qMax(1, int(size * .86 * width / length)));
        p.setFont(f);
        p.setPen(color);
        p.drawText(QRect(cx - width / 2, center - size, width, 2 * size),
                   Qt::AlignCenter | Qt::TextSingleLine, str);
      };
      line(s.title, style.font, unit / 18,
           cy - (s.subtitle.isEmpty() ? 0 : unit / 100), QColor(style.ink),
           s.theme == 3);
      line(s.subtitle, "Segoe UI", unit / 42, cy + unit / 23, QColor(style.ink),
           false);
    }
    p.restore();
    return;
  }
  int band = height / 7;
  label({0, s.frames.empty() ? (height - band) / 2 : height - band, span(i),
         band},
        s.title, height / 20);
  p.restore();
}
void Book::proof(QString path) const {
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
      for (int side = 0; side < span(i) / width; side++) {
        if (i || side)
          require(pdf.newPage(), "Cannot add page");
        p.save();
        p.scale(double(pdf.width()) / width, double(pdf.height()) / height);
        p.translate(-side * width, 0);
        draw(p, i, false);
        p.restore();
      }
    require(p.end(), "Cannot finish PDF");
  }
  require(out.commit(), "Cannot save proof");
}
void Book::lab(QString dir, int dpi) const {
  require(check(dpi).empty(),
          "Resolve blank sheets and resolution warnings first");
  require(!QFileInfo::exists(dir), "Choose a new output directory");
  QTemporaryDir temp(QFileInfo(dir).absolutePath() + "/.lab-XXXXXX");
  require(temp.isValid(), "Cannot stage export");
  QJsonObject hashes;
  for (int i = 0; i < sheets.size(); i++) {
    auto pixels = [&](int um) {
      return qRound(
          omega::to_pixels(um / 1000., omega::PhysicalUnit::Millimeters, dpi));
    };
    QSize size(pixels(span(i)), pixels(height));
    require(qint64(size.width()) * size.height() <= 80000000,
            "Spread exceeds memory limit");
    QImage img(size, QImage::Format_RGB32);
    require(!img.isNull(), "Out of memory");
    img.setDotsPerMeterX(qRound(dpi / .0254));
    img.setDotsPerMeterY(img.dotsPerMeterX());
    img.setColorSpace(QColorSpace::SRgb);
    QPainter p(&img);
    p.scale(double(size.width()) / span(i), double(size.height()) / height);
    draw(p, i, false);
    p.end();
    QString name = QString("sheet-%1.jpg").arg(i + 1, 4, 10, QChar('0'));
    QFile file(temp.filePath(name));
    require(file.open(QIODevice::ReadWrite) && img.save(&file, "JPEG", 98) &&
                file.seek(0),
            "Image export failed");
    hashes[name] = digest(file.readAll());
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
