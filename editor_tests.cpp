#include "tools_ui.h"
#include <QtWidgets>
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  try {
    for (int w : {50000, 210123, 600000})
      for (int h : {50000, 297222, 600000})
        for (int n = 1; n <= 12; n++)
          for (int mode = 0; mode < 4; mode++) {
            auto boxes = pageGrid(w, h, n, mode);
            require(boxes.size() == n, "Wrong frame count");
            for (int i = 0; i < n; i++) {
              auto r = boxes[i];
              require(r.isValid() && QRect(0, 0, w, h).contains(r),
                      "Bad layout bounds");
              for (int j = 0; j < i; j++)
                require(!r.intersects(boxes[j]), "Overlap");
            }
          }
    Book b;
    b.width = b.height = 50000;
    b.unit = 2;
    b.grid = true;
    b.snap = true;
    QImage image(1600, 800, QImage::Format_RGB32);
    image.fill(Qt::black);
    QByteArray bytes;
    QBuffer buf(&bytes);
    buf.open(QIODevice::WriteOnly);
    image.save(&buf, "PNG");
    QString id = b.add("test.png", bytes);
    auto &s = b.sheets[1];
    s.frames.append(Frame{id, {0, 0, 100000, 50000}});
    s.frames[0].fade = {1, 100, 0};
    s.elements.append(
        Element{3, {0, 0, 50000, 20000}, "", Qt::red, 12, {3, 100, 0}});
    s.elements.append(Element{
        0, {52000, 0, 46000, 16000}, "Heading", Qt::blue, 12, {0, 75, 0}});
    b.save("editor.ophoto");
    auto c = Book::open("editor.ophoto");
    require(c.unit == 2 && c.grid && c.snap &&
                c.sheets[1].elements.size() == 2 &&
                c.sheets[1].frames.first().fade.mode == 1,
            "Editor roundtrip");
    QImage test(1000, 500, QImage::Format_RGB32);
    QPainter p(&test);
    p.scale(.01, .01);
    c.draw(p, 1, true);
    p.end();
    require(test.pixelColor(250, 100).red() > 235 &&
                test.pixelColor(50, 450).red() < 35 &&
                test.pixelColor(950, 450).red() > 220,
            "Fade mismatch");
    c.proof("single.pdf");
    c.proof("spreads.pdf", true);
    QTemporaryDir tmp;
    c.lab(tmp.filePath("pages"), 300, true);
    require(QDir(tmp.filePath("pages")).entryList({"*.jpg"}).size() == 4,
            "JPEG count");
    QTimer::singleShot(120, [] {
      auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!d)
        return;
      d->findChildren<QComboBox *>().at(1)->setCurrentIndex(1);
      d->findChild<QListWidget *>()->setCurrentRow(8);
      d->grab().save("layout-picker.png");
      d->accept();
    });
    QStringList selected;
    for (int i = 0; i < 18; i++)
      selected << id;
    require(layoutPicker(nullptr, c, 1, selected) &&
                c.sheets[1].frames.size() == 18,
            "Nine per page");
    QTimer::singleShot(120, [] {
      auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!d)
        return;
      d->findChildren<QComboBox *>().first()->setCurrentIndex(1);
      d->accept();
    });
    require(setupPage(nullptr, c, false) && c.unit == 1 && c.width == 50000 &&
                c.height == 50000,
            "Unit conversion changed size");
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
