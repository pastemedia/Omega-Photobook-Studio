#pragma once
#include "album.h"

struct PhotoReview {
  QString id, match, event;
  bool soft = false, lowDetail = false, protectedPhoto = false;
  double sharpness = 0;
  Pick proposal = Pick::Unmarked;
};
QString eventFromPath(const QString &path);
QDateTime captureTime(const QByteArray &data);
QList<PhotoReview>
reviewPhotos(const Book &book,
             const std::function<bool(int, int)> &progress = {});
void applyReview(Book &book, const QList<PhotoReview> &results);
bool photoManager(QWidget *parent, Book &draft);
