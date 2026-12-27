#pragma once
#include "album.h"
struct PhotoSlot {
  int sheet, frame;
  QString asset;
};
struct FillPlan {
  QList<PhotoSlot> changes;
  int empty = 0, protectedCount = 0;
};
FillPlan planFill(const Book &, int sheet, QStringList candidates, bool bestFit,
                  bool unusedOnly = true);
void applyFill(Book &, const FillPlan &);
QList<int> placePhotos(Book &, int sheet, int target, QPoint point,
                       QStringList keys);
void swapFramePhotos(Spread &, int, int);
void swapAcross(Book &, int, int, Book &, int, int);
bool canMoveSpread(const Book &, int, int);
void moveSpread(Book &, int, int);
