#include "album.h"
#include <zip.h>
namespace {
using Rows = QList<QStringList>;
Rows csv(QString text) {
  Rows result;
  QStringList row;
  QString field;
  bool quoted = false;
  for (int i = 0; i < text.size(); i++) {
    auto c = text[i];
    if (c == '"') {
      if (quoted && i + 1 < text.size() && text[i + 1] == '"') {
        field += '"';
        ++i;
      } else
        quoted = !quoted;
    } else if (!quoted && (c == ',' || c == '\n')) {
      row << field.trimmed();
      field.clear();
      if (c == '\n') {
        if (row.size() > 1 || !row.first().isEmpty())
          result << row;
        row.clear();
      }
    } else
      field += c;
  }
  require(!quoted, "Unclosed CSV quote");
  return result;
}
Rows xlsx(QString path) {
  std::unique_ptr<zip_t, decltype(&zip_discard)> z(
      zip_open(path.toUtf8(), ZIP_RDONLY | ZIP_CHECKCONS, nullptr),
      zip_discard);
  require(bool(z), "Invalid workbook");
  auto read = [&](const char *name) {
    zip_stat_t st;
    require(zip_stat(z.get(), name, 0, &st) == 0 && st.size < 8 * 1024 * 1024,
            "Missing or oversized worksheet");
    QByteArray data(st.size, Qt::Uninitialized);
    auto f = zip_fopen(z.get(), name, 0);
    require(f, "Cannot open worksheet");
    auto count = zip_fread(f, data.data(), data.size());
    int rc = zip_fclose(f);
    require(rc == 0 && count == data.size(), "Damaged worksheet");
    return data;
  };
  QStringList strings;
  if (zip_name_locate(z.get(), "xl/sharedStrings.xml", 0) >= 0) {
    QXmlStreamReader xml(read("xl/sharedStrings.xml"));
    while (!xml.atEnd()) {
      xml.readNext();
      if (xml.isStartElement() && xml.name() == u"si")
        strings << xml.readElementText(QXmlStreamReader::IncludeChildElements);
    }
    require(!xml.hasError(), "Invalid shared strings");
  }
  Rows rows;
  QXmlStreamReader xml(read("xl/worksheets/sheet1.xml"));
  int col = -1;
  bool shared = false;
  while (!xml.atEnd()) {
    xml.readNext();
    if (!xml.isStartElement())
      continue;
    if (xml.name() == u"row") {
      rows.append(QStringList{"", "", "", ""});
      col = -1;
    }
    if (xml.name() == u"c") {
      QString ref = xml.attributes().value("r").toString();
      require(!rows.empty() &&
                  QRegularExpression("^[A-Z]+[0-9]+$").match(ref).hasMatch(),
              "Invalid cell");
      col = ref[1].isDigit() ? ref[0].unicode() - 65 : -1;
      shared = xml.attributes().value("t") == u"s";
    }
    if (xml.name() == u"f")
      throw std::runtime_error("Export formulas as values before import");
    if (col >= 0 && col < 4 && (xml.name() == u"v" || xml.name() == u"t")) {
      auto value = xml.readElementText();
      if (shared) {
        bool ok;
        int i = value.toInt(&ok);
        require(ok && i >= 0 && i < strings.size(), "Bad shared string");
        value = strings[i];
      }
      rows.last()[col] += value.trimmed();
    }
  }
  require(!xml.hasError(), "Invalid sheet XML");
  return rows;
}
} // namespace
QList<Spread> Book::roster(QString path) const {
  Rows rows;
  if (path.endsWith(".xlsx", Qt::CaseInsensitive))
    rows = xlsx(path);
  else {
    QFile file(path);
    require(file.open(QIODevice::ReadOnly) && file.size() < 8 * 1024 * 1024,
            "Cannot read roster");
    auto text = QString::fromUtf8(file.readAll());
    if (text.startsWith(QChar::ByteOrderMark))
      text.remove(0, 1);
    require(!text.contains(QChar::ReplacementCharacter), "Use UTF-8 CSV");
    rows = csv(text + "\n");
  }
  require(rows.size() > 1 &&
              rows.takeFirst() == QStringList{"id", "name", "photo", "class"},
          "Use columns id,name,photo,class");
  QMap<QString, QString> keys;
  for (auto &key : order) {
    auto name = assets.constFind(key)->name.toCaseFolded();
    keys[name] = keys.contains(name) ? QString() : key;
  }
  QList<Spread> result;
  QSet<QString> ids, photos;
  QString group;
  for (auto &r : rows) {
    require(r.size() == 4 && !r.contains(""), "Incomplete roster row");
    auto key = keys.value(r[2].toCaseFolded());
    require(!ids.contains(r[0]) && !key.isEmpty() && !photos.contains(key),
            "Duplicate ID, missing or ambiguous photo at ID " + r[0]);
    ids.insert(r[0]);
    photos.insert(key);
    if (group != r[3] || result.last().frames.size() == 12) {
      group = r[3];
      result.append(Spread{group, {}, true});
    }
    auto &s = result.last();
    int i = s.frames.size(), w = width / 3, h = height * 4 / 10;
    s.frames.append(Frame{
        key, QRect((i % 6) * w + 2500, (i / 6) * h + 4000, w - 5000, h - 5000),
        .5, .5, 1, r[1], true});
  }
  return result;
}
