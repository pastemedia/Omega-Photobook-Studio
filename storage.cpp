#include "album.h"
#include <zip.h>
namespace {
QJsonArray alpha(Fade f) { return {f.mode, f.start, f.end}; }
Fade fade(QJsonValue v) {
  auto a = v.toArray();
  require(a.size() == 3, "Invalid opacity");
  Fade f{a[0].toInt(-1), a[1].toInt(-1), a[2].toInt(-1)};
  require(f.mode >= 0 && f.mode <= 3 && f.start >= 0 && f.start <= 100 &&
              f.end >= 0 && f.end <= 100,
          "Invalid opacity");
  return f;
}
constexpr qint64 limit = 1024LL * 1024 * 1024;
using Zip = std::unique_ptr<zip_t, decltype(&zip_discard)>;
QString assetPath(QString key) { return "assets/original/" + key; }
void put(zip_t *z, QString name, const QByteArray &bytes) {
  auto src = zip_source_buffer(z, bytes.constData(), bytes.size(), 0);
  require(src, "Cannot prepare archive");
  auto idx = zip_file_add(z, name.toUtf8(), src, ZIP_FL_ENC_UTF_8);
  if (idx < 0) {
    zip_source_free(src);
    throw std::runtime_error("Archive entry failed");
  }
  zip_set_file_compression(z, idx, ZIP_CM_STORE, 0);
}
} // namespace
void Book::save(QString path) const {
  check();
  QJsonArray pages, library;
  for (auto &s : sheets) {
    QJsonArray frames, items;
    for (auto &e : s.elements)
      items.append(
          QJsonObject{{"type", e.type},
                      {"rect", QJsonArray{e.rect.x(), e.rect.y(),
                                          e.rect.width(), e.rect.height()}},
                      {"text", e.text},
                      {"color", e.color.name()},
                      {"points", e.points},
                      {"fade", alpha(e.fade)}});
    for (auto &f : s.frames)
      frames.append(
          QJsonObject{{"id", f.id},
                      {"asset", f.asset},
                      {"rect", QJsonArray{f.rect.x(), f.rect.y(),
                                          f.rect.width(), f.rect.height()}},
                      {"x", f.x},
                      {"y", f.y},
                      {"zoom", f.zoom},
                      {"caption", f.caption},
                      {"fade", alpha(f.fade)},
                      {"pinned", f.pinned}});
    pages.append(QJsonObject{{"id", s.id},
                             {"title", s.title},
                             {"layout", s.layout},
                             {"elements", items},
                             {"titleFade", alpha(s.titleFade)},
                             {"theme", s.theme},
                             {"subtitle", s.subtitle},
                             {"locked", s.locked},
                             {"frames", frames}});
  }
  qint64 total = 0;
  for (auto &key : order) {
    const auto &a = assets.constFind(key).value();
    total += a.bytes.size();
    library.append(QJsonObject{{"id", key},
                               {"name", a.name},
                               {"favorite", a.favorite},
                               {"event", a.event}});
  }
  auto json =
      QJsonDocument(QJsonObject{{"version", 3},
                                {"view", QJsonArray{unit, spacing, margin, grid,
                                                    guides, snap}},
                                {"widthUm", width},
                                {"heightUm", height},
                                {"library", library},
                                {"sheets", pages}})
          .toJson(QJsonDocument::Compact);
  require(json.size() <= 16 * 1024 * 1024 && total + json.size() <= limit &&
              order.size() <= 10000 && sheets.size() <= 1002,
          "Portable project limit exceeded");
  QTemporaryDir tmp;
  require(tmp.isValid(), "Cannot create temporary directory");
  QString file = tmp.filePath("book.zip");
  Zip z(zip_open(file.toUtf8(), ZIP_CREATE | ZIP_EXCL, nullptr), zip_discard);
  require(bool(z), "Cannot create archive");
  put(z.get(), "manifest.json", json);
  for (auto it = assets.cbegin(); it != assets.cend(); ++it)
    put(z.get(), assetPath(it.key()), it->bytes);
  require(zip_close(z.get()) == 0, "Cannot finish archive");
  z.release();
  QFile src(file);
  QSaveFile out(path);
  require(src.open(QIODevice::ReadOnly) && out.open(QIODevice::WriteOnly),
          "Cannot open destination");
  while (!src.atEnd()) {
    auto buf = src.read(1024 * 1024);
    require(!buf.isEmpty() && out.write(buf) == buf.size(), "Save failed");
  }
  require(out.commit(), "Cannot replace project");
}
Book Book::open(QString path) {
  Zip z(zip_open(path.toUtf8(), ZIP_RDONLY | ZIP_CHECKCONS, nullptr),
        zip_discard);
  require(bool(z), "Invalid archive");
  auto n = zip_get_num_entries(z.get(), 0);
  require(n > 0 && n <= 10001, "Invalid entry count");
  QSet<QString> names;
  quint64 total = 0;
  for (int i = 0; i < n; i++) {
    zip_stat_t st;
    require(zip_stat_index(z.get(), i, 0, &st) == 0 &&
                st.size <= 128 * 1024 * 1024 && st.encryption_method == 0,
            "Invalid entry");
    QString name = QString::fromUtf8(st.name);
    total += st.size;
    require(!names.contains(name) && total <= limit &&
                (name == "manifest.json" ||
                 QRegularExpression("^assets/original/[0-9a-f]{64}$")
                     .match(name)
                     .hasMatch()),
            "Unexpected archive contents");
    names.insert(name);
  }
  auto get = [&](QString name) {
    zip_stat_t st;
    require(names.remove(name) &&
                zip_stat(z.get(), name.toUtf8(), 0, &st) == 0 &&
                (name != "manifest.json" || st.size <= 16 * 1024 * 1024),
            "Missing or oversized entry");
    QByteArray bytes(st.size, Qt::Uninitialized);
    auto f = zip_fopen(z.get(), name.toUtf8(), 0);
    require(f, "Cannot read archive");
    auto count = zip_fread(f, bytes.data(), bytes.size());
    auto status = zip_fclose(f);
    require(count == bytes.size() && status == 0, "Damaged entry");
    return bytes;
  };
  auto obj = QJsonDocument::fromJson(get("manifest.json")).object();
  Book b;
  b.sheets.clear();
  b.width = obj["widthUm"].toInt();
  b.height = obj["heightUm"].toInt();
  int version = obj["version"].toInt();
  require((version >= 1 && version <= 3) && b.width >= 50000 &&
              b.width <= 600000 && b.height >= 50000 && b.height <= 600000 &&
              obj["library"].isArray(),
          "Unsupported book");
  if (version == 3) {
    auto a = obj["view"].toArray();
    require(a.size() == 6, "Invalid view");
    b.unit = a[0].toInt(-1);
    b.spacing = a[1].toInt();
    b.margin = a[2].toInt(-1);
    require(b.unit >= 0 && b.unit <= 2 && b.spacing >= 1000 &&
                b.spacing <= 600000 && b.margin >= 0 &&
                b.margin * 1LL * 2 < qMin(b.width, b.height),
            "Invalid guides");
    b.grid = a[3].toBool();
    b.guides = a[4].toBool();
    b.snap = a[5].toBool();
  }
  for (auto item : obj["library"].toArray()) {
    auto a = item.toObject();
    auto key = a["id"].toString();
    require(b.add(a["name"].toString(), get(assetPath(key))) == key,
            "Asset hash mismatch");
    if (version >= 2) {
      require(a["favorite"].isBool() && a["event"].isString(),
              "Invalid photo tags");
      b.assets[key].favorite = a["favorite"].toBool();
      b.assets[key].event = a["event"].toString();
    }
  }
  QSet<QString> ids;
  auto id = [&](QJsonObject o) {
    auto key = o["id"].toString();
    require(omega::uuid_from_string(key.toStdString()).has_value() &&
                !ids.contains(key),
            "Invalid ID");
    ids.insert(key);
    return key;
  };
  for (auto item : obj["sheets"].toArray()) {
    auto o = item.toObject();
    require(o["frames"].isArray() && o["locked"].isBool() &&
                o["title"].isString(),
            "Invalid sheet");
    Spread s{o["title"].toString(), {}, o["locked"].toBool(), id(o)};
    if (version >= 2) {
      s.theme = o["theme"].toInt(-1);
      require(s.theme >= 0 && s.theme < themes().size() &&
                  o["layout"].isString() && o["subtitle"].isString(),
              "Unsupported wedding style");
      s.layout = o["layout"].toString();
      s.subtitle = o["subtitle"].toString();
    }
    if (version == 3) {
      s.titleFade = fade(o["titleFade"]);
      require(o["elements"].isArray(), "Invalid elements");
      for (auto v : o["elements"].toArray()) {
        auto a = v.toObject();
        auto r = a["rect"].toArray();
        require(r.size() == 4, "Invalid element");
        for (auto c : r)
          require(c.toInt(-1) >= 0 && c.toInt() <= 1200000, "Invalid bounds");
        s.elements.append(Element{
            a["type"].toInt(-1),
            QRect(r[0].toInt(), r[1].toInt(), r[2].toInt(), r[3].toInt()),
            a["text"].toString(), QColor(a["color"].toString()),
            a["points"].toInt(), fade(a["fade"])});
      }
    }
    for (auto value : o["frames"].toArray()) {
      auto a = value.toObject();
      auto r = a["rect"].toArray();
      require(r.size() == 4 && a["pinned"].isBool() && a["caption"].isString(),
              "Invalid frame");
      for (auto c : r)
        require(c.toInt(-1) >= 0 && c.toInt() <= 1200000,
                "Invalid coordinates");
      s.frames.append(Frame{
          a["asset"].toString(),
          QRect(r[0].toInt(), r[1].toInt(), r[2].toInt(), r[3].toInt()),
          a["x"].toDouble(-1), a["y"].toDouble(-1), a["zoom"].toDouble(-1),
          a["caption"].toString(), a["pinned"].toBool(), id(a)});
      if (version == 3)
        s.frames.last().fade = fade(a["fade"]);
    }
    b.sheets.append(s);
  }
  require(names.empty() && b.sheets.size() >= 3 && b.sheets.size() <= 1002,
          "Invalid book structure");
  b.check();
  return b;
}
