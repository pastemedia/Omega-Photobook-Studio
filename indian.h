#pragma once
#include "workspace.h"
inline constexpr int firstIndianTheme = 5;
struct Chapter {
  QString name, subtitle;
  int left, right;
};
const QList<Chapter> &chapters();
struct CollectionSettings {
  int theme = firstIndianTheme, shape = 0, spacing = 16;
  QString names = "Aarav & Meera", date = "12 December 2026", font;
  QMap<int, QString> titles;
  QMap<int, int> variations;
  QSet<int> excluded;
  bool fill = false;
};
Book weddingCollection(const Book &source, const CollectionSettings &settings);
void weddingPaper(QPainter &p, int theme, int width, int height, bool pair,
                  bool medallion,bool edging=true);
void weddingPlaceholder(QPainter &p, int theme, QRect r);
std::optional<TemplateChoice> indianGallery(QWidget *, const Book &, int);
