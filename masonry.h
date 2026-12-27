#pragma once
#include "creative.h"
QList<QRect> masonryGrid(QRect page, const QList<QSize> &photos, int columns,
                         int margin, int gap);
Spread photoLayout(const Book &, int sheet, int side, QList<Frame> input,
                   bool full, int columns, int margin, int gap,
                   GridStyle style = GridStyle::Masonry, int variant = 0,
                   const Mesh &mesh = {});
