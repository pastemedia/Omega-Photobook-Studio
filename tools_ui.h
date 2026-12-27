#pragma once
#include "album.h"
inline const QStringList units = {"mm", "cm", "in"};
inline double factor(int unit) {
  return unit == 2 ? 25400 : unit == 1 ? 10000 : 1000;
}
bool setupPage(QWidget *, Book &, bool);
bool layoutPicker(QWidget *, Book &, int, QStringList, int initial = 0,
                  int frame = -1);
bool properties(QWidget *, Book &, int, int, int, int);
QPixmap thumbnail(const Book &, int, QSize);
class QTextEdit;
QList<QTextLayout::FormatRange> inlineFormats(const QTextEdit &);
void loadText(QTextEdit &, const Element &);
std::optional<Spread> arrangeDialog(QWidget *, const Book &, int,
                                    const QList<int> &, int, QString);
