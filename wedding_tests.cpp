#include "designer.h"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
static void geometry() {
  QSet<QString> names;
  for (int w : {50000, 210001, 600000})
    for (int h : {50000, 297000, 600000})
      for (bool cover : {true, false})
        for (bool pano : {true, false})
          for (bool text : {true, false})
            for (int n = 1; n <= (cover ? 4 : 6); n++) {
              int span = cover ? w : w * 2;
              auto layouts = weddingLayouts(span, h, n, cover, pano, text);
              require(!layouts.empty(), "Missing template");
              for (auto &layout : layouts) {
                names.insert(layout.name);
                for (int i = 0; i < n; i++) {
                  auto box = layout.boxes.at(i);
                  require(box.isValid() && QRect(0, 0, span, h).contains(box),
                          "Frame bounds");
                  require(cover || pano || box.right() < w || box.x() >= w,
                          "Fold violation");
                  for (int j = 0; j < i; j++)
                    require(!box.intersects(layout.boxes[j]),
                            "Overlapping photos");
                }
              }
            }
  qInfo() << "Wedding templates:" << names.size();
  require(names.size() == 34, "Missing treatments");
}
static Book fixture() {
  Book b;
  for (int i = 0; i < 28; i++) {
    QImage photo(i % 3 == 0 ? QSize(600, 900) : QSize(900, 600),
                 QImage::Format_RGB32);
    photo.fill(QColor::fromHsl(20 + i * 7, 55, 94 + i % 6 * 13));
    QPainter p(&photo);
    p.setPen(Qt::white);
    p.setFont(QFont("Georgia", 30));
    p.drawText(photo.rect(), Qt::AlignCenter, QString::number(i + 1));
    p.end();
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    photo.save(&buffer, "JPEG");
    auto id = b.add(QString::number(i) + ".jpg", data);
    b.assets[id].favorite = i % 5 == 0;
    b.assets[id].event = i < 12 ? "Ceremony" : "Reception";
  }
  b.sheets[0].title = "A & R";
  b.sheets[0].subtitle = "12 • 10 • 2026";
  b.sheets[0].frames.append(Frame{b.order[0]});
  b.sheets[0] = b.alternatives(0, WeddingOptions{2}).first();
  b.sheets[1].frames.append(
      Frame{b.order[1], QRect(10000, 10000, 150000, 190000), .3, .7, 1.2});
  b.sheets[1].frames[0].pinned = true;
  return b;
}
static void review(Book b, bool single) {
  bool interacted = false;
  QTimer::singleShot(150, [&] {
    auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    if (!d)
      return;
    auto strip = d->findChild<QListWidget *>();
    if (!strip || strip->count() < 2) {
      d->reject();
      return;
    }
    d->findChild<QComboBox *>()->setCurrentIndex(2);
    if (single) {
      auto items = strip->findItems("Garden arch", Qt::MatchExactly);
      if (items.empty()) {
        d->reject();
        return;
      }
      strip->setCurrentItem(items.first());
    } else
      strip->setCurrentRow(2);
    d->grab().save(single ? "templates.png" : "draft.png");
    interacted = true;
    d->accept();
  });
  auto result = designWedding(nullptr, b, 0, single);
  require(interacted && result.has_value(), "No preview");
  if (single)
    require(result->sheets[0].theme == 3, "Theme missing");
  else
    require(result->sheets.size() > 3, "Draft missing");
}
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  try {
    geometry();
    auto b = fixture();
    Book draft = b.wedding({});
    require(draft.sheets[0].title == b.sheets[0].title &&
                draft.sheets[1].frames.first().id ==
                    b.sheets[1].frames.first().id,
            "Protected sheets changed");
    QSet<QString> used;
    auto second = b.wedding({});
    require(second.sheets.size() == draft.sheets.size(), "Unstable draft");
    for (int i = 0; i < draft.sheets.size(); i++) {
      const auto &s = draft.sheets[i];
      QSet<QString> events;
      require(s.layout == second.sheets[i].layout, "Unstable template");
      for (int j = 0; j < s.frames.size(); j++) {
        auto &f = s.frames[j];
        require(second.sheets[i].frames[j].asset == f.asset &&
                    !used.contains(f.asset),
                "Assignment");
        used << f.asset;
        events.insert(b.assets[f.asset].event);
      }
      require(events.size() <= 1, "Event mixing");
    }
    require(used.size() == b.assets.size(), "Dropped photos");
    auto minimal = b.wedding(WeddingOptions{1, 2});
    auto dense = b.wedding(WeddingOptions{1, 4});
    require(minimal.pages() > dense.pages(), "Density ignored");
    Book partial = b;
    partial.sheets.insert(2, Spread{});
    partial.sheets[2].frames.append(
        Frame{partial.order[2], QRect(1000, 1000, 80000, 80000)});
    WeddingOptions only;
    only.unusedOnly = true;
    auto filled = partial.wedding(only);
    require(filled.sheets[2].frames[0].id == partial.sheets[2].frames[0].id,
            "Unused mode replaced a frame");
    partial.sheets[2].frames[0].zoom = 1.5;
    require(partial.wedding({}).sheets[2].frames[0].zoom == 1.5,
            "Lost custom crop");
    draft.save("wedding.ophoto");
    auto restored = Book::open("wedding.ophoto");
    require(restored.sheets[0].subtitle == b.sheets[0].subtitle &&
                restored.sheets[0].theme == 2 &&
                restored.assets[b.order[0]].favorite &&
                restored.assets[b.order[0]].event == "Ceremony",
            "Style round trip");
    WeddingOptions pf;
    pf.protectFaces = true;
    auto pfDraft = b.wedding(pf);
    require(pfDraft.sheets.size() == draft.sheets.size(),
            "Face-protected wedding draft determinism");
    restored.proof("wedding.pdf");
    review(b, true);
    review(b, false);
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
