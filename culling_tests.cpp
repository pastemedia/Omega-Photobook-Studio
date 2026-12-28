#include "culling.h"
#include "placement.h"
#include "workspace.h"
#include <QtWidgets>
#include <cmath>
static QByteArray encode(const QImage &im, const char *format = "PNG") {
  QBuffer buf;
  buf.open(QIODevice::WriteOnly);
  require(im.save(&buf, format, 93), "Fixture image");
  return buf.data();
}
static QImage chart() {
  QImage im(576, 384, QImage::Format_RGB32);
  im.fill(QColor("#203943"));
  QPainter p(&im);
  p.setRenderHint(QPainter::Antialiasing);
  p.translate(288, 192);
  for (int i = 0; i < 24; ++i) {
    p.rotate(15);
    p.setPen(QPen(QColor("#e8c883"), 2));
    p.setBrush(QColor(i % 2 ? "#18756b" : "#b96754"));
    p.drawEllipse(QRectF(-15, -175, 30, 116));
    p.drawLine(0, -165, 0, -66);
  }
  p.setBrush(QColor("#f6cf86"));
  p.drawEllipse(QPoint(), 52, 52);
  return im;
}
static void ui(Book &book, bool accept) {
  bool opened = false;
  auto timer = new QTimer;
  int tries = 0;
  QObject::connect(timer, &QTimer::timeout, [&] {
    auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    if (!dlg || dlg->objectName() != "photoReview") {
      if (++tries > 100)
        timer->stop();
      return;
    }
    timer->stop();
    timer->deleteLater();
    auto table = dlg->findChild<QTableWidget *>();
    if (!table) {
      dlg->reject();
      return;
    }
    dlg->resize(1170, 740);
    table->setCurrentCell(1, 0);
    dlg->grab().save("review19.png");
    if (!accept) {
      dlg->reject();
      opened = true;
      return;
    }
    table->sortItems(0, Qt::DescendingOrder);
    auto filter = dlg->findChild<QComboBox *>();
    filter->setCurrentIndex(1);
    for (auto button : dlg->findChildren<QPushButton *>())
      if (button->text() == "5 ★")
        button->click();
    filter->setCurrentIndex(0);
    opened = true;
    dlg->findChild<QPushButton *>("commit")->click();
  });
  timer->start(50);
  require(photoManager(nullptr, book) == accept && opened, "Review dialog");
}
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  try {
    Book book;
    auto image = chart();
    auto original = book.add("Haldi-001.png", encode(image));
    book.assets[original].stars = 4;
    require(book.add("copy.png", encode(image)) == original &&
                book.order.size() == 1,
            "Identical originals");
    auto similar = book.add("Haldi-002.jpg", encode(image, "JPEG"));
    auto blurred =
        image.scaled(34, 23, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .scaled(image.size(), Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation);
    auto soft = book.add("Reception-003.png", encode(blurred));
    Book burst;
    burst.add("one.png", encode(blurred));
    auto second = blurred;
    second.setPixelColor(0, 0, Qt::white);
    burst.add("two.png", encode(second));
    auto pair = reviewPhotos(burst);
    require(pair.size() == 2 && pair[0].soft && pair[1].soft &&
                (pair[0].proposal == Pick::Unmarked ||
                 pair[1].proposal == Pick::Unmarked),
            "Preserve best soft shot for review");
    QImage blank(350, 350, QImage::Format_RGB32);
    blank.fill(Qt::white);
    auto flat = book.add("Sky.png", encode(blank));
    book.assets[flat].event = "Original";
    auto protectedId =
        book.add("Sangeet-005.png",
                 encode(blurred.mirrored(true, false).scaled(420, 240)));
    book.sheets[1].frames << Frame{protectedId, {0, 0, 180000, 110000}};
    auto results = reviewPhotos(book);
    for (const auto &r : results)
      qInfo() << book.assets[r.id].name << r.sharpness << r.soft << r.lowDetail
              << !r.match.isEmpty() << int(r.proposal);
    require(results.size() == 5 && results[0].proposal == Pick::Keep &&
                !results[0].soft,
            "Sharp keeper");
    require(results[1].match == original && results[1].proposal == Pick::Reject,
            "JPEG near duplicate");
    require(results[2].soft && results[2].proposal == Pick::Reject,
            "Possible blur");
    require(results[3].event == "Original" && results[3].lowDetail &&
                results[3].proposal == Pick::Unmarked,
            "Insufficient detail");
    require(results[4].protectedPhoto && results[4].proposal == Pick::Keep,
            "Protect placed frame");
    require(results[0].event == "Haldi" && results[2].event == "Reception" &&
                eventFromPath("/Mehendi/IMG_30.png") == "Mehendi" &&
                eventFromPath("anand_karaj.jpg") == "Anand Karaj" &&
                eventFromPath("nikah.jpg") == "Nikah" &&
                eventFromPath("pheras.jpg") == "Pheras" &&
                eventFromPath("pre-wedding-05.jpg") == "Pre-wedding",
            "Event labels");
    QByteArray exif = QByteArray::fromHex(
        "49492a0008000000010003900200140000001a00000000000000");
    exif += QByteArray("2024:06:01 12:30:00", 20);
    require(captureTime(exif).date() == QDate(2024, 6, 1) &&
                !captureTime(exif.left(30)).isValid(),
            "Capture metadata");
    QByteArray jpeg = QByteArray::fromHex("ffd8ffe10036457869660000") + exif;
    require(captureTime(jpeg) == captureTime(exif), "JPEG EXIF date");
    Book sessions = book;
    for (int i = 0; i < 3; ++i) {
      auto &a = sessions.assets[sessions.order[i]];
      a.name = "IMG.png";
      a.bytes = exif;
      if (i == 2)
        a.bytes.replace("12:30", "15:30");
    }
    auto dated = reviewPhotos(sessions);
    require(!dated[0].event.isEmpty() && dated[0].event == dated[1].event &&
                dated[1].event != dated[2].event,
            "Time segmentation");
    require(reviewPhotos(book, [](int, int) { return false; }).isEmpty(),
            "Cancel analysis");
    ui(book, false);
    require(book.assets[similar].pick == Pick::Unmarked, "Cancel decisions");
    Book draft = book;
    ui(draft, true);
    require(draft.assets[similar].stars == 5 &&
                draft.assets[similar].pick == Pick::Keep,
            "Sorted row update");
    book.save("Photo-review-demo.ophoto");
    applyReview(book, results);
    book.save("reviewed.ophoto");
    auto reopened = Book::open("reviewed.ophoto");
    require(reopened.assets[original].stars == 4 &&
                reopened.assets[similar].duplicate &&
                reopened.assets[similar].rejected() &&
                reopened.assets[soft].soft &&
                reopened.assets[soft].event == "Reception",
            "Review round trip");
    auto templ = makeTemplate(book);
    for (const auto &key : book.order)
      templ.add(book.assets[key].name, book.assets[key].bytes);
    templ.assets[similar].pick = Pick::Reject;
    require(
        planFill(templ, 1, {similar, original}, false).changes.first().asset ==
            original,
        "Skip rejected in autofill");
    auto designed = book.wedding(WeddingOptions{1});
    for (const auto &s : designed.sheets)
      for (const auto &f : s.frames)
        require(!designed.assets[f.asset].rejected(),
                "Skip rejected in auto design");
    book.assets[original].pick = Pick::Reject;
    require(reviewPhotos(book)[0].proposal == Pick::Reject,
            "Respect explicit decision");
    Book heavyBlur;
    QImage large = chart().scaled(1800, 1200, Qt::IgnoreAspectRatio,
                                  Qt::SmoothTransformation);
    QImage verySoft =
        large.scaled(60, 40, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .scaled(large.size(), Qt::IgnoreAspectRatio,
                    Qt::SmoothTransformation);
    heavyBlur.add("haldi_very_soft.jpg", encode(verySoft, "JPEG"));
    auto blurCheck = reviewPhotos(heavyBlur);
    require(blurCheck.size() == 1 && blurCheck[0].soft &&
                !blurCheck[0].lowDetail,
            "Strongly blurred large photo flagged soft");
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
