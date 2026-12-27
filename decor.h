#pragma once
#include "album.h"
class QWidget;
enum class Art { Paper, Texture, Mask, Trim, Border, Motif };
QStringList designs(Art);
void drawDecor(QPainter &, QRectF, Art, Decoration, QPolygonF mask = {});
void decorate(Book &, int, Art, Decoration, const QList<int> &photos = {});
bool assetGallery(QWidget *, Book &, int, QList<int>);
