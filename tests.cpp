#include "album.h"
#include "lab_presets.h"
#include "proofing.h"
#include "updater.h"
#include <cstring>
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

    // 1. Non-destructive ToneAdjust + v9 round-trip
    QImage sample(40, 40, QImage::Format_RGB32);
    sample.fill(QColor(180, 90, 60));
    QImage brightened = applyTone(sample, {1.0, 0, 0, 0, false});
    require(qRed(brightened.pixel(10, 10)) > 240, "Exposure brighten");
    QImage mono = applyTone(sample, {0.0, 0, 0, 0, true});
    QRgb mp = mono.pixel(10, 10);
    require(qAbs(qRed(mp) - qGreen(mp)) <= 1 && qAbs(qGreen(mp) - qBlue(mp)) <= 1,
            "Monochrome desaturate");
    reopened.sheets[1].frames[0].tone = {0.5, 15, 20, -10, true};
    reopened.sheets[1].elements.append(
        Element{0, {5000, 5000, 60000, 15000}, "Foil", QColor("#c89b3c"), 16});
    reopened.sheets[1].elements.last().spotFinish = int(SpotFinish::GoldFoil);
    reopened.sheets[1].review = {"changes", "Warm up left photo", "Ananya"};
    QString v9Path = tmp.filePath("v9.ophoto");
    reopened.save(v9Path);
    auto v9 = Book::open(v9Path);
    require(v9.sheets[1].frames[0].tone == reopened.sheets[1].frames[0].tone,
            "Tone v9 round-trip");
    require(v9.sheets[1].elements.last().spotFinish ==
                int(SpotFinish::GoldFoil),
            "SpotFinish v9 round-trip");
    require(v9.sheets[1].review.status == "changes" &&
                v9.sheets[1].review.comment == "Warm up left photo" &&
                v9.sheets[1].review.author == "Ananya",
            "Client review v9 round-trip");

    // 2. Client proofing HTML export + JSON review import
    QString htmlPath = tmp.filePath("client-proof.html");
    exportClientProofHtml(v9, htmlPath, "Ananya & Rohan", 640);
    QFile htmlFile(htmlPath);
    require(htmlFile.open(QIODevice::ReadOnly), "Open client HTML");
    QByteArray html = htmlFile.readAll();
    require(html.contains("data:image/jpeg;base64,") &&
                html.contains("omega-client-review-v1") &&
                html.contains("Download review notes (.json)"),
            "Client proofing HTML content");
    QString reviewJson = tmp.filePath("review.json");
    QFile rf(reviewJson);
    require(rf.open(QIODevice::WriteOnly), "Write review JSON");
    QJsonArray rSpreads;
    rSpreads.append(QJsonObject{{"id", v9.sheets[0].id},
                                {"index", 0},
                                {"status", "approved"},
                                {"comment", "Love the cover!"}});
    rSpreads.append(QJsonObject{{"id", v9.sheets[1].id},
                                {"index", 1},
                                {"status", "changes"},
                                {"comment", "Slightly brighter"}});
    rf.write(QJsonDocument(QJsonObject{{"format", "omega-client-review-v1"},
                                       {"client", "Rohan"},
                                       {"spreads", rSpreads}})
                 .toJson());
    rf.close();
    auto rsum = importClientReviewJson(v9, reviewJson);
    require(rsum.matched == 2 && rsum.approved == 1 && rsum.changes == 1 &&
                rsum.comments == 2 &&
                v9.sheets[0].review.status == "approved" &&
                v9.sheets[1].review.comment == "Slightly brighter",
            "Import client review JSON");

    // 3a. Synthetic uncompressed 16-bit Bayer CFA Adobe DNG RAW decode (LibRaw)
