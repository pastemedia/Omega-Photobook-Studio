#include "album.h"
#include "production.h"
#include <array>
#include <bit>
#include <cmath>
const QList<WeddingTheme> &themes() {
  static const QList<WeddingTheme> palettes = {
      {"Classic", "#fcfaf5", "#253d39", "#997453", "Georgia"},
      {"Ivory & brass", "#fbf6ed", "#3b3027", "#a27840", "Georgia"},
      {"Midnight garden", "#152d2a", "#fff6dc", "#d9b778", "Palatino Linotype"},
      {"Rose silk", "#f5e7e4", "#522e3a", "#ad6774", "Georgia"},
      {"Silver halide", "#f6f6f3", "#181a1c", "#62686b", "Segoe UI Light"},
      {"Jaipur Palace", "#581e31", "#fff3d6", "#e7bc77", "Georgia"},
      {"Kerala Kasavu", "#fff9e9", "#244c3f", "#a47b29", "Palatino Linotype"},
      {"Mehendi Garden", "#123f35", "#fbf2ce", "#c7b969", "Georgia"},
      {"Marigold", "#fff0cc", "#773222", "#be5719", "Cambria"},
      {"Indigo Jali", "#132844", "#f2e9d8", "#8bcfc8", "Palatino Linotype"},
      {"Manipuri Weave", "#391d39", "#fff3e9", "#ea927f", "Cambria"}};
  return palettes;
}
// All cuts use integer micrometres. Panels on either side of a fold are
// constructed independently so a gutter cannot be lost to rounding.
QList<WeddingLayout> weddingLayouts(int w, int h, int count, bool cover,
                                    bool panorama, bool title) {
  const int m = qMin(cover ? w : w / 2, h) / 18, g = m / 2;
  QRect live(m, m, w - 2 * m, h - 2 * m - (title ? h / 6 : 0));
  auto inset = [](QRect r, int x, int y) {
    return r.adjusted(r.width() * x / 100, r.height() * y / 100,
                      -r.width() * x / 100, -r.height() * y / 100);
  };
  auto cuts = [&](QRect r, int cols, int rows) {
    QList<QRect> boxes;
    for (int j = 0; j < rows; j++)
      for (int i = 0; i < cols; i++) {
        int x = (r.width() + g) * i / cols, y = (r.height() + g) * j / rows;
        boxes << QRect(r.x() + x, r.y() + y,
                       (r.width() + g) * (i + 1) / cols - x - g,
                       (r.height() + g) * (j + 1) / rows - y - g);
      }
    return boxes;
  };
  QList<WeddingLayout> all;
  auto add = [&](QString name, QList<QRect> boxes) {
    if (boxes.size() == count)
      all.append(WeddingLayout{name, boxes});
  };
  if (cover) {
    add("Garden arch", {inset(live, 17, 5)});
    add("Heirloom", {inset(live, 5, 5)});
    add("Cameo", {inset(live, 18, 6)});
    add("Portrait mount", {inset(live, 10, 2)});
    add("Silk border", {live});
    add("Edge to edge", {{0, 0, w, title ? h - h / 6 : h}});
    add("Two hearts", cuts(live, 2, 1));
    add("Double exposure", cuts(live, 1, 2));
    add("Keepsakes", cuts(live, 3, 1));
    add("Four seasons", cuts(live, 2, 2));
    return all;
  }
  auto halves = cuts(live, 2, 1);
  QRect l = halves[0], r = halves[1];
  add("Dedication", {inset(r, 6, 3)});
  add("Prelude", {inset(l, 6, 3)});
  if (panorama) {
    add("Horizon", {{0, 0, w, title ? h - h / 6 : h}});
    add("Cinema", {inset(live, 0, 14)});
    add("Ribbon", cuts(inset(live, 0, 9), 3, 1));
    add("Procession", cuts(live, 1, 2));
  }
  add("Twin portraits", {inset(l, 10, 0), inset(r, 10, 0)});
  add("Together", {l, r});
  add("Counterpoint", {l, inset(r, 15, 18)});
  add("Answer", {inset(l, 15, 18), r});
  add("Landscape pair", {inset(l, 0, 16), inset(r, 0, 16)});
  add("First look", QList<QRect>{l} + cuts(r, 1, 2));
  add("Vows", cuts(l, 1, 2) + QList<QRect>{r});
  add("Attendants", QList<QRect>{inset(l, 5, 8)} + cuts(inset(r, 0, 9), 2, 1));
  add("Portrait trio",
      cuts(inset(l, 0, 9), 2, 1) + QList<QRect>{inset(r, 5, 8)});
  add("Ceremony", cuts(l, 1, 2) + cuts(r, 1, 2));
  add("Colonnade", cuts(inset(l, 0, 14), 2, 1) + cuts(inset(r, 0, 14), 2, 1));
  add("Portraits & details", cuts(l, 2, 1) + cuts(r, 1, 2));
  add("Details & portraits", cuts(l, 1, 2) + cuts(r, 2, 1));
  add("Ring exchange", QList<QRect>{l} + cuts(r, 2, 2));
  add("Bouquet", cuts(l, 2, 2) + QList<QRect>{r});
  add("Family table", cuts(l, 1, 2) + cuts(r, 2, 2));
  add("Last dance", cuts(l, 2, 2) + cuts(r, 1, 2));
  add("Contact sheet", cuts(l, 1, 3) + cuts(r, 1, 3));
  return all;
}
namespace {
struct Choice {
  double cost = 0;
  WeddingLayout layout;
  QList<int> assignment;
};
// Minimum cost bijection, one photo per slot. At most 64 subset states.
Choice match(const Book &book, const QStringList &ids,
             const WeddingLayout &layout, bool protectFaces, int fold) {
  int n = ids.size(), end = (1 << n) - 1;
  std::array<double, 64> cost;
  cost.fill(1e9);
  cost[0] = 0;
  std::array<int, 64> last{};
  double penalties[6][6]{};
  auto area = [](QRect r) { return double(r.width()) * r.height(); };
  double largest = 0;
  for (auto r : layout.boxes)
    largest = qMax(largest, area(r));
  for (int j = 0; j < n; j++) {
    auto &photo = book.assets.constFind(ids[j]).value();
    auto sz = photo.pixels;
    QList<QRectF> faces =
        protectFaces ? cachedDetectFaces(ids[j], photo.proxy) : QList<QRectF>{};
    for (int i = 0; i < n; i++) {
      auto r = layout.boxes[i];
      double fit = double(sz.width()) / sz.height() * r.height() / r.width();
      double loss = 1 - qMin(fit, 1 / fit);
      double ppi = 25400. * qMin(double(sz.width()) / r.width(),
                                 double(sz.height()) / r.height());
      double foldPenalty = 0;
      if (protectFaces && !faces.isEmpty() && fold > 0 && r.left() < fold &&
          r.right() >= fold) {
        Frame probe{ids[j], r};
        if (!positionFaces(probe, sz, faces, fold))
          foldPenalty = 2.5;
      }
      penalties[i][j] = loss * loss * 2 + .025 * qAbs(i - j) +
                        .4 * qMax(0., 1 - ppi / 250) + foldPenalty +
                        (photo.featured() ? 1.2 * (1 - area(r) / largest) : 0);
    }
  }
  for (unsigned mask = 0; mask < unsigned(end); mask++) {
    int i = std::popcount(mask);
    for (int j = 0; j < n; j++)
      if (!(mask & (1 << j))) {
        int next = mask | (1 << j);
        double value = cost[mask] + penalties[i][j];
        if (value < cost[next]) {
          cost[next] = value;
          last[next] = j;
        }
      }
  }
  Choice result{cost[end], layout, {}};
  for (int mask = end; mask; mask ^= 1 << last[mask])
    result.assignment.prepend(last[mask]);
  return result;
}
void apply(const Book &book, Spread &sheet, const Choice &best,
           const QList<Frame> &frames, int theme, bool protectFaces, int fold) {
  sheet.frames.clear();
  sheet.theme = theme;
  sheet.layout = best.layout.name;
  sheet.reflow = false;
  for (int i = 0; i < best.assignment.size(); i++) {
    Frame f = frames[best.assignment[i]];
    f.mask.clear();
    f.cell.reset();
    f.rect = best.layout.boxes[i];
    if (protectFaces && !f.pinned && book.assets.contains(f.asset)) {
      const auto &asset = book.assets.constFind(f.asset).value();
      auto faces = cachedDetectFaces(f.asset, asset.proxy);
      if (!faces.isEmpty())
        positionFaces(f, asset.pixels, faces, fold);
    }
    sheet.frames << f;
  }
}
bool protectedSheet(const Spread &s) {
  return s.locked || !s.folders.isEmpty() ||
         std::any_of(s.frames.cbegin(), s.frames.cend(),
                     [](const Frame &f) { return f.pinned || f.layer.locked; });
}
} // namespace
QList<Spread> Book::alternatives(int index, const WeddingOptions &o) const {
  const auto &s = sheets.at(index);
  require(!protectedSheet(s), "Unlock this sheet and unpin its frames first.");
  require(o.theme > 0 && o.theme < themes().size(),
          "Select a wedding collection");
  QStringList ids;
  for (auto &f : s.frames)
    ids << f.asset;
  const int fold = span(index) > width ? width : 0;
  QList<Choice> ranked;
  for (auto layout :
       weddingLayouts(span(index), height, ids.size(), span(index) == width,
                      o.panorama, !s.title.isEmpty() || !s.subtitle.isEmpty()))
    ranked << match(*this, ids, layout, o.protectFaces, fold);
  std::stable_sort(ranked.begin(), ranked.end(),
                   [](auto &a, auto &b) { return a.cost < b.cost; });
  QList<Spread> result;
  for (auto &choice : ranked) {
    Spread next = s;
    apply(*this, next, choice, s.frames, o.theme, o.protectFaces, fold);
    result << next;
  }
  require(!result.empty(), "Select 1–4 photos on a cover or 1–6 on a spread.");
  return result;
}
Book Book::wedding(const WeddingOptions &o) const {
  require(o.theme >= 1 && o.theme < themes().size() && o.density >= 2 &&
              o.density <= 5 && o.seed >= 0,
          "Invalid wedding options");
  QSet<QString> used;
  QList<int> available;
  for (int i = 0; i < sheets.size(); i++) {
    const auto &s = sheets[i];
    bool keep = !s.lines.empty() || s.heading.locked || !s.elements.empty() ||
                i == 0 || i == sheets.size() - 1 || protectedSheet(s) ||
                !s.title.isEmpty() || !s.subtitle.isEmpty() ||
                (o.unusedOnly && !s.frames.empty());
    for (auto &f : s.frames)
      keep |= assets.constFind(f.asset)->rejected() || f.layer.angle != 0 ||
              f.layer.hidden || !f.layer.name.isEmpty() || f.layer.z != 0 ||
              f.fade.mode != 0 || f.fade.start != 100 || !f.caption.isEmpty() ||
              f.zoom != 1 || f.x != .5 || f.y != .5;
    if (keep) {
      for (auto &f : s.frames)
        used.insert(f.asset);
    } else
      available << i;
  }
  QStringList events;
  QMap<QString, QStringList> groups;
  for (auto &id : order)
    if (!used.contains(id) && !assets.constFind(id)->rejected() &&
        !assets.constFind(id)->placeholder()) {
      auto name = assets.constFind(id)->event;
      if (!groups.contains(name))
        events << name;
      groups[name] << id;
    }
  require(!events.empty(),
          "No unused or replaceable photos. Add photos or change scope.");
  std::array<QList<WeddingLayout>, 7> catalog;
  for (int n = 1; n <= 6; n++)
    catalog[n] = weddingLayouts(2 * width, height, n, false, o.panorama, false);
  QList<Spread> draft;
  for (auto &event : events) {
    auto ids = groups[event];
    if (o.byName)
      std::stable_sort(ids.begin(), ids.end(), [&](auto &a, auto &b) {
        return assets.constFind(a)->name.compare(assets.constFind(b)->name,
                                                 Qt::CaseInsensitive) < 0;
      });
    // Segment each chapter globally. Track the previous winning motif to
    // discourage repetition and prefer opening portraits for starred images.
    struct Step {
      double cost = 1e12;
      int from = -1;
      Choice choice;
    };
    QList<Step> dp(ids.size() + 1);
    dp[0].cost = 0;
    for (int pos = 0; pos < ids.size(); pos++) {
      for (int n = 1; n <= 6 && pos + n <= ids.size(); n++) {
        auto group = ids.mid(pos, n);
        const auto &layouts = catalog[n];
        for (int k = 0; k < layouts.size(); k++) {
          auto &layout =
              layouts[(k + o.seed % layouts.size() + pos) % layouts.size()];
          auto pick = match(*this, group, layout, o.protectFaces, width);
          double cost =
              dp[pos].cost + pick.cost + .24 * std::pow(n - o.density, 2) + .14;
          if (o.seed > 0) {
            // Reproducible variation with a bounded effect on crop quality.
            quint32 mix =
                quint32(o.seed) * 2654435761u + quint32(pos) * 2246822519u;
            for (auto ch : layout.name)
              mix = (mix ^ ch.unicode()) * 16777619u;
            cost += .16 * (mix % 1000) / 1000.;
          }
          if (dp[pos].choice.layout.name == layout.name)
            cost += .32;
          if (n == 1 && assets.constFind(group[0])->featured())
            cost -= .65;
          if (n == 1 && !o.panorama && ids.size() > 1)
            cost += .35;
          if (cost < dp[pos + n].cost)
            dp[pos + n] = {cost, pos, pick};
        }
      }
    }
    QList<Spread> chapter;
    for (int end = ids.size(); end > 0; end = dp[end].from) {
      auto &step = dp[end];
      QList<Frame> frames;
      for (int j = step.from; j < end; j++)
        frames << Frame{ids[j]};
      Spread s;
      apply(*this, s, step.choice, frames, o.theme, o.protectFaces, width);
      chapter.prepend(s);
    }
    draft += chapter;
  }
  Book result = *this;
  int k = 0;
  require(sheets.size() - available.size() + draft.size() <= 1002,
          "Draft exceeds 1,000 spreads. Increase density.");
  for (int i : available) {
    if (k == draft.size())
      break;
    draft[k].id = sheets[i].id;
    result.sheets[i] = draft[k++];
  }
  // Preserve intentional blank spreads, remove surplus rebuilt sheets.
  for (int j = available.size() - 1; j >= k; j--)
    if (!sheets[available[j]].frames.empty())
      result.sheets.removeAt(available[j]);
  while (k < draft.size())
    result.sheets.insert(result.sheets.size() - 1, draft[k++]);
  result.check();
  return result;
}
