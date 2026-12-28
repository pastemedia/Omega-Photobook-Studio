#include "culling.h"
#include <array>
#include <bit>
#include <cmath>

QString eventFromPath(const QString &path) {
  // Only store the recognised category, never a parent path.
  static const QList<QPair<QString, QString>> terms = {
      {"pre wedding|prewedding|save the date", "Pre-wedding"},
      {"getting ready|makeup|bridal prep|preparation", "Getting ready"},
      {"mehndi|mehandi|mehendi|henna", "Mehendi"},
      {"haldi|turmeric", "Haldi"},
      {"sangeet|garba", "Sangeet"},
      {"engagement|ring ceremony|roka", "Engagement"},
      {"baraat|barat", "Baraat"},
      {"reception|after party", "Reception"},
      {"vidai|vidaai|bidaai", "Vidaai"},
      {"family|group|groups", "Family"},
      {"portraits|portrait|couple", "Portraits"},
      {"decor|details|venue", "Details"},
      {"dance|party", "Dancing"},
      {"pheras|phera", "Pheras"},
      {"nikah|nikaah", "Nikah"},
      {"anand karaj", "Anand Karaj"},
      {"ceremony|wedding|vows", "Ceremony"},
      {"birthday", "Birthday"},
      {"graduation", "Graduation"}};
  QFileInfo info(path);
  for (auto label : {info.completeBaseName(), info.path().section('/', -1)}) {
    QString tokens =
        " " + label.toLower().replace(QRegularExpression("[^a-z]+"), " ") + " ";
    for (const auto &rule : terms)
      for (const auto &term : rule.first.split('|'))
        if (tokens.contains(" " + term + " "))
          return rule.second;
  }
  return {};
}

