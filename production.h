#pragma once
#include "album.h"
#include <functional>
QList<QRectF> detectFaces(const QImage &);
QList<QRectF> cachedDetectFaces(const QString &key, const QImage &proxy);
bool faceCrossesFold(const Frame &, QSize pixels, const QList<QRectF> &faces,
                     int fold);
bool positionFaces(Frame &, QSize, const QList<QRectF> &, int fold);
QString defaultCmykProfile();
QImage softProofImage(const QImage &rgb, const QString &iccPath,
                      bool gamutWarning, QString *profileDesc = nullptr);
struct Binding {
  enum Kind { Perfect, Case, Layflat, Saddle };
  Kind kind = Perfect;
  int caliper = 0, block = 0, board = 0, hinge = 0, wrap = 0, bleed = 3000,
      adjust = 0;
  QString spineTitle;
  bool vectorText = true, kOnlyBlack = true, pdfX4 = true;
  int spine(const Book &) const;
  int coverWidth(const Book &) const;
  QJsonObject report(const Book &) const;
};
void exportPress(const Book &, const Binding &, QString icc, QString dir,
                 std::function<bool(int, int)> progress = {});
void pressDialog(QWidget *, const Book &);
