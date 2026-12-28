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
enum class Pick { Unmarked, Keep, Reject };
struct Asset {
  QString name;
  QByteArray bytes;
  QSize pixels;
  QImage proxy;
  bool favorite = false;
  QString event;
  int stars = 0;
  Pick pick = Pick::Unmarked;
  bool soft = false, duplicate = false;
  QString sourcePath;
  qint64 byteSize = 0;
  qint64 storedSize() const { return !bytes.isEmpty() ? bytes.size() : byteSize; }
  bool linked() const { return bytes.isEmpty() && !sourcePath.isEmpty(); }
  QByteArray loadBytes() const;
  bool rejected() const { return pick == Pick::Reject; }
  bool featured() const { return favorite || stars >= 4; }
  bool placeholder() const {
    return name == "Replace photo.png" &&
           bytes.contains("OmegaTemplatePlaceholder");
  }
};
struct Fade {
  int mode = 0, start = 100, end = 0;
};
struct Layer {
  QString name;
  int z = 0;
  bool hidden = false, locked = false;
  double angle = 0;
  int parent = 0;
  double shear = 0;
};
struct Typography {
  QString family;
  int weight = 0, align = 0, vertical = 0, tracking = 0, leading = 120;
  bool italic = false, underline = false;
};
struct Decoration {
  int style=0;
  QColor ink=QColor("#b48941");
  int opacity=100;
};
struct ToneAdjust {
  double exposure = 0.0;
  int contrast = 0;
  int warmth = 0;
  int saturation = 0;
  bool monochrome = false;
  bool active() const {
    return qAbs(exposure) > 0.001 || contrast != 0 || warmth != 0 ||
           saturation != 0 || monochrome;
  }
  bool operator==(const ToneAdjust &) const = default;
};
QImage applyTone(const QImage &src, const ToneAdjust &tone);
enum class SpotFinish { None = 0, GoldFoil = 1, SilverFoil = 2, SpotUV = 3 };
QString spotFinishName(int spotFinish);
struct Element {
  int type = 0;
  QRect rect;
  QString text;
  QColor color = QColor("#163e39");
  double points = 24;
  Fade fade;
  Layer layer{"", 2};
  Typography font;
  QList<QTextLayout::FormatRange> runs;
  int motif = 0;
  int spotFinish = 0;
};
struct VectorGlyphPath {
  QPainterPath path;
  QColor color;
  QRectF clip;
  QTransform transform;
  QString spotName;
};
QList<VectorGlyphPath> vectorTextOutlines(const Element &e);
QList<VectorGlyphPath> vectorSimpleTextOutlines(const QFont &font,
                                                const QRectF &rect,
                                                int flags,
                                                const QString &text,
                                                const QColor &color);
