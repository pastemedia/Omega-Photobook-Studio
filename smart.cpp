#include "smart.h"
#include "production.h"
#include <cmath>

namespace {
struct Photo {
  double ratio;
  bool star;
};
struct Plan {
  QList<QRect> boxes;
  QString name;
  double cost = 0, fit = 0;
};

// Preserve the album's reading order. Try every contiguous partition into
// justified strips, in both orientations. The longest strip has six photos.
QList<Plan> pagePlans(QRect page, const QList<Photo> &photos, int margin,
                      int gap, LayoutPriority priority, double targetArea) {
  const int n = photos.size();
  QList<Plan> best;
  auto consider = [&](Plan plan) {
    double mean = double(page.width()) * page.height() / n;
    for (int i = 0; i < n; ++i) {
      auto r = plan.boxes[i];
      if (qMin(r.width(), r.height()) < 1000)
        return;
      double relative = double(r.width()) / r.height() / photos[i].ratio;
      double fit = qMin(relative, 1 / relative);
      double size = r.width() * double(r.height()) / mean;
      plan.fit += fit;
      plan.cost += (1 - fit) * (photos[i].star ? 1.65 : 1.) +
                   .10 * std::abs(1 - size) + .75 * qMax(0., .43 - size) +
                   (photos[i].star ? .18 * qMax(0., 1.4 - size) : 0);
    }
    if (priority == LayoutPriority::LeastCrop)
      plan.cost = n - plan.fit;
    if (priority == LayoutPriority::Favourites) {
      for (int i = 0; i < n; ++i)
        if (photos[i].star) {
          auto r = plan.boxes[i];
          plan.cost +=
              .9 * qMax(0., 1.8 - double(r.width()) * r.height() / targetArea);
        }
    }
    if (best.size() >= 6 && best.last().cost <= plan.cost)
      return;
    for (const auto &other : std::as_const(best))
      if (other.boxes == plan.boxes)
        return;
    auto it = std::upper_bound(
        best.begin(), best.end(), plan.cost,
        [](double cost, const Plan &p) { return cost < p.cost; });
    best.insert(it, plan);
    if (best.size() > 6)
      best.removeLast();
  };
  QRect area = page.adjusted(margin, margin, -margin, -margin);
  if (n == 1) {
    consider({{area}, "Border"});
    QSize size = QSize(qMax(1, qRound(10000 * photos.first().ratio)), 10000)
                     .scaled(area.size(), Qt::KeepAspectRatio);
    QRect fit(QPoint(), size);
    fit.moveCenter(area.center());
    consider({{fit}, "Natural"});
    consider({{page}, "Edge to edge", .04});
    consider(
        {{area.adjusted(margin, margin, -margin, -margin)}, "Gallery", .045});
    return best;
  }
  for (bool transpose : {false, true}) {
    int width = transpose ? area.height() : area.width(),
        height = transpose ? area.width() : area.height();
    double ratios[12];
    for (int i = 0; i < n; ++i)
      ratios[i] =
          qBound(.15, transpose ? 1 / photos[i].ratio : photos[i].ratio, 6.);
    for (int mask = 0; mask < (1 << (n - 1)); ++mask) {
      struct Strip {
        int start, count;
        double sum, ideal;
      };
      Strip strips[12];
      int count = 0, first = 0;
      double sum = 0, total = 0;
      for (int i = 0; i < n; ++i) {
        sum += ratios[i];
        if (i + 1 == n || mask & (1 << i)) {
          int length = i + 1 - first;
          if (length > 6 || count == 6)
            break;
          double ideal = (width - (length - 1) * gap) / sum;
          strips[count++] = {first, length, sum, ideal};
          total += ideal;
          first = i + 1;
          sum = 0;
        }
      }
      if (first != n)
        continue;
      Plan plan;
      plan.name = transpose ? "Columns" : "Rows";
      int usable = height - gap * (count - 1), top = 0;
      double used = 0;
      for (int s = 0; s < count; ++s) {
        auto row = strips[s];
        used += row.ideal;
        int bottom = qRound(usable * used / total);
        double run = 0;
        int left = 0;
        for (int j = 0; j < row.count; ++j) {
          run += ratios[row.start + j];
          int right = qRound((width - gap * (row.count - 1)) * run / row.sum);
          QRect r(left + j * gap, top + s * gap, right - left, bottom - top);
          if (transpose)
            r = {r.y(), r.x(), r.height(), r.width()};
          plan.boxes << r.translated(area.topLeft());
          left = right;
        }
        top = bottom;
      }
      consider(plan);
    }
  }
  return best;
}
} // namespace
QList<Suggestion> suggestions(const Book &book, int index,
                              const QStringList &add) {
  Spread source = book.sheets.at(index);
  require(!source.locked, "Unlock this spread to see layouts.");
  bool pair = book.span(index) > book.width;
  int limit = pair ? 24 : 12;
  require(source.frames.size() + add.size() <= limit,
          QString("Use up to %1 photos here.").arg(limit));
  for (const auto &id : add)
    source.frames << Frame{id};
  const int n = source.frames.size();
  require(n, "Select photos in the library or drag them onto the page.");
  QList<Photo> photos;
  for (const auto &f : std::as_const(source.frames)) {
    require(!source.blocked(f.layer) && !source.hidden(f.layer) && !f.pinned &&
                !f.layer.parent,
            "Unlock, show and ungroup photo frames to arrange them.");
    auto a = book.assets.constFind(f.asset);
    require(a != book.assets.cend() && !a->placeholder(),
            "Fill empty frames before using smart layouts.");
    photos << Photo{double(a->pixels.width()) / a->pixels.height(),
                    a->featured()};
  }
  int edge = qMin(book.width, book.height);
  int margin = qBound(edge / 40, book.margin, edge / 10), gap = edge / 65;
  int height = book.height;
  if (!source.title.isEmpty() || !source.subtitle.isEmpty())
    height -= book.height / 6;
  QList<Plan> plans;
  QRect page(0, 0, book.width, height);
  double targetArea = double(book.span(index)) * height / n;
  if (!pair || n == 1) {
    plans = pagePlans(page, photos, margin, gap, source.priority, targetArea);
    if (pair) {
      for (auto p : QList<Plan>(plans)) {
        p.boxes[0].translate(book.width, 0);
        p.name += " right";
        if (source.priority != LayoutPriority::LeastCrop)
          p.cost += .015;
        plans << p;
      }
    }
  } else {
    for (int left = std::max({1, n - 12, n / 2 - 2});
         left <= std::min({12, n - 1, (n + 1) / 2 + 2}); ++left) {
      auto a = pagePlans(page, photos.mid(0, left), margin, gap,
                         source.priority, targetArea);
      auto b = pagePlans(page.translated(book.width, 0), photos.mid(left),
                         margin, gap, source.priority, targetArea);
      for (auto &x : a)
        for (auto &y : b) {
          auto name = x.name == y.name ? x.name : QString("Mixed");
          double penalty = source.priority == LayoutPriority::LeastCrop
                               ? 0.
                               : .065 * std::abs(2 * left - n);
          plans << Plan{x.boxes + y.boxes,
                        name + QString("  %1 + %2").arg(left).arg(n - left),
                        x.cost + y.cost + penalty, x.fit + y.fit};
        }
    }
  }
  std::stable_sort(
      plans.begin(), plans.end(),
      [](const Plan &a, const Plan &b) { return a.cost < b.cost; });
  QList<Suggestion> result;
  for (const auto &plan : plans) {
    bool similar = false;
    for (const auto &prev : std::as_const(result)) {
      double delta = 0;
      for (int j = 0; j < n; ++j) {
        auto a = plan.boxes[j], b = prev.sheet.frames[j].rect;
        delta += 1 - double(a.intersected(b).width()) *
                         a.intersected(b).height() /
                         qMax(a.width() * double(a.height()),
                              b.width() * double(b.height()));
      }
      if (delta < .045 * n)
        similar = true;
    }
    if (similar && result.size() >= 3)
      continue;
    Spread next = source;
    next.layout = plan.name;
    for (int j = 0; j < n; ++j) {
      auto &f = next.frames[j];
      f.rect = plan.boxes[j];
      f.cell.reset();
      f.mask.clear();
      f.layer.angle = f.layer.shear = 0;
      const auto &asset = book.assets.constFind(f.asset).value();
      auto faces = cachedDetectFaces(f.asset, asset.proxy);
      if (!faces.isEmpty())
        positionFaces(f, asset.pixels, faces, pair ? book.width : 0);
    }
    result << Suggestion{next, plan.cost, qRound(100 * plan.fit / n)};
    if (result.size() == 5)
      break;
  }
  require(!result.empty(), "Try fewer photos or a larger page.");
  return result;
}
void reflowSheet(Book &book, int index) {
  auto &s = book.sheets[index];
  if (!s.reflow)
    return;
  if (s.frames.empty()) {
    s.layout.clear();
    return;
  }
  auto best = suggestions(book, index).first().sheet;
  book.sheets[index] = best;
}
