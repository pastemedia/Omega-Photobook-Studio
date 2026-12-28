#include "album.h"
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  try {
    Book b;
    QImage img(1600, 800, QImage::Format_RGB32);
    for (int i = 0; i < 9; i++) {
      img.fill(QColor::fromHsv(i * 32, 130, 160));
      QPainter p(&img);
      p.fillRect(800, 0, 800, 800, QColor("#d89953"));
      p.end();
      QByteArray bytes;
      QBuffer buf(&bytes);
      buf.open(QIODevice::WriteOnly);
      img.save(&buf, "PNG");
      auto k = b.add("sample.png", bytes);
      require(b.add("duplicate", bytes) == k, "Duplicate");
    }
    require(b.order.size() == 9, "Deduplication");
    b.sheets[1].frames.append(Frame{b.order[0], {0, 0, 420000, 210000}});
    b.sheets[1].locked = true;
    b.sheets[0].frames.append(
        Frame{b.order[1], {0, 0, 210000, 210000}, .25, .45, 1.3});
    b.sheets[0].title = "Our story • 2026";
    b.save("sample.ophoto");
    auto copy = Book::open("sample.ophoto");
    require(copy.pages() == 4 && copy.sheets[1].locked &&
                copy.sheets[0].frames.first().x == .25 &&
                copy.assets.first().bytes == b.assets.first().bytes,
            "Round trip");
    copy.proof("sample.pdf");
    require(QFileInfo("sample.pdf").size() > 1000, "Empty proof");
    b.sheets.insert(2, Spread{});
    copy = b;
    b.draft(42);
    copy.draft(42);
    require(b.sheets[1].frames.first().asset == b.order[0], "Lost lock");
    for (int i = 1; i < b.sheets.size() - 1; i++) {
      auto &s = b.sheets[i];
      for (int j = 0; j < s.frames.size(); j++)
        require(s.frames[j].rect == copy.sheets[i].frames[j].rect,
                "Layout unstable");
    }
    for (int n = 1; n <= 4; n++)
      for (int k = 0; k < 6; k++) {
        auto boxes = recipe(420000, 210000, n, k);
        require(boxes.size() == n, "Missing photos");
        for (auto r : boxes)
          for (auto t : boxes)
            require(r == t || !r.intersects(t), "Overlap");
      }
    while (b.sheets.size() < 102)
      b.sheets.insert(1, Spread{});
    b.save("stress.ophoto");
    require(Book::open("stress.ophoto").pages() == 202, "Stress");
    bool rejected = false;
    try {
      Book::open("sample.pdf");
    } catch (...) {
      rejected = true;
    }
    require(rejected, "Invalid archive accepted");
    Book collection;
    QImage tiny(40, 30, QImage::Format_RGB32);
    for (int i = 0; i < 1000; i++) {
      tiny.fill(QColor::fromRgb(i));
      QByteArray bytes;
      QBuffer buf(&bytes);
      buf.open(QIODevice::WriteOnly);
      require(tiny.save(&buf, "PNG"), "Fixture creation failed");
      collection.add(QString::number(i) + ".png", bytes);
    }
    require(collection.assets.size() == 1000, "Lost images");
    collection.draft(123);
    collection.save("library.ophoto");
    auto restored = Book::open("library.ophoto");
    QSet<QString> placed;
    for (auto &s : restored.sheets)
      for (auto &f : s.frames)
        placed.insert(f.asset);
    require(placed.size() == 1000 && restored.pages() == 502,
            "Large draft lost images");
    bool corrupt = false;
    try {
      collection.add("bad.jpg", "broken");
    } catch (...) {
      corrupt = true;
    }
    require(corrupt && collection.order.size() == 1000,
            "Corrupt image not isolated");
    require(copy.assets.first().pixels == QSize(1600, 800) &&
                copy.assets.first().proxy.width() <= 384,
            "Proxy scaling");
    Book school;
    QFile csv("class.csv");
    require(csv.open(QIODevice::WriteOnly), "Cannot create roster");
    csv.write("id,name,photo,class\n");
    for (int i = 0; i < 300; i++) {
      auto id = QString::number(i);
      auto name = id + ".jpg";
      school.order << id;
      school.assets.insert(id, Asset{name});
      csv.write(
          (id + ",\"Student, " + id + "\"," + name + ",Class A\n").toUtf8());
    }
    csv.close();
    auto classes = school.roster("class.csv");
    require(classes.size() == 25 &&
                classes.last().frames.last().caption == "Student, 299",
            "Roster paging");
    require(csv.open(QIODevice::Append), "Cannot append");
    csv.write("0,Duplicate,0.jpg,A\n");
    csv.close();
    bool duplicate = false;
    try {
      school.roster("class.csv");
    } catch (...) {
      duplicate = true;
    }
    require(duplicate, "Roster ambiguity");
    Book lab;
    lab.width = lab.height = 50000;
    lab.sheets[1].frames.append(Frame{
        lab.add("source.png", b.assets.first().bytes), {0, 0, 100000, 50000}});
    QTemporaryDir tmp;
    lab.lab(tmp.filePath("delivery"), 300);
    require(QFileInfo::exists(tmp.filePath("delivery/manifest.json")),
            "Missing delivery");
    // Linked-file disk-backed asset test
    QImage src(600, 400, QImage::Format_RGB32);
    src.fill(QColor("#226655"));
    QString linkedPath = tmp.filePath("linked_photo.png");
    require(src.save(linkedPath, "PNG"), "Save linked fixture");
    Book linked;
    linked.width = linked.height = 50000;
    auto linkedKey = linked.addLinked(linkedPath);
    require(linked.assets[linkedKey].linked() &&
                linked.assets[linkedKey].bytes.isEmpty() &&
                linked.assets[linkedKey].storedSize() > 0,
            "Linked asset stays disk-backed");
    linked.sheets[1].frames.append(
        Frame{linkedKey, {0, 0, 100000, 50000}});
    QString savedLinked = tmp.filePath("linked.ophoto");
    linked.save(savedLinked);
    auto reopened = Book::open(savedLinked);
    require(reopened.assets.contains(linkedKey) &&
                !reopened.assets[linkedKey].bytes.isEmpty() &&
                reopened.assets[linkedKey].pixels == QSize(600, 400),
            "Linked save embeds full original");
    QFile::remove(linkedPath);
    bool missingFailed = false;
    try {
      linked.save(tmp.filePath("should_fail.ophoto"));
    } catch (...) {
      missingFailed = true;
    }
    require(missingFailed, "Missing linked file fails cleanly");
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
