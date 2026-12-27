#include "decor.h"
#include <cmath>
#include <numbers>
QStringList designs(Art role) {
  switch (role) {
  case Art::Paper:
    return {"Solid silk", "Dawn hills", "Palace arcade",
            "Lotus pond", "Sunburst",   "Scalloped canopy"};
  case Art::Texture:
    return {"Handloom",    "Diamond jali", "Polka gold",
            "Fish scales", "Block print",  "Chevron"};
  case Art::Mask:
    return {"Mughal arch", "Scallop", "Lotus window", "Heart",
            "Octagon",     "Oval",    "Ticket",       "Petal seal"};
  case Art::Trim:
    return {"Fine gold",    "Double mat",  "Pearl string",
            "Ivory fillet", "Dash stitch", "Triple fillet"};
  case Art::Border:
    return {"Temple corners", "Beaded edge",    "Lotus corners",
            "Woven ribbon",   "Marigold chain", "Deco steps"};
  case Art::Motif:
    return {"Lotus",         "Marigold", "Mandala",         "Henna sprig",
            "Wedding rings", "Diya",     "Heart",           "Starburst",
            "Toran bells",   "Paisley",  "Peacock feather", "Jasmine"};
  }
  return {};
}
namespace {
constexpr double pi = std::numbers::pi;
QPainterPath silhouette(int id) {
  QPainterPath a;
  if (id == 1) {
    a.moveTo(0, 1);
    a.lineTo(0, .38);
    a.cubicTo(0, .15, .31, .13, .5, 0);
    a.cubicTo(.69, .13, 1, .15, 1, .38);
    a.lineTo(1, 1);
  } else if (id == 4) {
    a.moveTo(.5, 1);
    a.cubicTo(.31, .78, 0, .52, 0, .28);
    a.cubicTo(0, -.04, .34, -.1, .5, .18);
    a.cubicTo(.66, -.1, 1, -.04, 1, .28);
    a.cubicTo(1, .52, .69, .78, .5, 1);
  } else if (id == 6)
    a.addEllipse(QRectF(0, 0, 1, 1));
  else if (id == 7) {
    a.moveTo(.13, 0);
    a.lineTo(.87, 0);
    a.quadTo(.87, .13, 1, .13);
    a.lineTo(1, .87);
    a.quadTo(.87, .87, .87, 1);
    a.lineTo(.13, 1);
    a.quadTo(.13, .87, 0, .87);
    a.lineTo(0, .13);
    a.quadTo(.13, .13, .13, 0);
  } else {
    int n = id == 5 ? 8 : 240;
    for (int i = 0; i < n; i++) {
      double t = 2 * pi * i / n + (id == 5 ? pi / 8 : 0);
      double r = id == 5   ? .5 / std::cos(pi / 8)
                 : id == 2 ? .48 + .02 * std::cos(20 * t)
                 : id == 3 ? .437 + .063 * std::cos(8 * t)
                           : .46 + .04 * std::cos(12 * t);
      QPointF point(.5 + r * std::cos(t), .5 + r * std::sin(t));
      if (i)
        a.lineTo(point);
      else
        a.moveTo(point);
    }
  }
  a.closeSubpath();
  auto b = a.boundingRect();
  QTransform m;
  m.scale(1 / b.width(), 1 / b.height());
  m.translate(-b.left(), -b.top());
  return m.map(a);
}
QPolygonF outline(int id) {
  if (!id)
    return {};
  auto a = silhouette(id);
  if (id == 5) {
    auto polygon = a.toFillPolygon();
    for (auto &pt : polygon) {
      pt.setX(qBound(0., pt.x(), 1.));
      pt.setY(qBound(0., pt.y(), 1.));
    }
    return polygon;
  }
  QPolygonF poly;
  for (int i = 0; i < 320; ++i) {
    auto pt = a.pointAtPercent(i / 320.);
    poly << QPointF(qBound(0., pt.x(), 1.), qBound(0., pt.y(), 1.));
  }
  return poly;
}
// Local coordinates run from -50 to 50. Keep every motif independent of fonts.
void motif(QPainter &p, int id, QColor c) {
  p.save();
  p.setPen(QPen(c, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);
  auto dot = [&](double x, double y, double r) {
    p.save();
    p.setBrush(c);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(x, y), r, r);
    p.restore();
  };
  auto leaf = [&](double x, double y, double turn, double length, double width,
                  bool solid) {
    p.save();
    p.translate(x, y);
    p.rotate(turn);
    QPainterPath a;
    a.cubicTo(-width, -length * .44, -width * .55, -length * .73, 0, -length);
    a.cubicTo(width * .55, -length * .73, width, -length * .44, 0, 0);
    if (solid)
      p.fillPath(a, c);
    else
      p.drawPath(a);
    p.restore();
  };
  switch (id) {
  case 1:
    for (int i = -2; i <= 2; i++)
      leaf(0, 25, i * 27, 58 - std::abs(i) * 2, 13, i == 0);
    for (int j : {-1, 1})
      leaf(0, 26, j * 83, 45, 9, true);
    p.drawLine(-26, 32, 26, 32);
    dot(0, 39, 3);
    break;
  case 4:
    p.rotate(32);
    p.drawLine(0, 44, 0, -26);
    leaf(0, -23, 0, 25, 9, true);
    for (int i = 0; i < 5; i++)
      for (int j : {-1, 1}) {
        int y = 38 - i * 12;
        leaf(0, y, j * 52, 31 - i * 2, 7, i % 2 == 0);
        dot(j * (28 - i), y - 7, 1.8);
      }
    break;
  case 5:
    for (int j : {-1, 1})
      for (double r : {25., 21.})
        p.drawEllipse(QPointF(j * 18, 6), r, r);
    p.drawPolygon(
        QPolygonF{{-10, -30}, {-5, -36}, {5, -36}, {10, -30}, {0, -19}});
    p.drawLine(-10, -30, 10, -30);
    break;
  case 6: {
    QPainterPath bowl(QPointF(-43, 6));
    bowl.cubicTo(-24, 50, 24, 50, 43, 6);
    bowl.closeSubpath();
    p.drawPath(bowl);
    p.drawEllipse(QRectF(-43, 0, 86, 12));
    leaf(0, 4, 0, 50, 19, false);
    leaf(0, 3, 0, 29, 10, true);
    for (int j = -3; j <= 3; j++)
      dot(j * 8, 17, 2);
    p.drawLine(-20, 41, 20, 41);
    break;
  }
  case 7:
    p.translate(-44, -41);
    p.scale(88, 84);
    p.fillPath(silhouette(4), c);
    break;
  case 9:
    for (int j = -1; j <= 1; ++j) {
      p.save();
      p.translate(j * 33, j == 0 ? 10 : -12);
      p.drawLine(0, -30, 0, -8);
      dot(0, -9, 3);
      QPainterPath bell(QPointF(-14, 18));
      bell.cubicTo(-7, 13, -14, -7, 0, -7);
      bell.cubicTo(14, -7, 7, 13, 14, 18);
      bell.closeSubpath();
      p.drawPath(bell);
      dot(0, 23, 3);
      p.drawLine(-10, 12, 10, 12);
      p.restore();
    }
    break;
  case 10: {
    QPainterPath curl(QPointF(32, -44));
    curl.cubicTo(-37, -40, -56, 37, -10, 43);
    curl.cubicTo(43, 49, 40, -8, 15, -14);
    curl.quadTo(0, -29, 32, -44);
    p.drawPath(curl);
    p.translate(-3, 14);
    p.scale(.48, .48);
    motif(p, 2, c);
    break;
  }
  case 11:
    p.rotate(22);
    p.drawLine(0, 48, 0, -6);
    for (int i = 0; i < 9; i++)
      for (int j : {-1, 1})
        leaf(0, 36 - i * 5, j * (54 - i * 4), 32 + i, 3, true);
    p.setBrush(c);
    p.drawEllipse(QRectF(-10, -34, 20, 24));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QRectF(-15, -40, 30, 34));
    break;
  default: {
    int n = id == 12 ? 6 : id == 8 ? 8 : id == 3 ? 16 : 12;
    for (int j = 0; j < n; j++) {
      if (id == 8)
        leaf(0, 0, 0, j % 2 ? 28 : 48, 6, true);
      else if (id == 2)
        p.drawEllipse(QRectF(-6, -43, 12, 30));
      else
        leaf(0, -10, 0, 34, id == 12 ? 18 : 9, id == 12);
      dot(0, -46, 1.5);
      p.rotate(360. / n);
    }
    if (id == 3)
      for (double r : {12., 29., 40.})
        p.drawEllipse(QPointF(), r, r);
    dot(0, 0, 7);
    break;
  }
  }
  p.restore();
}
void stamp(QPainter &p, QPointF pos, double size, int id, QColor ink) {
  p.save();
  p.translate(pos);
  p.scale(size / 100, size / 100);
  motif(p, id, ink);
  p.restore();
}
void pattern(QPainter &p, int id, QColor c, double w, double h) {
  double step = qMax(qMin(w, h) / 16, qMax(w, h) / 48);
  p.scale(step, step);
  p.setPen(QPen(c, .044));
  p.setBrush(Qt::NoBrush);
  for (int x = -1; x <= w / step + 1; x++)
    for (int y = -1; y <= h / step + 1; y++) {
      p.save();
      p.translate(x, y);
      switch (id) {
      case 1:
        for (double d : {0., .14, .5}) {
          p.drawLine(QLineF(d, 0, d, 1));
          p.drawLine(QLineF(0, d, 1, d));
        }
        break;
      case 2:
        p.drawPolygon(QPolygonF{{0, .5}, {.5, 0}, {1, .5}, {.5, 1}});
        p.drawEllipse(QPointF(.5, .5), .14, .14);
        break;
      case 3:
        p.setBrush(c);
        p.drawEllipse(QPointF(), .09, .09);
        p.drawEllipse(QPointF(.5, .5), .035, .035);
        break;
      case 4:
        for (double r : {.49, .33, .17}) {
          p.drawArc(QRectF(-r, -r, 2 * r, 2 * r), 0, 2880);
          p.drawArc(QRectF(.5 - r, .5 - r, 2 * r, 2 * r), 0, 2880);
        }
        break;
      case 5:
        stamp(p, {}, .87, 12, c);
        stamp(p, {.5, .5}, .36, 8, c);
        break;
      case 6:
        for (double d : {0., .18, .35})
          p.drawPolyline(QPolygonF{{0, d}, {.5, d + .45}, {1, d}});
        break;
      }
      p.restore();
    }
}
void rim(QPainter &p, int id, QColor c, double w, double h) {
  double u = qMin(w, h), m = .032 * u;
  QRectF box(m, m, w - 2 * m, h - 2 * m);
  p.setPen(QPen(c, u * .002));
  p.setBrush(Qt::NoBrush);
  p.drawRect(box);
  if (id == 1 || id == 6) {
    p.drawRect(box.adjusted(.007 * u, .007 * u, -.007 * u, -.007 * u));
    for (int x : {0, 1})
      for (int y : {0, 1}) {
        p.save();
        p.translate(x ? w - m : m, y ? h - m : m);
        p.scale(x ? -u : u, y ? -u : u);
        p.setPen(QPen(c, .003));
        for (double d : {.024, .043, .062}) {
          if (id == 1)
            p.drawPolygon(QPolygonF{{0, d}, {d, 0}, {d, d}});
          else
            p.drawPolyline(QPolygonF{{0, d}, {d, d}, {d, 0}});
        }
        p.restore();
      }
  } else if (id == 3) {
    for (auto pt :
         {box.topLeft(), box.topRight(), box.bottomLeft(), box.bottomRight()})
      stamp(p, pt, u * .064, 1, c);
  } else {
    p.translate(w * .5, h * .5);
    for (int i = 0; i < 4; i++) {
      p.save();
      p.translate(-w / 2 + m, -h / 2 + m);
      int n = qBound(3,
                     qRound((w - 2 * m) / u /
                            (id == 2   ? .019
                             : id == 4 ? .037
                                       : .054)),
                     150);
      double d = (w - 2 * m) / n;
      for (int j = 0; j < n; j++) {
        if (id == 5)
          stamp(p, {j * d, 0}, .046 * u, 2, c);
        if (id == 4)
          p.drawPolygon(QPolygonF{{j * d, 0},
                                  {(j + .5) * d, -.01 * u},
                                  {(j + 1) * d, 0},
                                  {(j + .5) * d, .01 * u}});
        if (id == 2) {
          p.setBrush(c);
          p.drawEllipse(QPointF(j * d, 0), u * .0035, u * .0035);
        }
      }
      p.restore();
      p.rotate(90);
      std::swap(w, h);
    }
  }
}
} // namespace
void drawDecor(QPainter &p, QRectF box, Art role, Decoration a,
               QPolygonF mask) {
  if (!a.style)
    return;
  p.save();
  p.setRenderHint(QPainter::Antialiasing);
  p.setClipRect(box, Qt::IntersectClip);
  p.setOpacity(p.opacity() * a.opacity / 100.);
  p.translate(box.topLeft());
  double w = box.width(), h = box.height(), u = qMin(w, h);
  auto c = a.ink;
  int id = a.style;
  if (role == Art::Paper) {
    p.fillRect(QRectF(0, 0, w, h), c);
    QColor light = c.lightness() < 155 ? Qt::white : Qt::black;
    p.setOpacity(p.opacity() * .105);
    p.setPen(Qt::NoPen);
    p.setBrush(light);
    if (id == 2) {
      p.drawEllipse(QPointF(w * .72, h * .31), u * .13, u * .13);
      for (int j = 0; j < 3; j++) {
        double y = h * (.52 + j * .15);
        QPainterPath hill(QPointF(0, h));
        hill.lineTo(0, y);
        hill.cubicTo(.3 * w, y - .38 * h, .55 * w, y + .25 * h, w, y - .08 * h);
        hill.lineTo(w, h);
        p.fillPath(hill, light);
      }
    } else if (id == 3) {
      p.scale(w / 3, h * .87);
      p.translate(0, .15);
      for (int j = 0; j < 3; j++) {
        p.fillPath(silhouette(1), light);
        p.translate(1, 0);
      }
    } else if (id == 4) {
      for (int j = 0; j < 6; j++)
        stamp(p, {w * (j + .5) / 6, h * (j % 2 ? .84 : .9)},
              qMin(w / 5, u * .28), 1, light);
      stamp(p, {w * .5, h * .32}, u * .52, 3, light);
    } else if (id == 5) {
      p.translate(w * .5, h * .5);
      double r = w + h;
      for (int j = 0; j < 36; j++) {
        p.drawPolygon(QPolygonF{{0, 0}, {r, 0}, {r, r * .075}});
        p.rotate(10);
      }
    } else if (id == 6) {
      for (int j = 0; j <= 8; j++)
        p.drawEllipse(QPointF(j * w / 8, 0), w * .083,
                      h * (.24 - .025 * std::abs(j - 4)));
    }
  } else if (role == Art::Texture)
    pattern(p, id, c, w, h);
  else if (role == Art::Border)
    rim(p, id, c, w, h);
  else if (role == Art::Motif) {
    p.translate(w / 2, h / 2);
    p.scale(w / 100, h / 100);
    motif(p, id, c);
  } else if (role == Art::Mask) {
    p.scale(w, h);
    p.fillPath(silhouette(id), c);
  } else {
    QPainterPath aPath;
    if (mask.empty())
      aPath.addRect(QRectF(0, 0, w, h));
    else {
      aPath.addPolygon(mask.translated(-box.topLeft()));
      aPath.closeSubpath();
    }
    p.setClipPath(aPath, Qt::IntersectClip);
    p.setBrush(Qt::NoBrush);
    auto stroke = [&](double weight, QColor ink,
                      Qt::PenStyle style = Qt::SolidLine) {
      p.setPen(QPen(ink, u * weight, style, Qt::RoundCap, Qt::RoundJoin));
      p.drawPath(aPath);
    };
    if (id == 2 || id == 4 || id == 6) {
      stroke(id == 4 ? .14 : .092, c);
      stroke(id == 4 ? .127 : .074, QColor("#fff9ea"));
      if (id != 4)
        stroke(id == 2 ? .018 : .05, c);
      if (id == 6) {
        stroke(.031, QColor("#fff9ea"));
        stroke(.014, c);
      }
    } else if (id == 3)
      stroke(.046, c, Qt::DotLine);
    else if (id == 5)
      stroke(.025, c, Qt::DashLine);
    else
      stroke(.026, c);
  }
  p.restore();
}
void decorate(Book &b, int index, Art role, Decoration a,
              const QList<int> &photos) {
  auto &s = b.sheets[index];
  require(!s.locked, "Unlock this sheet before decorating.");
  require(a.style >= 0 && a.style <= designs(role).size() && a.ink.isValid() &&
              a.opacity >= 0 && a.opacity <= 100,
          "Invalid design asset");
  if (role == Art::Mask || role == Art::Trim) {
    require(!photos.empty(),
            "Select a photo or choose all photos on this sheet.");
    for (int k : photos) {
      require(k > 0 && k <= s.frames.size() && !s.fixed(k) &&
                  !s.hidden(s.layer(k)),
              "Unlock, unpin and show the target photos first.");
      require(role != Art::Mask || !s.frames[k - 1].cell,
              "Custom grid cells retain their geometry. Choose another photo.");
    }
    for (int k : photos) {
      if (role == Art::Mask)
        s.frames[k - 1].mask = outline(a.style);
      else
        s.frames[k - 1].trim = a;
    }
  } else if (role == Art::Paper)
    s.paper = a;
  else if (role == Art::Texture)
    s.texture = a;
  else if (role == Art::Border)
    s.border = a;
  else {
    require(a.style > 0, "Select a motif.");
    Element e;
    e.type = 8;
    e.motif = a.style;
    e.color = a.ink;
    e.fade.start = a.opacity;
    e.layer.name = designs(role).at(a.style - 1);
    for (int k : s.stack(true))
      e.layer.z = qMax(e.layer.z, s.layer(k).z + 1);
    int d = qMin(b.width, b.height) / 4;
    e.rect = QRect((b.width - d) / 2, (b.height - d) / 2, d, d);
    s.elements << e;
  }
}
