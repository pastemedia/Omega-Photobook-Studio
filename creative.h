#pragma once
#include "album.h"

enum class GridStyle {
  Masonry,
  Slices,
  Polygonal,
  Asymmetric,
  Diagonal,
  Circles
};
inline const QStringList gridNames = {"Masonry",         "Circle slices",
                                      "Polygonal",       "Asymmetric",
                                      "Diagonal panels", "Round tiles"};
struct Tile {
  QRect rect;
  QPolygonF mask;
};
QList<Tile> creativeGrid(QRect page, int count, GridStyle style, int margin,
                         int gap, int variation);
