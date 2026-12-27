#pragma once
#include "selection.h"

ArtworkClip captureArtwork(const Book &, int, const QList<int> &);
void importPhotosFromClip(Book &, const ArtworkClip &);
Book makeTemplate(Book);
void applyTemplate(Book &, int, const Book &, int);
struct TemplateChoice {
  Book design;
  int sheet = -1;
  QString name;
};
std::optional<TemplateChoice> templateGallery(QWidget *, QString, const Book &,
                                              int);
