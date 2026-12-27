#pragma once
#include "snapping.h"

QRect artworkBounds(const Spread &, const QSet<int> &);
Spread transformArtwork(const Spread &, const QSet<int> &, QRect target,
                        double degrees, QRect paper);
struct SharedChanges {
  std::optional<int> opacity;
  std::optional<double> angle, typeSize, stroke, zoom;
  std::optional<QColor> color;
  std::optional<QString> family;
};
Spread changeArtwork(const Spread &, const QSet<int> &, const SharedChanges &);

struct ArtworkClip {
  Spread source;
  QList<int> roots;
  QMap<QString, Asset> photos;
};
struct PasteResult {
  Spread sheet;
  QList<int> ids;
  bool reduced = false;
};
ArtworkClip copyArtwork(const Spread &, const QList<int> &);
PasteResult pasteArtwork(const ArtworkClip &, const Spread &, QRect paper,
                         bool inPlace);
std::optional<Spread> selectionDialog(QWidget *, const Book &, int,
                                      const QList<int> &);