QList<QRect> pageGrid(int width, int height, int count, int style);
struct GridCell {
  QPolygonF corners; // Before gutters, normalized to the chosen layout area.
  int margin = 0, gap = 0, variant = 0;
  bool across = false;
};
struct Frame {
  QString asset;
  QRect rect; // integer micrometres
  double x = .5, y = .5, zoom = 1;
  QString caption;
  bool pinned = false;
  QString id = uid();
  Fade fade;
  Layer layer;
  // Normalized frame-local coordinates travel with the frame, not the asset.
  QPolygonF mask;
  std::optional<GridCell> cell;
  Decoration trim;
  ToneAdjust tone;
  QPolygonF outline() const {
    if (mask.isEmpty())
      return QPolygonF(QRectF(rect));
    QTransform t;
    t.translate(rect.x(), rect.y());
    t.scale(rect.width(), rect.height());
    return t.map(mask);
  }
};
enum class LayoutPriority { Balanced, LeastCrop, Favourites };
struct ClientNote {
  QString status, comment, author;
  bool empty() const {
    return status.isEmpty() && comment.isEmpty() && author.isEmpty();
  }
};
struct Spread {
  QString title;
  QList<Frame> frames;
  bool locked = false;
  QString id = uid();
  QString layout, subtitle;
  int theme = 0;
  QList<Element> elements;
  Fade titleFade;
  Layer heading{"", 1};
  QList<QLineF> lines;
  static constexpr int folderBase = 1000000;
  QMap<int, Layer> folders;
  bool reflow = false;
  LayoutPriority priority = LayoutPriority::Balanced;
  Decoration paper, texture, border;
  ClientNote review;
  // Photos use positive keys, overlays negative keys, the title group zero.
  Layer &layer(int k) {
    if (k >= folderBase)
      return folders[k];
    return k > 0   ? frames[k - 1].layer
           : k < 0 ? elements[-1 - k].layer
                   : heading;
  }
  const Layer &layer(int k) const {
    if (k >= folderBase)
      return folders.constFind(k).value();
    return k > 0   ? frames.at(k - 1).layer
           : k < 0 ? elements.at(-1 - k).layer
                   : heading;
  }
  QRect bounds(int k) const {
    return k > 0   ? frames.at(k - 1).rect
           : k < 0 ? elements.at(-1 - k).rect
                   : QRect();
  }
  QList<int> stack(bool includeFolders = false) const;
  QList<int> ancestors(const Layer &l) const {
    QList<int> path;
    for (int p = l.parent; p; p = layer(p).parent) {
      require(folders.contains(p) && path.size() < 16,
              "Invalid folder or more than 16 nesting levels.");
      path << p;
    }
    return path;
  }
  bool inherits(const Layer &l, bool Layer::*flag) const {
    if (l.*flag)
      return true;
    for (int p : ancestors(l))
      if (layer(p).*flag)
        return true;
    return false;
  }
  bool hidden(const Layer &l) const { return inherits(l, &Layer::hidden); }
  bool blocked(const Layer &l) const {
    return locked || inherits(l, &Layer::locked);
  }
  bool fixed(int k) const {
    return blocked(layer(k)) ||
           (k > 0 && k < folderBase && frames[k - 1].pinned);
  }
};
QTransform rotation(QRect, double, double shear = 0);
enum class Arrange {
  Start,
  Center,
  End,
  Centers,
  Gaps,
  Starts,
  Ends,
  FixedGap
};
struct Arrangement {
  Arrange mode = Arrange::Start;
  bool vertical = false;
  std::optional<QRectF> area;
  std::optional<int> key;
  double gap = 0;
};
QRectF visualBounds(const Spread &, int);
Spread arrangeLayers(const Spread &, QList<int>, Arrangement, QRect paper);
struct TextInteraction {
  int cursor = 0, anchor = 0;
  std::optional<QPointF> hit;
};
bool drawType(QPainter *, const Element &, TextInteraction *editing = nullptr);
QRect folderBounds(const Spread &, int);
Spread transformFolder(const Spread &, int, QRect target, double degrees,
                       QRect paper);
struct WeddingOptions {
  int theme = 1, density = 3, seed = 0;
  bool panorama = false, unusedOnly = false, byName = false;
  bool protectFaces = true;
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
  int unit = 0, spacing = 10000, margin = 5000;
  bool grid = false, guides = true, snap = false;
  int pages() const { return 2 * sheets.size() - 2; }
  int span(int i) const {
    return i == 0 || i == sheets.size() - 1 ? width : width * 2;
  }
  QString add(QString, QByteArray);
  QString addLinked(QString path);
  QList<Spread> roster(QString) const;
  void draft(int seed);
  Book wedding(const WeddingOptions &) const;
  QList<Spread> alternatives(int index, const WeddingOptions &) const;
  void save(QString) const;
  static Book open(QString);
  QStringList check(int ppi = 250) const;
  void draw(QPainter &, int, bool preview, bool skipVectorText = false) const;
  QList<VectorGlyphPath> collectVectorText(int i) const;
  void proof(QString, bool spreads = false) const;
  void lab(QString, int dpi, bool singles = false) const;
};
QList<QRect> recipe(int w, int h, int count, int variant);
QString digest(const QByteArray &);
