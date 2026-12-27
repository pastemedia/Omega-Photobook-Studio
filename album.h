#pragma once
#include "omega/foundation/uuid.hpp"
#include <QtGui>
#include <optional>
inline QString uid() {
  return QString::fromStdString(
      omega::uuid_to_string(omega::generate_uuid_v4()));
}
inline void require(bool pass, QString reason) {
  if (!pass)
    throw std::runtime_error(reason.toStdString());
}
struct Asset {
  QString name;
  QByteArray bytes;
  QSize pixels;
  QImage proxy;
  bool favorite = false;
  QString event;
};
struct Frame {
  QString asset;
  QRect rect; // integer micrometres
  double x = .5, y = .5, zoom = 1;
  QString caption;
  bool pinned = false;
  QString id = uid();
};
struct Spread {
  QString title;
  QList<Frame> frames;
  bool locked = false;
  QString id = uid();
  QString layout, subtitle;
  int theme = 0;
};
struct WeddingOptions {
  int theme = 1, density = 3, seed = 0;
  bool panorama = false, unusedOnly = false, byName = false;
};
struct WeddingLayout {
  QString name;
  QList<QRect> boxes;
};
struct WeddingTheme {
  QString name, paper, ink, accent, font;
};
const QList<WeddingTheme> &themes();
QList<WeddingLayout> weddingLayouts(int w, int h, int count, bool cover,
                                    bool panorama, bool title);
struct Book {
  int width = 210000, height = 210000;
  QList<Spread> sheets = {{"Our story"}, {}, {"Back cover"}};
  QMap<QString, Asset> assets;
  QStringList order;
  int pages() const { return 2 * sheets.size() - 2; }
  int span(int i) const {
    return i == 0 || i == sheets.size() - 1 ? width : width * 2;
  }
  QString add(QString, QByteArray);
  QList<Spread> roster(QString) const;
  void draft(int seed);
  Book wedding(const WeddingOptions &) const;
  QList<Spread> alternatives(int index, const WeddingOptions &) const;
  void save(QString) const;
  static Book open(QString);
  QStringList check(int ppi = 250) const;
  void draw(QPainter &, int, bool preview) const;
  void proof(QString) const;
  void lab(QString, int dpi) const;
};
QList<QRect> recipe(int w, int h, int count, int variant);
QString digest(const QByteArray &);
