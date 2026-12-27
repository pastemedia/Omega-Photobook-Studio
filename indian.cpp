#include "indian.h"
#include <cmath>

const QList<Chapter> &chapters() {
  static const QList<Chapter> events = {
      {"Pre-wedding", "Before the vows", 1, 2},
      {"Engagement", "The exchange of rings", 2, 2},
      {"Getting ready", "The finishing touches", 1, 3},
      {"Mehendi", "Henna and hands", 2, 3},
      {"Haldi", "A morning in gold", 3, 3},
      {"Sangeet", "Music and dancing", 2, 4},
      {"Baraat", "The arrival", 3, 2},
      {"Ceremony", "The wedding vows", 1, 1},
      {"Pheras", "Around the sacred fire", 1, 4},
      {"Anand Karaj", "The wedding hymns", 2, 1},
      {"Nikah", "The marriage covenant", 2, 2},
      {"Family", "Generations together", 2, 4},
      {"Portraits", "Just the two of us", 1, 2},
      {"Vidaai", "A farewell", 2, 1},
      {"Reception", "An evening of celebration", 3, 4}};
  return events;
}

namespace {
QColor blend(QColor a, QColor b, double t) {
  return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t,
                          a.greenF() * (1 - t) + b.greenF() * t,
                          a.blueF() * (1 - t) + b.blueF() * t);
}
// Draw at a fixed local scale so small thumbnails and large proofs share paths.
void ornament(QPainter &p, QPointF center, double radius, int motif,
              QColor ink) {
  p.save();
  p.translate(center);
  p.scale(radius / 100, radius / 100);
  p.setPen(QPen(ink, 2));
  p.setBrush(Qt::NoBrush);
  int petals = motif == 1 ? 8 : motif == 3 ? 18 : 12;
  for (int i = 0; i < petals; ++i) {
    if (motif == 4 || motif == 5) {
      p.drawPolygon(QPolygonF{{0, -100}, {17, -61}, {0, -28}, {-17, -61}});
      if (motif == 5)
        p.drawRect(QRectF(-5, -67, 10, 10));
      else
        p.drawEllipse(QPointF(0, -60), 5, 5);
    } else {
      QPainterPath petal(QPointF(0, -15));
      petal.cubicTo(-12, -42, -25, -61, 0, -98);
      petal.cubicTo(25, -61, 12, -42, 0, -15);
      if (motif == 3)
        p.fillPath(petal, ink);
      else
        p.drawPath(petal);
      if (motif == 2)
        p.drawLine(QPointF(0, -30), QPointF(0, -75));
      if (motif == 0)
        p.drawEllipse(QPointF(0, -66), 6, 6);
    }
    p.rotate(360. / petals);
  }
  p.drawEllipse(QPointF(), 20, 20);
  p.setBrush(ink);
  p.drawEllipse(QPointF(), 10, 10);
  p.restore();
}
} // namespace
void weddingPaper(QPainter &p, int theme, int w, int h, bool pair,
                  bool medallion, bool edging) {
  p.save();
  p.setRenderHint(QPainter::Antialiasing);
  auto accent = QColor(themes().at(theme).accent);
  double unit = qMin(w, h), m = .027 * unit;
  int k = theme - firstIndianTheme;
  for (int side = 0; side <= (pair ? 1 : 0); ++side) {
    p.save();
    p.translate(side * w, 0);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(accent, unit * .0017));
    if (edging) {
      QRectF border(m, m, w - 2 * m, h - 2 * m);
      p.drawRect(border);
      if (k == 1 || k == 0 || k == 5) {
        double d = unit * (k == 1 ? .010 : .005);
        p.setPen(QPen(accent, unit * (k == 1 ? .004 : .001)));
        p.drawRect(border.adjusted(d, d, -d, -d));
      }
      for (auto c : {border.topLeft(), border.topRight(), border.bottomLeft(),
                     border.bottomRight()}) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(themes().at(theme).paper));
        p.drawEllipse(c, m * .9, m * .9);
        ornament(p, c, m * .88, k, accent);
      }
      for (int edge : {0, 1}) {
        p.save();
        p.translate(.5 * w, edge ? h - m : m);
        if (k >= 2) {
          p.save();
          p.scale(unit, edge ? -unit : unit);
          p.setPen(QPen(accent, .0016));
          p.setBrush(Qt::NoBrush);
          double length = .5 * w / unit - .17;
          int cells = qMax(1, qRound(length / (k == 3 ? .085 : .035)));
          double step = length / cells;
          for (int sideSign : {-1, 1}) {
            p.save();
            p.scale(sideSign, 1);
            p.translate(.105, .012);
            for (int j = 0; j < cells; ++j) {
              double r = step * .5;
              if (k == 2) {
                p.drawLine(QPointF(0, 0), QPointF(step, 0));
                for (int sign : {-1, 1}) {
                  QPainterPath leaf;
                  leaf.moveTo(0, 0);
                  leaf.quadTo(r, sign * .011, step * .77, sign * .008);
                  leaf.quadTo(r, 0, 0, 0);
                  p.fillPath(leaf, accent);
                }
              } else if (k == 3) {
                QPainterPath loop;
                loop.moveTo(0, -.012);
                loop.quadTo(r, .023, step, -.012);
                p.fillPath(loop, accent);
                p.drawPath(loop);
                p.setBrush(accent);
                p.drawEllipse(QPointF(r, .009), .004, .004);
              } else {
                p.drawPolygon(
                    QPolygonF{{0, 0}, {r, -.008}, {step, 0}, {r, .008}});
                if (k == 5) {
                  p.fillRect(QRectF(r - .004, -.004, .008, .008), accent);
                  p.drawPolyline(QPolygonF{{0, .006}, {r, .014}, {step, .006}});
                } else {
                  p.drawLine(QPointF(0, -.008), QPointF(step, .008));
                  p.drawLine(QPointF(0, .008), QPointF(step, -.008));
                }
              }
              p.translate(step, 0);
            }
            p.restore();
          }
          p.restore();
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(themes().at(theme).paper));
        p.drawRect(QRectF(-unit * .089, -m * .92, unit * .178, m * 1.84));
        p.setBrush(accent);
        for (int i = -3; i <= 3; ++i) {
          if (!i) {
            ornament(p, {}, unit * .021, k, accent);
            continue;
          }
          double x = unit * .025 * i, r = unit * (.010 - .0018 * qAbs(i));
          if (k == 3 || k == 2)
            p.drawEllipse(QPointF(x, 0), r, r);
          else
            p.drawPolygon(QPolygonF{{x - r, 0}, {x, -r}, {x + r, 0}, {x, r}});
        }
        p.restore();
      }
    }
    if (medallion) {
      ornament(p, {w * .5, h * .37}, unit * .142, k, accent);
      p.setPen(QPen(accent, unit * .001));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(QPointF(w * .5, h * .37), unit * .151, unit * .151);
    }
    p.restore();
  }
  p.restore();
}

