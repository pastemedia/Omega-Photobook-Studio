#include "indian.h"
#include <QtWidgets>
static void verify(const Book &b) {
  for (auto warning : b.check())
    require(!warning.contains("overflows"), warning);
  for (int i = 0; i < b.sheets.size(); ++i) {
    const auto &s = b.sheets[i];
    QList<QRect> boxes;
    for (const auto &f : s.frames) {
      require(f.rect.right() < b.width || f.rect.left() >= b.width,
              "Centre fold");
      for (auto r : boxes)
        require(!r.intersects(f.rect), "Overlapping frames");
      for (auto &e : s.elements)
        require(!e.rect.intersects(f.rect), "Obscured text");
      boxes << f.rect;
    }
  }
}
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  try {
    Book b;
    CollectionSettings cfg;
    for (int k = firstIndianTheme; k < themes().size(); ++k) {
      cfg.theme = k;
      for (int v = 0; v < 3; ++v) {
        for (int j = 0; j < chapters().size(); ++j)
          cfg.variations[j] = v;
        for (auto size : {QSize(210000, 210000), QSize(300000, 200000),
                          QSize(200000, 300000)}) {
          b.width = size.width();
          b.height = size.height();
          auto design = weddingCollection(b, cfg);
          require(design.sheets.size() == chapters().size() + 2 &&
                      design.assets.size() == 1 &&
                      design.assets.first().placeholder(),
                  "Template anatomy");
          verify(design);
          if (size.width() == 210000 && !v) {
            QString file =
                QString(themes()[k].name).replace(" ", "-") + ".otemplate";
            design.save(file);
            auto opened = Book::open(file);
            require(opened.sheets[0].theme == k &&
                        opened.sheets[0].frames[0].mask ==
                            design.sheets[0].frames[0].mask,
                    "Template round trip");
            if (k == firstIndianTheme)
              opened.proof("Indian-wedding.pdf", true);
          }
        }
      }
    }
    b = Book();
    QImage im(300, 200, QImage::Format_RGB32);
    for (int i = 0; i < 4; ++i) {
      im.fill(QColor::fromHsl(i * 45, 100, 110));
      QBuffer buf;
      buf.open(QIODevice::WriteOnly);
      im.save(&buf, "PNG");
      auto id = b.add("event.png", buf.data());
      auto &a = b.assets[id];
      a.event = i == 3 ? "Reception" : "Mehendi";
      if (i == 0)
        a.pick = Pick::Reject;
      if (i == 2)
        a.stars = 5;
    }
    cfg = CollectionSettings{};
    cfg.fill = true;
    auto filled = weddingCollection(b, cfg);
    require(filled.sheets[4].frames[0].asset == b.order[2] &&
                filled.sheets[4].frames[1].asset == b.order[1] &&
                !filled.assets.contains(b.order[0]),
            "Tagged matches");
    auto clean = makeTemplate(filled);
    require(clean.order.size() == 1 && clean.assets.first().placeholder(),
            "Remove originals");
    applyTemplate(b, 1, clean, 4);
    b.check();
    require(b.sheets[1].frames.size() == 5 && b.sheets[1].layout == "Mehendi",
            "Apply chapter");
    b.sheets[1].frames[0].pinned = true;
    bool blocked = false;
    try {
      applyTemplate(b, 1, clean, 2);
    } catch (...) {
      blocked = true;
    }
    require(blocked, "Protect pin");
    b.sheets[1].frames[0].pinned = false;
    QTimer::singleShot(250, [] {
      auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!d)
        return;
      d->resize(1230, 760);
      d->findChild<QListWidget *>("collections")->setCurrentRow(2);
      d->findChild<QLineEdit *>("couple")->setText("Aditi & Karan");
      d->findChild<QLineEdit *>("chapterTitle")->setText("Mehendi evening");
      d->findChild<QComboBox *>("variation")->setCurrentIndex(2);
      d->grab().save("indian-gallery.png");
      for (auto button : d->findChildren<QPushButton *>())
        if (button->text() == "Only selected")
          button->click();
      d->findChild<QPushButton *>("start")->click();
    });
    auto choice = indianGallery(nullptr, b, 1);
    require(choice && choice->design.sheets.size() == 3 &&
                choice->design.sheets[1].theme == 7 &&
                choice->design.sheets[1].frames.size() == 7 &&
                choice->design.sheets[1].elements.last().text ==
                    "Mehendi evening" &&
                choice->design.sheets[0].elements[1].text == "Aditi & Karan",
            "Custom gallery");
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
