#pragma once
#include "album.h"

enum class GridStyle {
  Masonry,
  Slices,
  Polygonal,
  Asymmetric,
  Diagonal,
  Circles,
  Honeycomb,
  Diamonds,
  Hearts,
  Custom
};
inline const QStringList gridNames = {
    "Masonry",         "Circle slices", "Polygonal", "Asymmetric",
    "Diagonal panels", "Round tiles",   "Honeycomb", "Diamonds",
    "Hearts",          "Custom"};
struct Tile {
  QRect rect;
  QPolygonF mask;
  std::optional<GridCell> cell;
};
QList<Tile> creativeGrid(QRect page, int count, GridStyle style, int margin,
                         int gap, int variation);
using Mesh = QList<QPolygonF>;
Mesh gridMesh(QSize size, int n, int variation);
QList<Tile> customTiles(QRect page, const Mesh &mesh, int margin, int gap,
                        int variant);