void weddingPlaceholder(QPainter &p, int theme, QRect rect) {
  auto &themeInfo = themes().at(theme);
  QColor paper(themeInfo.paper), accent(themeInfo.accent);
  p.save();
  p.setRenderHint(QPainter::Antialiasing);
  p.setClipRect(rect, Qt::IntersectClip);
  p.translate(rect.x(), rect.y());
  double w = rect.width(), h = rect.height(), u = qMin(w, h);
  // Keep proof placeholders independent of PDF shading transforms.
  p.fillRect(QRectF(0, 0, w, h), blend(paper, accent, .24));
  p.setPen(Qt::NoPen);
  p.setBrush(blend(paper, accent, .82));
  p.drawEllipse(QPointF(w * .61, h * .39), .087 * u, .087 * u);
  for (int i = 0; i < 2; ++i) {
    QPainterPath hill(QPointF(0, h));
    hill.lineTo(0, h * (i ? .8 : .52));
    if (i)
      hill.cubicTo(.4 * w, .89 * h, .61 * w, .38 * h, w, .59 * h);
    else
      hill.cubicTo(.25 * w, .35 * h, .56 * w, .96 * h, w, .7 * h);
    hill.lineTo(w, h);
    hill.closeSubpath();
    p.fillPath(hill, blend(paper, accent, i ? .56 : .39));
  }
  p.restore();
}

