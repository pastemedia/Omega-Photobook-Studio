#pragma once
#include "album.h"
// Bounded display decode. Leave the original and the library proxy untouched.
QImage photoDetail(const Asset &, int longEdge);
