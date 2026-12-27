#include "canvas.h"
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
    Book design;
    auto &sheet = design.sheets[1];
    sheet.elements.append(
        Element{3, {50000, 50000, 90000, 50000}, "", Qt::red});
    sheet.elements.append(
        Element{3, {50000, 50000, 90000, 50000}, "", Qt::blue});
    sheet.elements[0].layer = {"Accent", 7, false, false, 30};
    sheet.lines.append({10000, 20000, 30000, 40000});
    auto render = [&] {
      QImage page(840, 420, QImage::Format_RGB32);
      QPainter painter(&page);
      painter.scale(.002, .002);
      design.draw(painter, 1, true);
      painter.end();
      return page;
    };
    require(render().pixelColor(190, 150) == Qt::red, "Layer order");
    sheet.layer(-1).hidden = true;
    require(render().pixelColor(190, 150) == Qt::blue, "Visibility");
    sheet.layer(-1).hidden = false;
    Canvas canvas;
    canvas.book = &design;
    canvas.resize(900, 560);
    canvas.show();
    app.processEvents();
    QPointF anchor(300, 200);
    auto world = canvas.view.inverted().map(anchor);
    canvas.zoomTo(2, anchor);
    app.processEvents();
    require(QLineF(canvas.view.map(world), anchor).length() < .01,
            "Zoom anchor moved");
    QMouseEvent startPan(QEvent::MouseButtonPress, anchor, anchor,
                         Qt::MiddleButton, Qt::MiddleButton, Qt::NoModifier);
    canvas.mousePressEvent(&startPan);
    QMouseEvent pan(QEvent::MouseMove, anchor + QPointF(20, 40), anchor,
                    Qt::NoButton, Qt::MiddleButton, Qt::NoModifier);
    canvas.mouseMoveEvent(&pan);
    canvas.mouseReleaseEvent(&pan);
    app.processEvents();
    require(QLineF(canvas.view.map(world), anchor + QPointF(20, 40)).length() <
                .01,
            "Canvas pan");
    canvas.fit();
    app.processEvents();
    require(canvas.pan.isNull() && canvas.zoom == 1, "Fit");
    canvas.select(-1);
    auto drag = [&](QPointF a, QPointF b,
                    Qt::KeyboardModifiers mods = Qt::NoModifier) {
      QMouseEvent down(QEvent::MouseButtonPress, a, a, Qt::LeftButton,
                       Qt::LeftButton, mods);
      QMouseEvent move(QEvent::MouseMove, b, b, Qt::NoButton, Qt::LeftButton,
                       mods);
      QMouseEvent up(QEvent::MouseButtonRelease, b, b, Qt::LeftButton,
                     Qt::NoButton, mods);
      canvas.mousePressEvent(&down);
      canvas.mouseMoveEvent(&move);
      canvas.mouseReleaseEvent(&up);
    };
    canvas.pick = [](int, bool) {};
    canvas.moveItem = [&](QRect r, double a) {
      sheet.elements[0].rect = r;
      sheet.elements[0].layer.angle = a;
    };
    auto pts = canvas.grips(sheet.bounds(-1), 30);
    drag(pts[4], pts[4] + QPointF(40, 35));
    require(sheet.bounds(-1).width() > 90000, "Resize handle");
    pts = canvas.grips(sheet.bounds(-1), 30);
    drag(pts[8], pts[3] + QPointF(45, 0), Qt::ShiftModifier);
    require(sheet.layer(-1).angle != 30 &&
                std::fmod(sheet.layer(-1).angle, 15) == 0,
            "Rotation handle");
    canvas.guideChange = [&](int, QLineF l) { sheet.lines << l; };
    drag({480, 210}, {600, 360}, Qt::ControlModifier);
    require(sheet.lines.size() == 2, "Angled guide");
    sheet.elements.append(Element{
        0, {240000, 50000, 165000, 75000}, "Type study", Qt::black, 38});
    sheet.elements.last().font = {"Georgia", 600, 1, 1, 40, 130, true, true};
    QTimer::singleShot(180, [] {
      auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (d) {
        auto editor = d->findChild<QTextEdit *>();
        if (editor) {
          auto c = editor->textCursor();
          c.setPosition(5);
          c.setPosition(10, QTextCursor::KeepAnchor);
          editor->setTextCursor(c);
          for (auto button : d->findChildren<QPushButton *>())
            if (button->text() == "I")
              button->click();
          QTextCharFormat fmt;
          fmt.setForeground(QColor("#b23855"));
          fmt.setFontPointSize(46);
          editor->mergeCurrentCharFormat(fmt);
        }
        d->grab().save("typography.png");
        d->accept();
      }
    });
    require(properties(nullptr, design, 1, -1, 2, -1), "Typography dialog");
    design.save("layers.ophoto");
    auto again = Book::open("layers.ophoto");
    auto &restored = again.sheets[1];
    require(restored.lines.size() == 2 &&
                restored.elements[2].font.tracking == 40 &&
                restored.layer(-1).name == "Accent" &&
                restored.layer(-1).angle == sheet.layer(-1).angle,
            "Layer metadata lost");
    auto runs = restored.elements[2].runs;
    require(!runs.empty() && runs.last().start == 5 &&
                runs.last().length == 5 &&
                runs.last().format.fontPointSize() == 46 &&
                runs.last().format.foreground().color() == QColor("#b23855") &&
                runs.last().format.hasProperty(QTextFormat::FontItalic) &&
                !runs.last().format.fontItalic(),
            "Inline style lost");
    again.proof("layers.pdf", true);
    int root = Spread::folderBase;
    restored.folders[root] = {"Title card", 10};
    restored.folders[root + 1] = {"Letters", 3, true, true, 0, root};
    restored.layer(-3).parent = root + 1;
    again.save("nested.ophoto");
    auto nested = Book::open("nested.ophoto").sheets.at(1);
    require(nested.stack().last() == -3 && nested.fixed(-3) &&
                nested.hidden(nested.layer(-3)) &&
                nested.ancestors(nested.layer(-3)).size() == 2,
            "Nested folders");
    restored.layer(root).parent = root + 1;
    bool rejected = false;
    try {
      again.check();
    } catch (const std::exception &) {
      rejected = true;
    }
    require(rejected, "Folder cycle accepted");
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
