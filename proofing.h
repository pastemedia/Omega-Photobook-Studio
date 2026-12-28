#pragma once
#include "album.h"
#include <functional>

struct ReviewImportSummary {
  int matched = 0;
  int approved = 0;
  int changes = 0;
  int comments = 0;
};

void exportClientProofHtml(const Book &book, const QString &htmlPath,
                           const QString &albumTitle, int longEdge = 1600,
                           std::function<bool(int, int)> progress = {});

ReviewImportSummary importClientReviewJson(Book &book, const QString &jsonPath);