// Read only the time tags of classic TIFF or JPEG EXIF. Offsets are relative
// to the TIFF header. Bound all reads to this segment, including nested IFDs.
QDateTime captureTime(const QByteArray &data) {
  QByteArrayView bytes(data);
  if (data.startsWith("\xff\xd8")) {
    qsizetype offset = 2;
    while (offset + 4 <= bytes.size() && uchar(bytes[offset]) == 255) {
      int marker = uchar(bytes[offset + 1]);
      if (marker == 0xda || marker == 0xd9)
        return {};
      int length = 256 * uchar(bytes[offset + 2]) + uchar(bytes[offset + 3]);
      if (length < 2 || offset + 2 + length > bytes.size())
        return {};
      if (marker == 0xe1 && length >= 16 &&
          bytes.sliced(offset + 4, 6) == QByteArrayView("Exif\0\0", 6)) {
        bytes = bytes.sliced(offset + 10, length - 8);
        break;
      }
      offset += 2 + length;
    }
  }
  if (bytes.size() < 8)
    return {};
  bool little = bytes.startsWith("II");
  if (!little && !bytes.startsWith("MM"))
    return {};
  auto read = [&](qint64 offset, int length) -> qint64 {
    if (offset < 0 || offset + length > bytes.size())
      return -1;
    qint64 result = 0;
    for (int i = 0; i < length; ++i)
      result =
          256 * result + uchar(bytes[offset + (little ? length - 1 - i : i)]);
    return result;
  };
  if (read(2, 2) != 42)
    return {};
  auto directory = read(4, 4);
  for (int depth = 0; depth < 2 && directory >= 8; ++depth) {
    auto count = read(directory, 2);
    if (count < 0 || count > 4096 || directory + 2 + count * 12 > bytes.size())
      return {};
    qint64 next = 0;
    for (int i = 0; i < count; ++i) {
      auto p = directory + 2 + 12 * i, tag = read(p, 2), value = read(p + 8, 4);
      if (tag == 0x8769)
        next = value;
      if (tag == 0x9003 && read(p + 2, 2) == 2 && read(p + 4, 4) == 20 &&
          value >= 8 && value + 20 <= bytes.size()) {
        auto date =
            QDateTime::fromString(QString::fromLatin1(bytes.sliced(value, 19)),
                                  "yyyy:MM:dd HH:mm:ss");
        if (date.isValid())
          return date;
      }
    }
    directory = next;
  }
  return {};
}
namespace {
struct Features {
  quint64 bits = 0;
  double ratio = 1;
  std::array<int, 3> rgb{};
  std::array<uchar, 32 * 32> sample{};
};
Features measure(const Asset &a, PhotoReview &r) {
  Features f;
  f.ratio = double(a.pixels.width()) / a.pixels.height();
  auto color =
      a.proxy.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
          .convertToFormat(QImage::Format_RGB32);
  for (int y = 0; y < 32; ++y)
    for (int x = 0; x < 32; ++x) {
      auto c = color.pixel(x, y);
      f.rgb[0] += qRed(c);
      f.rgb[1] += qGreen(c);
      f.rgb[2] += qBlue(c);
      f.sample[y * 32 + x] = qGray(c);
    }
  auto small =
      color.scaled(9, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 8; ++x)
      f.bits = (f.bits << 1) |
               (qGray(small.pixel(x, y)) > qGray(small.pixel(x + 1, y)) + 2);
  auto gray = a.proxy.convertToFormat(QImage::Format_Grayscale8);
  double lap = 0, grad = 0, sum = 0, sq = 0;
  int n = 0;
  for (int y = 1; y < gray.height() - 1; ++y) {
    auto row = gray.constScanLine(y), up = gray.constScanLine(y - 1),
         down = gray.constScanLine(y + 1);
    for (int x = 1; x < gray.width() - 1; ++x) {
      int v = row[x], diff = 4 * v - row[x - 1] - row[x + 1] - up[x] - down[x];
      lap += diff * diff;
      int dx = row[x + 1] - row[x - 1], dy = down[x] - up[x];
      grad += dx * dx + dy * dy;
      sum += v;
      sq += v * v;
      ++n;
    }
  }
  if (!n || qMin(gray.width(), gray.height()) < 32 ||
      sq / n - (sum / n) * (sum / n) < 64 || grad / n < 3) {
    r.lowDetail = true;
  } else {
    r.sharpness = std::sqrt(lap / n);
    r.soft = (r.sharpness < 8 && lap / grad < .18) ||
             (r.sharpness < 4.5 && lap / grad < .45);
  }
  return f;
}
bool similar(const Features &a, const Features &b) {
  if (std::abs(a.ratio / b.ratio - 1) > .025 ||
      std::popcount(a.bits ^ b.bits) > 9)
    return false;
  for (int k = 0; k < 3; ++k)
    if (std::abs(a.rgb[k] - b.rgb[k]) > 12 * 1024)
      return false;
  int total = 0;
  for (int i = 0; i < 1024; ++i) {
    total += std::abs(int(a.sample[i]) - int(b.sample[i]));
    if (total > 8 * 1024)
      return false;
  }
  return true;
}
} // namespace
QList<PhotoReview> reviewPhotos(const Book &book,
                                const std::function<bool(int, int)> &progress) {
  QList<PhotoReview> results;
  QSet<QString> used;
  for (const auto &s : book.sheets)
    for (const auto &f : s.frames)
      used << f.asset;
  QList<Features> features;
  QList<int> order;
  QList<QPair<QDateTime, int>> dated;
  int step = 0, total = book.order.size() * 2;
  for (const auto &id : book.order) {
    if (progress && !progress(step++, total))
      return {};
    const auto &a = book.assets.constFind(id).value();
    if (a.placeholder())
      continue;
    int i = results.size();
    PhotoReview r;
    r.id = id;
    r.protectedPhoto =
        a.featured() || used.contains(id) || a.pick == Pick::Keep;
    r.event = a.event.isEmpty() ? eventFromPath(a.name) : a.event;
    auto date = captureTime(a.loadBytes());
    if (date.isValid())
      dated.append({date, i});
    features << measure(a, r);
    order << i;
    results << r;
  }
  std::sort(dated.begin(), dated.end());
  QDateTime start, previous;
  for (auto [date, i] : dated) {
    if (!previous.isValid() || date.date() != previous.date() ||
        previous.secsTo(date) > 5400)
      start = date;
    if (results[i].event.isEmpty())
      results[i].event = start.toString("yyyy-MM-dd • HH:mm");
    previous = date;
  }
  auto quality = [&](int i) {
    const auto &r = results.at(i);
    const auto &a = book.assets.constFind(r.id).value();
    return std::tuple(!a.rejected(), !r.soft, r.protectedPhoto, a.stars,
                      r.sharpness,
                      qint64(a.pixels.width()) * a.pixels.height());
  };
  std::stable_sort(order.begin(), order.end(),
                   [&](int i, int j) { return quality(i) > quality(j); });
  // Link a match to a retained original, never to a chain of lookalikes.
  QList<int> leaders;
  for (int i : order) {
    if (progress && !progress(step++, total))
      return {};
    auto &r = results[i];
    const auto &a = book.assets.constFind(r.id).value();
    if (!r.lowDetail) {
      for (int j : std::as_const(leaders))
        if (similar(features.at(i), features.at(j))) {
          r.match = results.at(j).id;
          // If even the best shot is soft, leave that one for human review.
          if (results[j].soft && results[j].proposal == Pick::Reject)
            results[j].proposal = Pick::Unmarked;
          break;
        }
      if (r.match.isEmpty() && !a.rejected())
        leaders << i;
    }
    r.proposal = a.pick;
    if (a.pick == Pick::Unmarked) {
      if (r.protectedPhoto)
        r.proposal = Pick::Keep;
      else if (!r.match.isEmpty() || r.soft)
        r.proposal = Pick::Reject;
      else if (!r.lowDetail)
        r.proposal = Pick::Keep;
    }
  }
  return results;
}
void applyReview(Book &book, const QList<PhotoReview> &results) {
  for (const auto &r : results) {
    auto &a = book.assets[r.id];
    a.pick = r.proposal;
    a.soft = r.soft;
    a.duplicate = !r.match.isEmpty();
    a.event = r.event;
  }
}
