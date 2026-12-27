#pragma once
#include "album.h"

struct Suggestion {
  Spread sheet;
  double cost;
  int fit;
};
QList<Suggestion> suggestions(const Book &book, int sheet,
                              const QStringList &add = {});
void reflowSheet(Book &book, int sheet);
