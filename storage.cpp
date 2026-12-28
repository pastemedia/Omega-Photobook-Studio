#include "album.h"
#include <zip.h>
namespace {
QJsonObject metadata(const Spread &s) {
  QJsonArray layers, lines, fonts;
  for (int i = -int(s.elements.size()); i <= s.frames.size(); i++) {
    auto &l = s.layer(i);
    layers.append(QJsonArray{l.name, l.z, l.hidden, l.locked, l.angle, l.parent,
                             l.shear});
  }
  for (auto &e : s.elements) {
    auto &t = e.font;
    QJsonArray runs;
    for (auto &r : e.runs) {
      auto &f = r.format;
      runs.append(QJsonArray{r.start, r.length, f.fontWeight(), f.fontItalic(),
                             f.fontUnderline(), f.fontPointSize(),
                             f.hasProperty(QTextFormat::ForegroundBrush)
                                 ? f.foreground().color().name()
                                 : QString(),
                             f.hasProperty(QTextFormat::FontWeight),
                             f.hasProperty(QTextFormat::FontItalic),
                             f.hasProperty(QTextFormat::TextUnderlineStyle)});
    }
    fonts.append(QJsonArray{t.family, t.weight, t.align, t.vertical, t.tracking,
                            t.leading, t.italic, t.underline, runs});
  }
  for (auto &g : s.lines)
    lines.append(QJsonArray{g.x1(), g.y1(), g.x2(), g.y2()});
  QJsonArray folders;
  for (auto it = s.folders.cbegin(); it != s.folders.cend(); ++it) {
    auto &l = it.value();
    folders.append(
        QJsonArray{it.key(), l.name, l.z, l.hidden, l.locked, l.parent});
  }
  return {{"folders", folders},
          {"layers", layers},
          {"guides", lines},
          {"type", fonts}};
}
void restore(Spread &s, QJsonObject o) {
  auto layers = o["layers"].toArray(), lines = o["guides"].toArray(),
       fonts = o["type"].toArray();
  require(layers.size() == s.frames.size() + s.elements.size() + 1 &&
              fonts.size() == s.elements.size() && lines.size() <= 256,
          "Invalid layer metadata");
  for (auto item : o["folders"].toArray()) {
    auto a = item.toArray();
    int id = a.at(0).toInt();
    require(a.size() == 6 && id >= Spread::folderBase &&
                !s.folders.contains(id) && a[3].isBool() && a[4].isBool(),
            "Invalid folder");
    s.folders[id] = {
        a[1].toString(), a[2].toInt(), a[3].toBool(), a[4].toBool(), 0,
        a[5].toInt(-1)};
  }
  int i = -int(s.elements.size());
  for (auto item : layers) {
    auto a = item.toArray();
    require((a.size() >= 5 && a.size() <= 7) && a[2].isBool() &&
                a[3].isBool() && qAbs(a[4].toDouble(999)) <= 360 &&
                (a.size() < 7 || qAbs(a[6].toDouble(999)) <= 100),
            "Invalid layer");
    s.layer(i++) = {a[0].toString(),
                    a[1].toInt(),
                    a[2].toBool(),
                    a[3].toBool(),
                    a[4].toDouble(),
                    a.size() >= 6 ? a[5].toInt(-1) : 0,
                    a.size() == 7 ? a[6].toDouble() : 0};
  }
  i = 0;
  for (auto item : fonts) {
    auto a = item.toArray();
    require(a.size() == 8 || a.size() == 9, "Invalid type");
    auto &e = s.elements[i++];
    int end = 0;
    if (a.size() == 9)
      for (auto v : a[8].toArray()) {
        auto r = v.toArray();
        require(r.size() == 10, "Invalid inline format");
        int start = r[0].toInt(-1), len = r[1].toInt(), weight = r[2].toInt();
        double pt = r[5].toDouble(-1);
        require(start >= end && len > 0 && len <= e.text.size() - start &&
                    weight >= 1 && weight <= 1000 &&
                    (pt == 0 || (pt >= .01 && pt <= 500)),
                "Invalid inline format");
        end = start + len;
        QTextCharFormat f;
        if (r[7].toBool())
          f.setFontWeight(weight);
        if (r[8].toBool())
          f.setFontItalic(r[3].toBool());
        if (r[9].toBool())
          f.setFontUnderline(r[4].toBool());
        if (pt)
          f.setFontPointSize(pt);
        if (!r[6].toString().isEmpty()) {
          QColor c(r[6].toString());
          require(c.isValid(), "Invalid inline color");
          f.setForeground(c);
        }
        e.runs.append({start, len, f});
      }
    auto &t = e.font;
    t = {a[0].toString(), a[1].toInt(), a[2].toInt(),  a[3].toInt(),
         a[4].toInt(),    a[5].toInt(), a[6].toBool(), a[7].toBool()};
    require(t.weight >= 0 && t.weight <= 900 && t.align >= 0 && t.align <= 3 &&
                t.vertical >= 0 && t.vertical <= 2 && t.tracking >= -100 &&
                t.tracking <= 500 && t.leading >= 60 && t.leading <= 300,
            "Invalid type range");
  }
  for (auto item : lines) {
    auto a = item.toArray();
    require(a.size() == 4, "Invalid guide");
    for (auto v : a)
      require(qAbs(v.toDouble(4e6)) <= 3e6, "Guide out of range");
    QLineF g(a[0].toDouble(), a[1].toDouble(), a[2].toDouble(),
             a[3].toDouble());
    require(g.length() >= 1, "Invalid guide length");
    s.lines << g;
  }
}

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
static QJsonArray decoration(Decoration a) {
  return {a.style, a.ink.name(), a.opacity};
}
static Decoration readDecor(QJsonValue v) {
  if (v.isUndefined())
    return {};
  auto a = v.toArray();
  require(a.size() == 3, "Invalid decoration");
  return {a[0].toInt(-1), QColor(a[1].toString()), a[2].toInt(-1)};
}
void Book::save(QString path) const {
  check();
  QJsonArray pages, library;
  int version = 6;
  for (auto &s : sheets) {
    QJsonArray frames, items;
    if (s.paper.style || s.texture.style || s.border.style)
      version = 8;
    for (auto &e : s.elements)
      if (e.type == 8)
        version = 8;
    for (auto &e : s.elements) {
      if (e.spotFinish > 0)
        version = qMax(version, 9);
      QJsonObject item{{"type", e.type},
                       {"motif", e.motif},
                       {"rect", QJsonArray{e.rect.x(), e.rect.y(),
                                           e.rect.width(), e.rect.height()}},
                       {"text", e.text},
                       {"color", e.color.name()},
                       {"points", e.points},
                       {"fade", alpha(e.fade)}};
      if (e.spotFinish > 0)
        item.insert("spotFinish", e.spotFinish);
      items.append(item);
    }
    for (auto &f : s.frames) {
      QJsonObject frame{{"id", f.id},
                        {"asset", f.asset},
                        {"rect", QJsonArray{f.rect.x(), f.rect.y(),
                                            f.rect.width(), f.rect.height()}},
                        {"x", f.x},
                        {"y", f.y},
                        {"zoom", f.zoom},
                        {"caption", f.caption},
                        {"fade", alpha(f.fade)},
                        {"pinned", f.pinned}};
      if (f.trim.style) {
        version = qMax(version, 8);
        frame.insert("trim", decoration(f.trim));
      }
      if (f.tone.active()) {
        version = qMax(version, 9);
        frame.insert("tone", QJsonArray{f.tone.exposure, f.tone.contrast,
                                        f.tone.warmth, f.tone.saturation,
                                        f.tone.monochrome});
      }
      if (!f.mask.isEmpty()) {
        version = qMax(version, 7);
        QJsonArray polygon;
        for (auto pt : f.mask)
          polygon.append(QJsonArray{pt.x(), pt.y()});
        frame.insert("mask", polygon);
        if (f.cell) {
          QJsonArray corners;
          for (auto pt : f.cell->corners)
            corners.append(QJsonArray{pt.x(), pt.y()});
          frame.insert("gridCell", QJsonObject{{"corners", corners},
                                               {"gap", f.cell->gap},
                                               {"margin", f.cell->margin},
                                               {"variant", f.cell->variant},
                                               {"across", f.cell->across}});
        }
      }
      frames.append(frame);
    }
    QJsonObject page{{"id", s.id},
                     {"title", s.title},
                     {"layout", s.layout},
                     {"reflow", s.reflow},
                     {"layoutPriority", int(s.priority)},
                     {"elements", items},
                     {"editing", metadata(s)},
                     {"titleFade", alpha(s.titleFade)},
                     {"theme", s.theme},
                     {"paper", decoration(s.paper)},
                     {"texture", decoration(s.texture)},
                     {"border", decoration(s.border)},
                     {"subtitle", s.subtitle},
                     {"locked", s.locked},
                     {"frames", frames}};
    if (!s.review.empty()) {
      version = qMax(version, 9);
      page.insert("review", QJsonObject{{"status", s.review.status},
                                        {"comment", s.review.comment},
                                        {"author", s.review.author}});
    }
    pages.append(page);
  }
  qint64 total = 0;
  for (auto &key : order) {
    const auto &a = assets.constFind(key).value();
    total += a.storedSize();
    library.append(QJsonObject{{"id", key},
                               {"name", a.name},
                               {"favorite", a.favorite},
                               {"event", a.event},
                               {"stars", a.stars},
                               {"pick", int(a.pick)},
                               {"soft", a.soft},
                               {"duplicate", a.duplicate}});
  }
  auto json =
      QJsonDocument(QJsonObject{{"version", version},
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
  for (auto it = assets.cbegin(); it != assets.cend(); ++it) {
    if (it->linked()) {
      auto diskBytes = it->loadBytes();
      require(digest(diskBytes) == it.key(),
              "Linked photo changed or missing: " + it->name);
      auto src = zip_source_file(z.get(), it->sourcePath.toUtf8(), 0, 0);
      require(src, "Cannot read linked photo: " + it->name);
      auto idx = zip_file_add(z.get(), assetPath(it.key()).toUtf8(), src,
                              ZIP_FL_ENC_UTF_8);
      if (idx < 0) {
        zip_source_free(src);
        throw std::runtime_error("Archive entry failed");
      }
      zip_set_file_compression(z.get(), idx, ZIP_CM_STORE, 0);
    } else {
      put(z.get(), assetPath(it.key()), it->bytes);
    }
  }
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
  require((version >= 1 && version <= 9) && b.width >= 50000 &&
              b.width <= 600000 && b.height >= 50000 && b.height <= 600000 &&
              obj["library"].isArray(),
          "Unsupported book");
  if (version >= 3) {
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
      int stars = a.contains("stars") ? a["stars"].toInt(-1) : 0;
      int pick = a.contains("pick") ? a["pick"].toInt(-1) : 0;
      require(stars >= 0 && stars <= 5 && pick >= 0 && pick <= 2,
              "Invalid photo rating or flag");
      auto &asset = b.assets[key];
      asset.stars = stars;
      asset.pick = Pick(pick);
      asset.soft = a["soft"].toBool();
      asset.duplicate = a["duplicate"].toBool();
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
      s.reflow = o["reflow"].toBool();
      int priority = o["layoutPriority"].toInt();
      require(priority >= 0 && priority <= 2, "Invalid layout priority");
      s.priority = LayoutPriority(priority);
      s.subtitle = o["subtitle"].toString();
    }
    if (version >= 8) {
      s.paper = readDecor(o.value("paper"));
      s.texture = readDecor(o.value("texture"));
      s.border = readDecor(o.value("border"));
    }
    if (version >= 9 && o.contains("review")) {
      auto rv = o["review"].toObject();
      QString status = rv["status"].toString();
      require(status.isEmpty() || status == "approved" || status == "changes",
              "Invalid review status");
      s.review = {status, rv["comment"].toString(), rv["author"].toString()};
    }
    if (version >= 3) {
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
            a["points"].toDouble(), fade(a["fade"])});
        if (version >= 8)
          s.elements.last().motif = a["motif"].toInt();
        if (version >= 9 && a.contains("spotFinish")) {
          int sf = a["spotFinish"].toInt(-1);
          require(sf >= 0 && sf <= 3, "Invalid spot finish");
          s.elements.last().spotFinish = sf;
        }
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
      if (version >= 3)
        s.frames.last().fade = fade(a["fade"]);
      if (version >= 8)
        s.frames.last().trim = readDecor(a.value("trim"));
      if (version >= 9 && a.contains("tone")) {
        auto t = a["tone"].toArray();
        require(t.size() == 5 && t[4].isBool(), "Invalid tone adjustment");
        ToneAdjust adj{t[0].toDouble(999), t[1].toInt(999), t[2].toInt(999),
                       t[3].toInt(999), t[4].toBool()};
        require(adj.exposure >= -2.0 && adj.exposure <= 2.0 &&
                    adj.contrast >= -100 && adj.contrast <= 100 &&
                    adj.warmth >= -100 && adj.warmth <= 100 &&
                    adj.saturation >= -100 && adj.saturation <= 100,
                "Tone adjustment out of range");
        s.frames.last().tone = adj;
      }
      if (version >= 7 && a.contains("mask")) {
        auto points = a["mask"].toArray();
        require(points.size() >= 3 && points.size() <= 400,
                "Invalid photo mask size");
        for (auto value : points) {
          auto pair = value.toArray();
          double x = pair.at(0).toDouble(-1), y = pair.at(1).toDouble(-1);
          require(pair.size() == 2 && x >= 0 && x <= 1 && y >= 0 && y <= 1,
                  "Invalid mask coordinates");
          s.frames.last().mask.append(QPointF(x, y));
        }
        require(s.frames.last().mask.boundingRect().isValid(), "Empty mask");
        if (a.contains("gridCell")) {
          auto data = a["gridCell"].toObject();
          auto corners = data["corners"].toArray();
          GridCell c;
          c.gap = data["gap"].toInt(-1);
          c.margin = data["margin"].toInt(-1);
          c.variant = data["variant"].toInt(-1);
          c.across = data["across"].toBool();
          require(corners.size() == 4 && c.gap >= 0 && c.gap <= 600000 &&
                      c.margin >= 0 && c.margin <= 600000 && c.variant >= 0 &&
                      c.variant < 4,
                  "Invalid custom grid");
          for (auto value : corners) {
            auto v = value.toArray();
            QPointF p(v.at(0).toDouble(-1), v.at(1).toDouble(-1));
            require(v.size() == 2 && QRectF(0, 0, 1, 1).contains(p),
                    "Invalid custom corner");
            c.corners << p;
          }
          s.frames.last().cell = c;
        }
      }
    }
    if (version >= 4)
      restore(s, o["editing"].toObject());
    b.sheets.append(s);
  }
  require(names.empty() && b.sheets.size() >= 3 && b.sheets.size() <= 1002,
          "Invalid book structure");
  b.check();
  return b;
}
