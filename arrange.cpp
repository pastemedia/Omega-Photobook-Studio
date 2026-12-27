#include "album.h"

QRectF visualBounds(const Spread &s, int id) {
  if (id >= Spread::folderBase)
    return folderBounds(s, id);
  auto &l = s.layer(id);
  auto r = s.bounds(id);
  return rotation(r, l.angle, l.shear).mapRect(QRectF(r));
}

Spread arrangeLayers(const Spread &s, QList<int> ids, Arrangement a,
                     QRect paper) {
  require(!s.locked && !ids.empty(), "Select unlocked artwork in Layers.");
  require(!a.key || ids.contains(*a.key),
          "Choose a reference layer in the selection.");
  bool align = a.mode <= Arrange::End;
  require(align || !a.key, "Use a selection or page for distribution.");
  require(ids.size() >= (align
                             ? (a.area ? 1 : 2)
                             : (a.area || a.mode == Arrange::FixedGap ? 2 : 3)),
          align ? "Select another layer or choose a page."
                : "Select more layers to distribute.");
  struct Item {
    int id;
    double start, size;
  };
  QList<Item> items;
  QRectF extent;
  auto start = [&](QRectF r) { return a.vertical ? r.top() : r.left(); };
  auto length = [&](QRectF r) { return a.vertical ? r.height() : r.width(); };
  double total = 0;
  QSet<int> selected(ids.begin(), ids.end());
  for (int id : ids) {
    require(id && !s.hidden(s.layer(id)),
            "Exclude hidden layers and fixed template titles.");
    for (int p : s.ancestors(s.layer(id)))
      require(!selected.contains(p),
              "Select the folder or its contents separately.");
    auto r = visualBounds(s, id);
    require(r.isValid(), "Empty folders cannot be arranged.");
    items.append({id, start(r), length(r)});
    extent |= r;
    total += length(r);
  }
  auto area = a.key ? visualBounds(s, *a.key) : a.area.value_or(extent);
  double left = start(area), span = length(area);
  double fraction = a.mode == Arrange::Start || a.mode == Arrange::Starts ? 0
                    : a.mode == Arrange::End || a.mode == Arrange::Ends   ? 1
                                                                          : .5;
  auto point = [&](Item i) { return i.start + i.size * fraction; };
  std::stable_sort(items.begin(), items.end(),
                   [&](Item x, Item y) { return point(x) < point(y); });
  double intervals = items.size() - 1;
  double first = point(items.first()), last = point(items.last());
  if (a.area) {
    first = left + items.first().size * fraction;
    last = left + span - items.last().size * (1 - fraction);
  }
  double gap = a.gap;
  if (a.mode == Arrange::Gaps) {
    gap = (span - total) / intervals;
    require(gap >= -.001, "Insufficient space for equal gaps. Choose a wider "
                          "area or reduce object sizes.");
  }
  if (a.mode == Arrange::FixedGap && !a.area)
    left = items.first().start;
  QMap<int, QPoint> offsets;
  for (int n = 0; n < items.size(); ++n) {
    auto item = items[n];
    double shift = 0;
    if (align)
      shift = left + span * fraction - point(item);
    else if (a.mode == Arrange::Gaps || a.mode == Arrange::FixedGap) {
      shift = left - item.start;
      left += item.size + gap;
    } else
      shift = first + (last - first) * n / intervals - point(item);
    if (a.area) {
      require(item.start + shift >= start(area) - 1 &&
                  item.start + shift + item.size <= start(area) + span + 1,
              "The arrangement exceeds the reference area.");
    }
    offsets[item.id] =
        a.vertical ? QPoint(0, qRound(shift)) : QPoint(qRound(shift), 0);
  }
  Spread out = s;
  for (int id : s.stack()) {
    int owner = id;
    for (int p : s.ancestors(s.layer(id)))
      if (offsets.contains(p))
        owner = p;
    auto delta = offsets.value(owner);
    if (delta.isNull())
      continue;
    require(id && !s.fixed(id), "Unlock moving layers and unpin photos first.");
    auto r = s.bounds(id).translated(delta);
    require(paper.contains(r), "Keep all frames on the spread.");
    if (id > 0)
      out.frames[id - 1].rect = r;
    else
      out.elements[-id - 1].rect = r;
  }
  return out;
}
