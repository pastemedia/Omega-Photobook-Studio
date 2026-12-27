#include "production.h"
extern "C" {
#include "pico/picornt.h"
}
QList<QRectF> detectFaces(const QImage &image) {
  static QByteArray model = []() {
    QFile f(":/pico/facefinder");
    require(f.open(QIODevice::ReadOnly), "Missing face detector");
    return f.readAll();
  }();
  auto gray = image.convertToFormat(QImage::Format_Grayscale8);
  int w = gray.width(), h = gray.height();
  if (qMin(w, h) < 24)
    return {};
  float boxes[4096];
  int n = find_objects(boxes, 1024, model.data(), 0, gray.bits(), h, w,
                       gray.bytesPerLine(), 1.1f, .1f, 24, qMin(w, h));
  n = cluster_detections(boxes, n);
  QList<QRectF> faces;
  for (int i = 0; i < n; i++) {
    auto f = boxes + 4 * i;
    if (f[3] < 4)
      continue;
    double radius = f[2] * .6;
    faces << QRectF((f[1] - radius) / w, (f[0] - radius) / h, 2 * radius / w,
                    2 * radius / h)
                 .intersected(QRectF(0, 0, 1, 1));
  }
  return faces;
}
// Optimize crop position at fixed zoom. Protect every padded face and
// penalize the fold and caption band. Leave unrecognized frames alone.
bool positionFaces(Frame &f, QSize size, const QList<QRectF> &faces, int fold) {
  if (faces.empty() || f.pinned)
    return false;
  double scale = f.zoom * qMax(double(f.rect.width()) / size.width(),
                               double(f.rect.height()) / size.height());
  double w = f.rect.width() / scale / size.width(),
         h = f.rect.height() / scale / size.height();
  double best = 1e12;
  bool safe = false;
  for (int i = 0; i <= 50; i++)
    for (int j = 0; j <= 50; j++) {
      double x = i / 50., y = j / 50.;
      QRectF visible((1 - w) * x, (1 - h) * y, w,
                     h * (f.caption.isEmpty() ? 1 : 5. / 6));
      double cost = 0;
      for (auto face : faces) {
        auto kept = visible.intersected(face);
        cost +=
            1 - kept.width() * kept.height() / (face.width() * face.height());
        if (fold > 0 && f.rect.left() < fold && f.rect.right() >= fold) {
          double seam =
              visible.left() + w * (fold - f.rect.left()) / f.rect.width();
          if (face.left() < seam && face.right() > seam)
            cost += 1;
        }
      }
      double score = cost * 100 + (x - .5) * (x - .5) + (y - .5) * (y - .5);
      if (score < best) {
        best = score;
        safe = cost < 1e-6;
        f.x = x;
        f.y = y;
      }
    }
  return safe;
}