#ifdef OMEGA_HAVE_LIBRAW
    {
      const quint16 rw = 64, rh = 48;
      QByteArray dng;
      auto putU16 = [&](quint16 v) {
        dng.append(char(v & 0xff));
        dng.append(char((v >> 8) & 0xff));
      };
      auto putU32 = [&](quint32 v) {
        dng.append(char(v & 0xff));
        dng.append(char((v >> 8) & 0xff));
        dng.append(char((v >> 16) & 0xff));
        dng.append(char((v >> 24) & 0xff));
      };
      auto entry = [&](quint16 tag, quint16 type, quint32 count,
                       quint32 val) {
        putU16(tag);
        putU16(type);
        putU32(count);
        putU32(val);
      };
      const quint16 numEntries = 14;
      const quint32 ifdOff = 8;
      const quint32 nextIfd = 0;
      const quint32 extraOff = ifdOff + 2 + numEntries * 12 + 4;
      const quint32 cmOff = extraOff;
      const quint32 stripOff = cmOff + 72;
      dng.append("II", 2);
      putU16(42);
      putU32(ifdOff);
      putU16(numEntries);
      entry(0x00FE, 4, 1, 0);          // NewSubfileType = 0 (full)
      entry(0x0100, 4, 1, rw);         // ImageWidth
      entry(0x0101, 4, 1, rh);         // ImageLength
      entry(0x0102, 3, 1, 16);         // BitsPerSample = 16
      entry(0x0103, 3, 1, 1);          // Compression = none
      entry(0x0106, 3, 1, 32803);      // Photometric = CFA
      entry(0x0111, 4, 1, stripOff);   // StripOffsets
      entry(0x0115, 3, 1, 1);          // SamplesPerPixel = 1
      entry(0x0116, 4, 1, rh);         // RowsPerStrip
      entry(0x0117, 4, 1, rw * rh * 2);// StripByteCounts
      entry(0x828D, 3, 2, 0x00020002); // CFARepeatPatternDim = {2, 2}
      entry(0x828E, 1, 4, 0x02010100); // CFAPattern = RGGB (0,1,1,2)
      entry(0xC612, 1, 4, 0x00000401); // DNGVersion = 1.4.0.0
      entry(0xC621, 10, 9, cmOff);     // ColorMatrix1 (identity)
      putU32(nextIfd);
      qint32 cm[9] = {10000, 0, 0, 0, 10000, 0, 0, 0, 10000};
      for (int k = 0; k < 9; ++k) {
        putU32(quint32(cm[k]));
        putU32(10000);
      }
      for (int y = 0; y < rh; ++y)
        for (int x = 0; x < rw; ++x)
          putU16(quint16(((y % 2 == 0 && x % 2 == 0) ? 18000 : 12000) +
                         (x * 120)));
      QString dngPath = tmp.filePath("sample.dng");
      QFile df(dngPath);
      require(df.open(QIODevice::WriteOnly) && df.write(dng) == dng.size(),
              "Write synthetic DNG");
      df.close();
      Book rawBook;
      QString rk = rawBook.addLinked(dngPath);
      require(rawBook.assets.contains(rk) &&
                  rawBook.assets[rk].pixels.width() == rw &&
                  rawBook.assets[rk].pixels.height() == rh &&
                  !rawBook.assets[rk].proxy.isNull(),
              "Synthetic DNG RAW decode via LibRaw");
    }
#endif
    // 3b. Embedded-JPEG RAW fallback (works with or without LibRaw)
    {
      QImage preview(120, 80, QImage::Format_RGB32);
      preview.fill(QColor("#2c6e63"));
      QByteArray jpg;
      QBuffer jbuf(&jpg);
      jbuf.open(QIODevice::WriteOnly);
      require(preview.save(&jbuf, "JPEG", 90), "Encode embedded RAW preview");
      QByteArray fakeRaf("FUJIFILMCCD-RAW 0201");
      fakeRaf.append(QByteArray(32, '\0'));
      fakeRaf.append(jpg);
      QString rafPath = tmp.filePath("preview.raf");
      QFile rf2(rafPath);
      require(rf2.open(QIODevice::WriteOnly) &&
                  rf2.write(fakeRaf) == fakeRaf.size(),
              "Write embedded-JPEG RAW");
      rf2.close();
      Book rafBook;
      QString rk = rafBook.addLinked(rafPath);
      require(rafBook.assets.contains(rk) &&
                  rafBook.assets[rk].pixels == QSize(120, 80),
              "Embedded-JPEG RAW fallback decode");
    }

    // 4. Updater version comparison & GitHub Release JSON parsing
    require(compareVersions("0.21.0", "0.22.0") < 0 &&
                compareVersions("v0.22.0", "0.22.0") == 0 &&
                compareVersions("1.0.0", "0.99.9") > 0,
            "Updater semver comparison");
    const QByteArray sampleRelease = R"JSON({
      "tag_name": "v0.23.0",
      "name": "Omega Photobook Studio v0.23.0",
      "body": "Test release notes",
      "html_url": "https://github.com/pastemedia/Omega-Photobook-Studio/releases/tag/v0.23.0",
      "assets": [
        {"name": "Omega-Photobook-Studio-0.23.0-x64-Setup.exe", "size": 12345678,
         "browser_download_url": "https://example.com/setup.exe"},
        {"name": "Omega-Photobook-Studio-0.23.0-x64-Setup.exe.sha256", "size": 120,
         "browser_download_url": "https://example.com/setup.exe.sha256"}
      ]
    })JSON";
    const ReleaseInfo parsed = parseGithubRelease(sampleRelease);
    require(parsed.valid() && parsed.version == "0.23.0" &&
                parsed.installerName ==
                    "Omega-Photobook-Studio-0.23.0-x64-Setup.exe" &&
                !parsed.sha256Url.isEmpty() &&
                parsed.installerSize == 12345678,
            "Updater release JSON parse");

    // 5. Lab presets catalog validation
    const auto &presets = labPresets();
    require(presets.size() >= 10, "Expected >=10 preloaded lab presets");
    for (const auto &p : presets) {
      Book lb;
      lb.width = p.widthUm;
      lb.height = p.heightUm;
      lb.margin = p.marginUm;
      Binding spec;
      spec.kind = p.kind;
      spec.caliper = p.caliperUm;
      spec.block = p.blockUm;
      spec.board = p.boardUm;
      spec.hinge = p.hingeUm;
      spec.wrap = p.wrapUm;
      spec.bleed = p.bleedUm;
      require(spec.spine(lb) >= 0 && lb.margin * 2 < qMin(lb.width, lb.height),
              "Invalid lab preset: " + p.name);
    }
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
