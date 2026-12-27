#include "selection.h"

QRect artworkBounds(const Spread &s, const QSet<int> &leaves) {
  QRectF bounds;
  for (int k : leaves)
    if (k)
      bounds |= visualBounds(s, k);
  return bounds.toAlignedRect();
}

Spread changeArtwork(const Spread &s, const QSet<int> &leaves,
                     const SharedChanges &changes) {
  auto out = s;
  for (int k : leaves) {
    require(k && !s.fixed(k),
            "Unlock selected artwork and exclude fixed titles.");
    if (changes.angle)
      out.layer(k).angle = *changes.angle;
    if (changes.opacity) {
      auto &fade = k > 0 ? out.frames[k - 1].fade : out.elements[-k - 1].fade;
      fade = {0, *changes.opacity, 0};
    }
    if (k > 0) {
      if (changes.zoom)
        out.frames[k - 1].zoom = *changes.zoom;
      continue;
    }
    auto &e = out.elements[-k - 1];
    if (changes.color)
      e.color = *changes.color;
    if (e.type < 3) {
      if (changes.typeSize)
        e.points = *changes.typeSize;
      if (changes.family)
        e.font.family = *changes.family;
    }
    if (e.type == 7 && changes.stroke)
      e.points = *changes.stroke;
  }
  return out;
}

ArtworkClip copyArtwork(const Spread &s, const QList<int> &ids) {
  auto leaves = selectionLeaves(s, ids);
  require(!leaves.empty() && !leaves.contains(0),
          "Select artwork without the fixed template title.");
  ArtworkClip clip{s, {}};
  QSet<int> selected(ids.begin(), ids.end());
  for (int id : s.stack(true)) {
    if (!selected.contains(id))
      continue;
    bool nested = false;
    for (int parent : s.ancestors(s.layer(id)))
      nested |= selected.contains(parent);
    if (!nested)
      clip.roots << id;
  }
  return clip;
}

PasteResult pasteArtwork(const ArtworkClip &clip, const Spread &destination,
                         QRect paper, bool inPlace) {
  require(!destination.locked, "Unlock the destination spread first.");
  require(!clip.roots.empty(), "Copy artwork first.");
  const auto &src = clip.source;
  PasteResult result{destination, {}};
  auto &s = result.sheet;
  auto order = src.stack(true);
  QMap<int, int> folders;
  QSet<int> roots(clip.roots.begin(), clip.roots.end());
  // Parents follow their children in paint order. Allocate parent IDs first.
  int fresh = Spread::folderBase;
  for (auto it = order.crbegin(); it != order.crend(); ++it) {
    int k = *it;
    if (k < Spread::folderBase ||
        (!roots.contains(k) && !folders.contains(src.layer(k).parent)))
      continue;
    while (s.folders.contains(fresh))
      ++fresh;
    folders.insert(k, fresh);
    Layer l = src.layer(k);
    l.parent = folders.value(l.parent);
    s.folders.insert(fresh++, l);
  }
  int z = 0;
  for (int k : destination.stack(true))
    if (!destination.layer(k).parent)
      s.layer(k).z = z++;
  QSet<int> leaves;
  QMap<int, int> childOrder;
  QRect bounds;
  for (int k : order) {
    if (!roots.contains(k) && !folders.contains(src.layer(k).parent))
      continue;
    require(k != 0, "Template titles cannot be pasted.");
    int id = folders.value(k);
    if (!id) {
      if (k > 0) {
        Frame frame = src.frames.at(k - 1);
        frame.id = uid();
        s.frames.append(frame);
        id = int(s.frames.size());
      } else {
        s.elements.append(src.elements.at(-k - 1));
        id = -int(s.elements.size());
      }
      s.layer(id).parent = folders.value(src.layer(k).parent);
      leaves.insert(id);
      bounds |= s.bounds(id);
    }
    if (roots.contains(k)) {
      s.layer(id).z = z++;
      result.ids << id;
    } else
      s.layer(id).z = childOrder[s.layer(id).parent]++;
  }
  require(bounds.isValid(), "Select artwork to paste.");
  // Fit wide spreads onto covers without changing the source. Include both
  // the stored frames and the visible corners of rotated artwork.
  auto envelope = bounds | artworkBounds(s, leaves);
  if (!inPlace && (envelope.width() > paper.width() ||
                   envelope.height() > paper.height())) {
    double scale = qMin(double(paper.width() - 2) / envelope.width(),
                        double(paper.height() - 2) / envelope.height());
    auto original = artworkBounds(s, leaves);
    QRect target(QPoint(), original.size() * scale);
    target.moveCenter(paper.center() +
                      ((original.center() - envelope.center()) * scale));
    Spread unlocked = s;
    for (int id : folders)
      unlocked.layer(id).locked = false;
    for (int id : leaves) {
      unlocked.layer(id).locked = false;
      if (id > 0)
        unlocked.frames[id - 1].pinned = false;
    }
    auto fitted = transformArtwork(unlocked, leaves, target, 0, paper);
    for (int id : leaves) {
      fitted.layer(id).locked = s.layer(id).locked;
      if (id > 0)
        fitted.frames[id - 1].pinned = s.frames[id - 1].pinned;
    }
    fitted.folders = s.folders;
    s = fitted;
    result.reduced = true;
  } else {
    if (inPlace)
      require(paper.contains(bounds),
              "Use Paste to fit this artwork to the destination.");
    QPoint shift;
    if (!inPlace) {
      int offset = src.id == destination.id ? 5000 : 0;
      shift = {
          qBound(-envelope.left(), offset, paper.right() - envelope.right()),
          qBound(-envelope.top(), offset, paper.bottom() - envelope.bottom())};
    }
    for (int id : leaves) {
      if (id > 0)
        s.frames[id - 1].rect.translate(shift);
      else
        s.elements[-1 - id].rect.translate(shift);
    }
  }
  return result;
}