namespace {
void lettering(Spread &s, QRect box, QString text, QColor color, QString font,
               double scale, bool small = false) {
  if (text.isEmpty())
    return;
  Element e;
  e.type = small ? 1 : 0;
  e.rect = box;
  e.color = color;
  e.text = text;
  e.font.family = font;
  e.font.align = 1;
  e.font.vertical = 1;
  e.font.weight = small ? 500 : 400;
  e.font.tracking = small ? 140 : 8;
  e.layer.name = small ? "Inscription" : "Heading";
  QFont f(font);
  f.setPixelSize(128);
  f.setWeight(QFont::Weight(e.font.weight));
  f.setLetterSpacing(QFont::AbsoluteSpacing, e.font.tracking * .128);
  double em =
      qMin(scale, .94 * box.width() * 128 /
                      qMax(1., QFontMetricsF(f).horizontalAdvance(text)));
  e.points = qBound(.1, em * 72 / 25400, 500.);
  while (!drawType(nullptr, e) && e.points > 1)
    e.points *= .94;
  s.elements << e;
}
QPolygonF mountMask(int style) {
  if (!style)
    return {};
  QPainterPath path;
  if (style == 1) {
    path.moveTo(0, 1);
    path.lineTo(0, .39);
    path.cubicTo(0, .17, .21, .065, .5, 0);
    path.cubicTo(.79, .065, 1, .17, 1, .39);
    path.lineTo(1, 1);
  } else if (style == 2)
    path.addEllipse(QRectF(0, 0, 1, 1));
  else
    path.addRoundedRect(QRectF(0, 0, 1, 1), .09, .09);
  path.closeSubpath();
  QPolygonF mask;
  for (int i = 0; i < 144; ++i)
    mask << path.pointAtPercent(i / 144.);
  return mask;
}
void addPage(Spread &s, QRect area, int n, int gap, int pattern, int mask) {
  auto cut = [gap](QRect a, bool vertical, double ratio) {
    int span = (vertical ? a.width() : a.height()) - gap;
    int first = qRound(span * ratio);
    auto l = a, r = a;
    if (vertical) {
      l.setWidth(first);
      r.setLeft(l.right() + 1 + gap);
    } else {
      l.setHeight(first);
      r.setTop(l.bottom() + 1 + gap);
    }
    return std::pair(l, r);
  };
  auto add = [&](QRect r, int kind = 0) {
    Frame f;
    f.rect = r;
    f.mask = mountMask(kind);
    s.frames << f;
  };
  if (n == 1) {
    add(area, mask);
    return;
  }
  bool vertical = pattern % 2;
  if (n == 2) {
    auto [a, b] = cut(area, vertical, pattern % 3 == 0 ? .59 : .5);
    add(a, mask);
    add(b, mask);
    return;
  }
  auto [a, b] = cut(area, vertical, n == 4 ? .5 : .56);
  auto [c, d] = cut(b, !vertical, .5);
  if (n == 4) {
    auto [e, f] = cut(a, !vertical, .5);
    add(e, mask);
    add(f, mask);
  } else
    add(a, mask);
  add(c, mask);
  add(d, mask);
}
} // namespace
Book weddingCollection(const Book &source, const CollectionSettings &cfg) {
  require(cfg.theme >= firstIndianTheme && cfg.theme < themes().size() &&
              cfg.spacing >= 0 && cfg.spacing <= 40 && cfg.shape >= 0 &&
              cfg.shape <= 4,
          "Choose a valid collection.");
  Book book;
  book.width = source.width;
  book.height = source.height;
  book.unit = source.unit;
  book.margin = source.margin;
  book.guides = false;
  book.sheets.clear();
  int w = book.width, h = book.height, u = qMin(w, h),
      gap = u * cfg.spacing / 1000;
  const auto &theme = themes().at(cfg.theme);
  QString family = cfg.font.isEmpty() ? theme.font : cfg.font;
  auto box = [&](int x, int y, int dx, int dy) {
    return QRect(w * x / 1000, h * y / 1000, w * dx / 1000, h * dy / 1000);
  };
  auto text = [&](Spread &s, QRect r, QString value, double size,
                  bool small = false) {
    lettering(s, r, value, QColor(small ? theme.accent : theme.ink),
              small ? "Segoe UI" : family, u * size, small);
  };
  auto shape = [&](int preferred) {
    return cfg.shape ? cfg.shape - 1 : preferred;
  };
  int motif = cfg.theme - firstIndianTheme;
  Spread front;
  front.theme = cfg.theme;
  front.layout = "Front cover";
  text(front, box(100, 62, 800, 53), "THE WEDDING OF", .023, true);
  addPage(front, box(146, 145, 708, 557), 1, gap, 0,
          shape(QList<int>{1, 0, 2, 3, 1, 0}[motif]));
  text(front, box(60, 715, 880, 129), cfg.names, .079);
  text(front, box(90, 847, 820, 61), cfg.date, .025, true);
  book.sheets << front;
  for (int i = 0; i < chapters().size(); ++i) {
    if (cfg.excluded.contains(i))
      continue;
    auto event = chapters()[i];
    int variant = cfg.variations.value(i, 0);
    require(variant >= 0 && variant <= 2, "Unknown layout variation.");
    Spread sheet;
    sheet.theme = cfg.theme;
    sheet.layout = event.name;
    int left = variant == 1   ? 1
               : variant == 2 ? qMin(4, event.left + 1)
                              : event.left;
    int right = variant == 1   ? qMin(2, event.right)
                : variant == 2 ? qMin(4, event.right + 1)
                               : event.right;
    bool reversed = variant == 1;
    int titleX = reversed ? w : 0;
    bool bottom = (i % 3 == 2 || variant == 2);
    int top = bottom ? 768 : 70;
    text(sheet, box(70, top, 860, 56).translated(titleX, 0),
         event.subtitle.toUpper(), .022, true);
    text(sheet, box(60, top + 49, 880, 110).translated(titleX, 0),
         cfg.titles.value(i, event.name), .066);
    auto lead = box(70, bottom ? 75 : 249, 860, 674).translated(titleX, 0);
    auto gallery = box(70, 74, 860, 850).translated(w - titleX, 0);
    int primary = shape(left == 1 ? (motif == 0 || motif == 4 ? 1
                                     : motif == 2             ? 2
                                     : motif == 3             ? 3
                                                              : 0)
                                  : 0);
    int secondary = shape(right == 1 ? primary : 0);
    if (!reversed)
      addPage(sheet, lead, left, gap, i, primary);
    addPage(sheet, gallery, right, gap, i + 1 + variant, secondary);
    if (reversed)
      addPage(sheet, lead, left, gap, i, primary);
    book.sheets << sheet;
  }
  require(book.sheets.size() > 1, "Include at least one event.");
  Spread back;
  back.theme = cfg.theme;
  back.layout = "Keepsake";
  text(back, box(80, 548, 840, 118), cfg.names, .061);
  text(back, box(100, 692, 800, 57), cfg.date, .023, true);
  book.sheets << back;
  book = makeTemplate(book);
  if (cfg.fill) {
    QMap<QString, QStringList> pool;
    for (auto id : source.order) {
      const auto &a = source.assets.constFind(id).value();
      if (!a.placeholder() && !a.rejected() && !a.event.trimmed().isEmpty())
        pool[a.event.trimmed().toCaseFolded()] << id;
    }
    for (auto &group : pool)
      std::stable_sort(
          group.begin(), group.end(), [&](const QString &a, const QString &b) {
            auto score = [&](const QString &id) {
              const auto &photo = source.assets.constFind(id).value();
              return std::pair(photo.featured(), photo.stars);
            };
            return score(a) > score(b);
          });
    for (int index = 1; index + 1 < book.sheets.size(); ++index) {
      auto &sheet = book.sheets[index];
      auto &ids = pool[sheet.layout.toCaseFolded()];
      for (auto &frame : sheet.frames) {
        if (ids.empty())
          break;
        auto id = ids.takeFirst();
        book.assets[id] = source.assets.value(id);
        book.order << id;
        frame.asset = id;
      }
    }
    // The front portrait is intentionally left for the couple to choose.
  }
  return book;
}
