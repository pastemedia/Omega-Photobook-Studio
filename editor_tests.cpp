#include "canvas.h"
#include "flipbook.h"
#include "masonry.h"
#include "placement.h"
#include "smart.h"
#include "spread_list.h"
#include "tools_ui.h"
#include "workspace.h"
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
    Book transformed;
    auto &card = transformed.sheets[1];
    card.folders[root] = {"Composition", 3};
    card.folders[root + 1] = {"Text", 4, false, false, 0, root};
    card.elements.append(
        Element{3, {90000, 50000, 180000, 100000}, "", QColor("#ffebcf")});
    card.elements.append(Element{
        0, {120000, 75000, 120000, 50000}, "In bloom", QColor("#6a2544"), 56});
    card.layer(-1).parent = root;
    card.layer(-2).parent = root + 1;
    card.elements[1].font.align = 1;
    card.elements[1].font.vertical = 1;
    QTextCharFormat fmt;
    fmt.setFontPointSize(48);
    fmt.setForeground(QColor("#bb432f"));
    card.elements[1].runs.append({3, 5, fmt});
    canvas.book = &transformed;
    canvas.select(root);
    canvas.moveGroup = [&](int id, QRect target, double degrees) {
      card = transformFolder(card, id, target, degrees, canvas.paper());
    };
    auto box = canvas.groupBox();
    auto corners = canvas.grips(box, 0);
    drag(corners[4], corners[0] + (corners[4] - corners[0]) * .75);
    require(card.bounds(-1) == QRect(90000, 50000, 135000, 75000) &&
                card.elements[1].points == 42 &&
                card.elements[1].runs.first().format.fontPointSize() == 36,
            "Group resize");
    corners = canvas.grips(canvas.groupBox(), 0);
    auto center = (corners[0] + corners[4]) / 2;
    drag(corners[8], center + QPointF(50, -85), Qt::ShiftModifier);
    require(card.layer(-1).angle == 30 && card.layer(-2).angle == 30,
            "Group rotation");
    card.layer(root + 1).locked = true;
    bool blocked = false;
    try {
      transformFolder(card, root, canvas.groupBox(), 15, canvas.paper());
    } catch (const std::exception &) {
      blocked = true;
    }
    require(blocked, "Locked group member");
    canvas.select(-2);
    canvas.beginText();
    require(!canvas.typing, "Locked text");
    card.layer(root + 1).locked = false;
    canvas.saveText = [&](int key, const Element &e) {
      card.elements[-1 - key] = e;
    };
    QMouseEvent dbl(QEvent::MouseButtonDblClick, center, center, Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
    canvas.mouseDoubleClickEvent(&dbl);
    require(canvas.typing && canvas.input->textCursor().position() > 0,
            "Rotated caret");
    canvas.input->selectAll();
    canvas.input->insertPlainText("Discard");
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(canvas.input, &escape);
    require(!canvas.typing && card.elements[1].text == "In bloom",
            "Cancel direct edit");
    canvas.beginText();
    auto cursor = canvas.input->textCursor();
    cursor.clearSelection();
    cursor.movePosition(QTextCursor::End);
    canvas.input->setTextCursor(cursor);
    canvas.formatText(Qt::Key_I);
    canvas.input->insertPlainText("!");
    canvas.grab().save("canvas-type.png");
    QKeyEvent apply(QEvent::KeyPress, Qt::Key_Return, Qt::ControlModifier);
    QApplication::sendEvent(canvas.input, &apply);
    transformed.save("composition.ophoto");
    auto saved = Book::open("composition.ophoto");
    auto &label = saved.sheets[1].elements[1];
    require(!canvas.typing && label.text == "In bloom!" &&
                label.layer.angle == 30 &&
                label.runs.last().format.fontItalic(),
            "On-canvas save");
    saved.proof("composition.pdf", true);
    canvas.select(root);
    auto prior = canvas.groupBox();
    auto handles = canvas.grips(prior, 0);
    drag(handles[3], handles[3] + QPointF(50, 0));
    auto after = canvas.groupBox();
    require(after.width() > prior.width() + 20000 &&
                qAbs(after.height() - prior.height()) < 4 &&
                qAbs(card.layer(-1).shear) > .01,
            "Independent group width");
    handles = canvas.grips(after, 0);
    drag(handles[4], handles[4] + QPointF(-35, 20), Qt::ShiftModifier);
    auto free = canvas.groupBox();
    require(free.width() < after.width() && free.height() > after.height(),
            "Free corner resize");
    auto letter = card.elements[1];
    auto mid = canvas.view.map(QRectF(letter.rect).center());
    require(canvas.hit(mid) == -2, "Transformed text hit");
    canvas.select(-2);
    canvas.beginText(mid);
    require(canvas.typing, "Sheared canvas text");
    canvas.finishText(false);
    card.elements[1].points = 38.75;
    card.elements[1].runs.first().format.setFontPointSize(26.25);
    card.elements.append(
        Element{7, {50000, 185000, 300000, 5000}, "", Qt::black, .35});
    transformed.save("fractional.ophoto");
    auto fraction = Book::open("fractional.ophoto");
    auto &reopened = fraction.sheets.at(1);
    require(reopened.elements[1].points == 38.75 &&
                reopened.elements[2].points == .35 &&
                reopened.elements[1].runs.first().format.fontPointSize() ==
                    26.25 &&
                qFuzzyCompare(reopened.layer(-2).shear, card.layer(-2).shear),
            "Fractional size or transform lost");
    fraction.proof("fractional.pdf", true);

    Book layout;
    auto &items = layout.sheets[1];
    items.elements.append(
        Element{3, {20000, 45000, 50000, 70000}, "", QColor("#214e45")});
    items.elements.append(
        Element{4, {90000, 67000, 70000, 70000}, "", QColor("#d67a48")});
    items.elements.append(
        Element{6, {290000, 29000, 110000, 96000}, "", QColor("#805156")});
    QList<int> ids{-1, -2, -3};
    Arrangement op;
    auto applyLayout = [&] {
      return arrangeLayers(items, ids, op, canvas.paper());
    };
    op.mode = Arrange::Gaps;
    auto gaps = applyLayout();
    require(gaps.bounds(-2).x() == 145000, "Equal gaps");
    op.mode = Arrange::Centers;
    require(applyLayout().bounds(-2).x() == 160000, "Distribute centers");
    op.mode = Arrange::FixedGap;
    op.gap = 2500;
    require(applyLayout().bounds(-3).x() == 145000, "Fixed gaps");
    op.mode = Arrange::End;
    op.vertical = true;
    op.area = QRectF(5000, 5000, 410000, 200000);
    require(applyLayout().bounds(-2).bottom() == 204999, "Align to margin");
    op.area.reset();
    op.key = -2;
    op.mode = Arrange::Center;
    items.layer(-2).locked = true;
    require(applyLayout().bounds(-1).y() == 67000, "Locked reference layer");
    op.key = -1;
    blocked = false;
    try {
      applyLayout();
    } catch (const std::exception &) {
      blocked = true;
    }
    require(blocked, "Moved locked selection");
    items.layer(-2).locked = false;
    QTimer::singleShot(150, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;
      for (auto button : dialog->findChildren<QPushButton *>())
        if (button->accessibleName() == "Align Top")
          button->click();
      for (auto button : dialog->findChildren<QPushButton *>())
        if (button->text() == "Keep step")
          button->click();
      for (auto button : dialog->findChildren<QPushButton *>())
        if (button->accessibleName() == "Horizontal Equal gaps")
          button->click();
      dialog->grab().save("arrange.png");
      dialog->accept();
    });
    auto proposed = arrangeDialog(nullptr, layout, 1, ids, -1, "Green");
    require(proposed && proposed->bounds(-2).x() == gaps.bounds(-2).x() &&
                proposed->bounds(-2).y() == 29000,
            "Alignment dialog");
    items.folders[root] = {"Pair", 2};
    items.layer(-1).parent = items.layer(-2).parent = root;
    items.layer(-2).angle = 25;
    op = {};
    op.mode = Arrange::End;
    op.area = canvas.paper();
    auto grouped = arrangeLayers(items, {root}, op, canvas.paper());
    require(qAbs(folderBounds(grouped, root).right() -
                 canvas.paper().right()) <= 1 &&
                grouped.bounds(-2).x() - grouped.bounds(-1).x() == 70000,
            "Folder alignment changed spacing");
    Book smart;
    smart.margin = 10000;
    auto &scene = smart.sheets[1];
    scene.elements.append(
        Element{6, {30000, 60000, 70000, 90000}, "", QColor("#255747")});
    scene.elements.append(
        Element{6, {142000, 35000, 70000, 90000}, "", QColor("#da8050")});
    scene.elements.append(
        Element{6, {330000, 60000, 70000, 90000}, "", QColor("#81455d")});
    scene.elements.append(Element{3, {0, 0, 420000, 210000}, "", Qt::white});
    scene.layer(-4).locked = true;
    scene.layer(-4).z = -1;
    scene.elements.append(
        Element{3, {181000, 20000, 40000, 50000}, "", Qt::black});
    scene.layer(-5).hidden = true;
    canvas.select(0);
    canvas.book = &smart;
    canvas.fit();
    app.processEvents();
    auto at = [&](int x, int y) { return canvas.view.map(QPointF(x, y)); };
    auto one = at(65000, 105000), two = at(177000, 80000);
    drag(one, one);
    drag(two, two, Qt::ShiftModifier);
    require(canvas.many == QList<int>{-1, -2}, "Shift selection");
    drag(one, one, Qt::ShiftModifier);
    require(canvas.key() == -2 && canvas.many.empty(), "Shift toggle");
    drag(at(20000, 18000), at(250000, 165000));
    require(canvas.many == QList<int>{-1, -2},
            "Marquee ignored locks or visibility");
    canvas.grab().save("selection.png");
    canvas.moveSelection = [&](QList<int> selected, QPoint by) {
      scene = translateSelection(scene, selected, by, canvas.paper());
    };
    drag(one, at(76000, 117000), Qt::AltModifier);
    require(scene.bounds(-1).x() == 41000 && scene.bounds(-2).x() == 153000 &&
                scene.bounds(-1).y() == 72000 && scene.bounds(-2).y() == 47000,
            "Multi drag");
    scene = translateSelection(scene, canvas.many, {-11000, -12000},
                               canvas.paper());
    canvas.select(0);
    canvas.moveItem = [&](QRect rect, double) {
      scene.elements[1].rect = rect;
    };
    auto downAt = [&](QPointF pt) {
      QMouseEvent event(QEvent::MouseButtonPress, pt, pt, Qt::LeftButton,
                        Qt::LeftButton, Qt::NoModifier);
      canvas.mousePressEvent(&event);
    };
    auto moveTo = [&](QPointF pt) {
      QMouseEvent event(QEvent::MouseMove, pt, pt, Qt::NoButton, Qt::LeftButton,
                        Qt::NoModifier);
      canvas.mouseMoveEvent(&event);
    };
    downAt(two);
    moveTo(at(216000, 104000));
    require(canvas.ghost.topLeft() == QPoint(180000, 60000) &&
                canvas.matches.x.lines.size() == 2 &&
                !canvas.matches.y.lines.empty(),
            "Equal spacing and edge snap");
    canvas.grab().save("snap.png");
    canvas.keyPressEvent(&escape);
    require(!canvas.ghost.isValid() && canvas.matches.x.lines.empty() &&
                scene.bounds(-2).x() == 142000,
            "Escape clears preview");
    canvas.objectSnap = false;
    downAt(two);
    moveTo(at(216000, 104000));
    require(canvas.ghost.x() == 181000 && !canvas.matches.y.lines.empty(),
            "Guide-only mode");
    canvas.cancel();
    canvas.objectSnap = true;
    canvas.smartGuides = false;
    drag(two, at(216000, 104000));
    require(scene.bounds(-2).topLeft() == QPoint(180000, 60000),
            "Snap without guide overlay");
    canvas.smartGuides = true;
    canvas.zoomTo(2, canvas.centerPoint());
    app.processEvents();
    auto zoomCenter = at(215000, 105000);
    downAt(zoomCenter);
    moveTo(zoomCenter + QPointF(4, 4));
    require(canvas.ghost.topLeft() == QPoint(180000, 60000),
            "Zoomed four-pixel snap");
    moveTo(zoomCenter + QPointF(8, 8));
    require(canvas.ghost.x() > 181000 && canvas.ghost.y() > 61000,
            "Zoomed eight-pixel release");
    canvas.cancel();
    canvas.fit();
    app.processEvents();
    drag(one, one, Qt::ControlModifier);
    require(canvas.many.size() == 2, "Ctrl-click multi-selection");
    QKeyEvent nudge(QEvent::KeyPress, Qt::Key_Right, Qt::ShiftModifier);
    canvas.keyPressEvent(&nudge);
    require(scene.bounds(-1).x() == 31000 && scene.bounds(-2).x() == 181000,
            "Selection nudge");
    scene = translateSelection(scene, canvas.many, {-1000, 0}, canvas.paper());
    canvas.select(-2);
    auto far = smartSnap(smart, 1, {-2}, {181000, 61000, 70000, 90000}, 500);
    require(far.x.lines.empty() && far.y.lines.empty(), "Snap threshold");
    auto near = smartSnap(smart, 1, {-2}, {181000, 61000, 70000, 90000}, 1500);
    require(near.offset() == QPointF(-1000, -1000),
            "Ignore hidden and moving targets");
    auto margins = smartSnap(smart, 1, {-2}, {9100, 10900, 70000, 90000}, 1500);
    require(margins.offset() == QPointF(900, -900), "Margin snap");
    auto edge = canvas.grips(scene.bounds(-2), 0).at(3);
    drag(edge, at(329000, 105000));
    require(scene.bounds(-2).right() == 329999, "Resize snap");
    // Free selections keep independent layers and their original parents.
    scene.elements[1].rect = {180000, 60000, 70000, 90000};
    scene.folders[root] = {"Swatches", 3};
    scene.layer(-1).parent = root;
    auto untouched = scene.bounds(-3);
    canvas.selectIds({-1, -2});
    canvas.resizeSelection = [&](QList<int> ids, QRect target, double degrees) {
      scene = transformArtwork(scene, selectionLeaves(scene, ids), target,
                               degrees, canvas.paper());
    };
    canvas.grab().save("multi-transform.png");
    auto multi = canvas.grips(canvas.groupBox(), 0);
    drag(multi[4], multi[0] + (multi[4] - multi[0]) * .8);
    require(scene.bounds(-1).size() == QSize(56000, 72000) &&
                scene.bounds(-2).x() == 150000 &&
                scene.bounds(-3) == untouched &&
                scene.layer(-1).parent == root && !scene.layer(-2).parent &&
                scene.folders.size() == 1,
            "Free resize changed hierarchy");
    multi = canvas.grips(canvas.groupBox(), 0);
    auto pivot = (multi[0] + multi[4]) / 2;
    drag(multi[8], pivot + QPointF(40, -70), Qt::ShiftModifier);
    require(scene.layer(-1).angle == 30 && scene.layer(-2).angle == 30 &&
                canvas.many.size() == 2 && scene.layer(-3).angle == 0,
            "Free rotation");
    scene.layer(-1).locked = true;
    require(canvas.grip(canvas.grips(canvas.groupBox(), 0)[4]) < 0,
            "Locked multi selection handles");
    scene.layer(-1).locked = false;
    auto independent = copyArtwork(scene, {-1, -2});
    auto duplicate = pasteArtwork(independent, scene, canvas.paper(), false);
    require(duplicate.ids.size() == 2 && duplicate.sheet.folders.size() == 1 &&
                !duplicate.sheet.layer(duplicate.ids.first()).parent,
            "Loose copies created a folder");

    Book album;
    auto photoId = album.add("portrait.png", bytes);
    auto &page = album.sheets[1];
    page.folders[root] = {"Card", 2};
    page.folders[root + 1] = {"Type", 3, false, false, 0, root};
    page.frames.append(
        Frame{photoId, {20000, 45000, 140000, 130000}, .3, .7, 1.75});
    page.frames[0].caption = "Portrait";
    page.layer(1).parent = root;
    page.elements.append(Element{0,
                                 {180000, 65000, 195000, 60000},
                                 "Garden party",
                                 QColor("#245246"),
                                 41.5});
    page.layer(-1).parent = root + 1;
    page.elements[0].font.weight = 500;
    QTextCharFormat emphasis;
    emphasis.setFontItalic(true);
    page.elements[0].runs.append({7, 5, emphasis});
    page.elements.append(
        Element{7, {180000, 135000, 200000, 5000}, "", Qt::red, .75});
    page.layer(-2).parent = root;
    auto group = copyArtwork(page, {root, root + 1, -1});
    require(group.roots == QList<int>{root}, "Duplicate selection roots");
    page.elements.first().text = "Later change";
    auto &cover = album.sheets[0];
    cover.folders[root] = {"Existing", 2};
    QRect coverPaper(0, 0, album.width, album.height);
    bool refused = false;
    try {
      pasteArtwork(group, cover, coverPaper, true);
    } catch (const std::exception &) {
      refused = true;
    }
    require(refused && cover.frames.empty(),
            "Paste in place should not move artwork");
    auto pasted = pasteArtwork(group, cover, coverPaper, false);
    cover = pasted.sheet;
    require(pasted.reduced && pasted.ids.size() == 1 &&
                pasted.ids.first() != root && cover.folders.size() == 3 &&
                cover.frames.size() == 1 &&
                cover.frames[0].id != page.frames[0].id &&
                cover.frames[0].asset == photoId &&
                cover.frames[0].zoom == 1.75 &&
                cover.frames[0].caption == "Portrait",
            "Photo paste or folder remap");
    int title = cover.elements.first().type == 0 ? -1 : -2;
    require(cover.elements[-title - 1].text == "Garden party" &&
                cover.ancestors(cover.layer(title)).size() == 2 &&
                cover.elements[-title - 1].runs.first().format.fontItalic(),
            "Clipboard snapshot");
    auto placed = pasteArtwork(group, Spread(), canvas.paper(), true);
    require(placed.sheet.frames.first().rect == page.frames.first().rect &&
                placed.sheet.elements.size() == 2 && !placed.reduced,
            "Exact position paste");
    SharedChanges bulk;
    bulk.typeSize = 28.25;
    bulk.stroke = .35;
    bulk.zoom = 2.5;
    bulk.color = QColor("#951c54");
    bulk.opacity = 79;
    auto changed = changeArtwork(page, selectionLeaves(page, {root}), bulk);
    require(changed.elements.first().points == 28.25 &&
                changed.elements.last().points == .35 &&
                changed.frames.first().zoom == 2.5 &&
                changed.frames.first().x == .3 &&
                changed.frames.first().fade.start == 79 &&
                changed.elements.first().font.weight == 500 &&
                changed.elements.first().runs.first().format.fontItalic(),
            "Mixed properties");
    QTimer::singleShot(180, [] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;
      for (auto check : dialog->findChildren<QCheckBox *>())
        if (check->text() == "Uniform opacity")
          check->click();
      for (auto field : dialog->findChildren<QDoubleSpinBox *>())
        if (field->decimals() == 0)
          field->setValue(65);
      dialog->grab().save("batch-properties.png");
      dialog->accept();
    });
    auto batch = selectionDialog(nullptr, album, 1, {1, -1, -2});
    require(batch && batch->frames.first().fade.start == 65 &&
                batch->elements.last().fade.start == 65 &&
                batch->elements.first().points == 41.5 &&
                batch->elements.last().points == .75 &&
                batch->frames.first().zoom == 1.75,
            "Preserve unchecked properties");
    album.sheets[1] = *batch;
    album.save("clipboard.ophoto");
    auto pastedAlbum = Book::open("clipboard.ophoto");
    require(pastedAlbum.sheets[0].folders.size() == 3 &&
                pastedAlbum.sheets[0].frames[0].zoom == 1.75,
            "Clipboard round trip");
    pastedAlbum.proof("clipboard.pdf", true);
    Book other;
    auto snapshot = captureArtwork(album, 1, {root});
    importPhotosFromClip(other, snapshot);
    other.assets[photoId].name = "Keep me.png";
    importPhotosFromClip(other, snapshot);
    require(other.order.size() == 1 && other.assets[photoId].bytes == bytes &&
                other.assets[photoId].name == "Keep me.png",
            "Cross-album photo deduplication");
    other.sheets[1] = pasteArtwork(snapshot, other.sheets[1],
                                   {0, 0, other.span(1), other.height}, true)
                          .sheet;
    other.save("transfer.ophoto");
    auto destination = Book::open("transfer.ophoto");
    require(destination.sheets[1].frames[0].id !=
                    album.sheets[1].frames[0].id &&
                destination.sheets[1].folders.size() == 2,
            "Cross-album nested paste");
    auto designCopy = makeTemplate(album);
    designCopy.save("card.otemplate");
    auto cardLayout = Book::open("card.otemplate");
    require(cardLayout.order.size() == 1 &&
                !cardLayout.assets.contains(photoId) &&
                cardLayout.assets.first().placeholder() &&
                cardLayout.sheets[1].frames.first().caption.isEmpty() &&
                cardLayout.check().join(" ").contains("replace template photo"),
            "Sanitized template");
    auto originalId = destination.sheets[1].id;
    applyTemplate(destination, 1, cardLayout, 1);
    require(destination.sheets[1].id == originalId &&
                destination.sheets[1].frames[0].asset == photoId &&
                destination.sheets[1].frames[0].zoom == 1,
            "Template refills");
    Book emptyBook;
    applyTemplate(emptyBook, 1, cardLayout, 1);
    require(emptyBook.assets.first().placeholder(), "Empty sheet placeholders");
    refused = false;
    try {
      applyTemplate(emptyBook, 0, cardLayout, 1);
    } catch (...) {
      refused = true;
    }
    require(refused, "Reject incompatible template");
    Book filling = cardLayout;
    auto wide = filling.add("wide.png", bytes);
    QImage vertical(150, 300, QImage::Format_RGB32);
    vertical.fill(Qt::blue);
    QByteArray portraitBytes;
    QBuffer verticalBuffer(&portraitBytes);
    verticalBuffer.open(QIODevice::WriteOnly);
    vertical.save(&verticalBuffer, "PNG");
    auto tall = filling.add("tall.png", portraitBytes);
    filling.sheets[1].frames[0].rect = {10000, 20000, 60000, 120000};
    filling.sheets[0].locked = true;
    auto planned = planFill(filling, -1, {wide, tall, tall}, true);
    require(planned.empty == 2 && planned.protectedCount == 1 &&
                planned.changes.size() == 1 &&
                planned.changes.first().asset == tall,
            "Best fit and locked cover");
    applyFill(filling, planned);
    filling.sheets[0].locked = false;
    require(planFill(filling, 0, {tall}, false).changes.empty(),
            "Exclude used photos");
    require(planFill(filling, 0, {tall}, false, false).changes.size() == 1,
            "Explicit reuse");
    filling.sheets[0].frames[0].pinned = true;
    require(planFill(filling, -1, {wide}, false).changes.empty(),
            "Protected placeholder");
    auto previous = filling.sheets[1].frames[0].rect;
    auto newIds = placePhotos(filling, 1, 0, {419999, 209999}, {wide, tall});
    require(newIds.size() == 2 &&
                filling.sheets[1].frames[0].rect == previous &&
                filling.sheets[1].frames[1].rect.left() >= filling.width,
            "Free placement");
    auto placedId = filling.sheets[1].frames[0].id;
    placePhotos(filling, 1, 1, {}, {wide});
    require(filling.sheets[1].frames[0].asset == wide &&
                filling.sheets[1].frames[0].id == placedId,
            "Replace in place");
    filling.check();
    Canvas surface;
    surface.book = &filling;
    surface.resize(850, 500);
    surface.show();
    surface.grab();
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(QDir::current().filePath("test.png"))});
    bool received = false;
    surface.dropPhotos = [&](int target, QPoint, QStringList paths) {
      received = target == 1 && paths.size() == 1;
      return received;
    };
    auto dropPoint = surface.view.map(previous.center());
    QDragEnterEvent enter(dropPoint, Qt::CopyAction, &mime, Qt::LeftButton,
                          Qt::NoModifier);
    surface.dragEnterEvent(&enter);
    QDragMoveEvent movePhoto(dropPoint, Qt::CopyAction, &mime, Qt::LeftButton,
                             Qt::NoModifier);
    surface.dragMoveEvent(&movePhoto);
    require(enter.isAccepted() && movePhoto.isAccepted() && surface.hoverPhoto,
            "Drop highlight");
    QDropEvent dropPhoto(dropPoint, Qt::CopyAction, &mime, Qt::LeftButton,
                         Qt::NoModifier);
    surface.dropEvent(&dropPhoto);
    require(received && dropPhoto.isAccepted() && !surface.hoverPhoto,
            "Drop target");
    filling.sheets[1].frames[0].pinned = true;
    surface.dragMoveEvent(&movePhoto);
    require(!movePhoto.isAccepted(), "Pinned drop refused");
    Book photos;
    photos.add("wide.png", bytes);
    photos.add("tall.png", portraitBytes);
    auto &frames = photos.sheets[1].frames;
    frames << Frame{wide, {20000, 30000, 140000, 140000}, .5, .5, 1, "First"}
           << Frame{tall, {250000, 30000, 140000, 140000}, .4, .6, 2, "Second"};
    frames[0].layer.angle = 15;
    frames[0].layer.shear = .15;
    frames[0].fade.start = 75;
    auto stable = frames[0].id;
    canvas.book = &photos;
    canvas.select(0);
    canvas.fit();
    canvas.grab();
    auto framePoint = [&](int n, QPointF local) {
      const auto &f = frames.at(n);
      return canvas.view.map(rotation(f.rect, f.layer.angle, f.layer.shear)
                                 .map(QPointF(f.rect.topLeft()) + local));
    };
    auto firstCenter = framePoint(0, {70000, 70000});
    auto secondCenter = framePoint(1, {70000, 70000});
    int swaps = 0, commits = 0;
    canvas.swapPhotos = [&](int a, int b) {
      swapFramePhotos(photos.sheets[1], a, b);
      ++swaps;
    };
    canvas.setSwap(true);
    drag(firstCenter, secondCenter);
    require(swaps == 1 && frames[0].asset == tall && frames[0].zoom == 2 &&
                frames[0].caption == "Second" && frames[0].id == stable &&
                frames[0].fade.start == 75 && frames[0].layer.angle == 15 &&
                frames[1].asset == wide,
            "Swap photo contents only");
    frames[1].pinned = true;
    drag(firstCenter, secondCenter, Qt::AltModifier | Qt::ShiftModifier);
    require(swaps == 1, "Pinned target swap");
    frames[1].pinned = false;
    drag(secondCenter, firstCenter, Qt::AltModifier | Qt::ShiftModifier);
    require(swaps == 2 && frames[0].asset == wide, "Modifier swap");
    canvas.commitCrop = [&](int id, Frame f) {
      frames[id - 1] = f;
      ++commits;
    };
    QMouseEvent begin(QEvent::MouseButtonDblClick, firstCenter, firstCenter,
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    canvas.mouseDoubleClickEvent(&begin);
    require(canvas.cropDraft && canvas.cropImage.width() == 1600,
            "Crop photo detail");
    auto cursorPoint = framePoint(0, {35000, 35000});
    QWheelEvent wheelEvent(cursorPoint, cursorPoint, {}, QPoint(0, 120),
                           Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase,
                           false);
    canvas.wheelEvent(&wheelEvent);
    require(canvas.zoom == 1 && qAbs(canvas.cropDraft->zoom - 1.12) < .001 &&
                qAbs(canvas.cropDraft->y - .25) < .001,
            "Cursor anchored crop zoom");
    drag(firstCenter, framePoint(0, {90000, 70000}));
    require(canvas.cropDraft->x < .45 && qAbs(canvas.cropDraft->y - .25) < .001,
            "Local drag on transformed photo");
    canvas.keyPressEvent(&escape);
    require(!canvas.cropDraft && frames[0].zoom == 1 && commits == 0,
            "Cancel crop");
    canvas.beginCrop(1);
    canvas.centerZoom(12);
    drag(firstCenter, framePoint(0, {-2000000, 2000000}));
    require(canvas.cropDraft->zoom == 10 && canvas.cropDraft->x == 1 &&
                canvas.cropDraft->y == 0,
            "Crop bounds");
    canvas.resetCrop();
    canvas.centerZoom(2);
    QKeyEvent acceptCrop(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    canvas.keyPressEvent(&acceptCrop);
    require(commits == 1 && frames[0].zoom == 2 && frames[0].x == .5 &&
                frames[0].y == .5,
            "Commit once");
    auto asTemplate = makeTemplate(photos);
    canvas.book = &asTemplate;
    canvas.beginCrop(1);
    require(!canvas.cropDraft, "Placeholder crop");
    photos.save("photo-edit.ophoto");
    require(Book::open("photo-edit.ophoto").sheets[1].frames[0].zoom == 2,
            "Crop round trip");
    for (int n = 1; n <= 12; ++n)
      for (int cols = 0; cols <= 6; ++cols) {
        QList<QSize> sizes;
        for (int j = 0; j < n; ++j)
          sizes << (j % 2 ? QSize(1600, 800) : QSize(600, 900));
        QRect page(125000, 0, 125000, 180000);
        auto tiles = masonryGrid(page, sizes, cols, 5000, 1800);
        require(tiles.size() == n, "Masonry count");
        for (int j = 0; j < n; ++j) {
          require(page.adjusted(5000, 5000, -5000, -5000).contains(tiles[j]),
                  "Masonry bounds");
          for (int k = 0; k < j; ++k)
            require(!tiles[j]
                         .adjusted(-1799, -1799, 1799, 1799)
                         .intersects(tiles[k]),
                    "Masonry gap");
        }
      }
    {
      Book smart;
      smart.add("wide.png", bytes);
      smart.add("tall.png", portraitBytes);
      smart.assets[wide].favorite = true;
      for (int page : {0, 1}) {
        for (int n = 1; n <= (page ? 24 : 12); ++n) {
          auto &spread = smart.sheets[page];
          spread.frames << Frame{n % 3 ? wide : tall};
          spread.title = "In bloom";
          auto ranked = suggestions(smart, page);
          if (n == 8 || n == 12) {
            spread.priority = LayoutPriority::LeastCrop;
            auto natural = suggestions(smart, page);
            require(natural.first().fit >= ranked.first().fit,
                    "Least crop priority");
            for (const auto &option : natural)
              require(option.fit <= natural.first().fit, "Largest fit first");
            spread.priority = LayoutPriority::Favourites;
            auto star = suggestions(smart, page);
            require(star.first().sheet.priority == LayoutPriority::Favourites,
                    "Feature favourites");
            spread.priority = LayoutPriority::Balanced;
          }
          require(ranked.size() >= 2 && ranked.size() <= 5, "Choice count");
          double last = -1;
          for (const auto &choice : ranked) {
            require(choice.cost >= last && choice.fit > 0 && choice.fit <= 100,
                    "Rank order");
            last = choice.cost;
            QList<QRect> previous;
            for (int j = 0; j < n; ++j) {
              auto &photo = choice.sheet.frames.at(j);
              auto r = photo.rect;
              require(photo.id == spread.frames.at(j).id &&
                          QRect(0, 0, smart.span(page),
                                smart.height - smart.height / 6)
                              .contains(r) &&
                          (r.right() < smart.width || r.x() >= smart.width),
                      "Frame identity, title and fold");
              for (auto box : previous)
                require(!box.intersects(r), "Overlapping smart frames");
              previous << r;
            }
          }
        }
      }
      for (int page : {0, 1}) {
        smart.sheets[page].reflow = true;
        reflowSheet(smart, page);
      }
      auto &sp = smart.sheets[1];
      sp.frames[0].caption = "First";
      sp.frames[0].zoom = 1.5;
      sp.frames[0].pinned = true;
      bool blocked = false;
      try {
        suggestions(smart, 1);
      } catch (...) {
        blocked = true;
      }
      require(blocked, "Pin protection");
      sp.frames[0].pinned = false;
      sp.frames.removeLast();
      sp.priority = LayoutPriority::LeastCrop;
      reflowSheet(smart, 1);
      auto added = suggestions(smart, 1, {wide});
      require(added[0].sheet.frames.size() == 24 &&
                  smart.sheets[1].frames.size() == 23,
              "Non-destructive proposal");
      smart.save("flow.ophoto");
      auto loaded = Book::open("flow.ophoto");
      require(loaded.sheets[1].reflow &&
                  loaded.sheets[1].priority == LayoutPriority::LeastCrop &&
                  loaded.sheets[1].frames[0].caption == "First" &&
                  loaded.sheets[1].frames[0].zoom == 1.5,
              "Reflow round trip");
    }
    Book layouts;
    layouts.add("wide.png", bytes);
    layouts.add("tall.png", portraitBytes);
    auto acceptLayout = [](QString file) {
      QTimer::singleShot(150, [file] {
        auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dlg)
          return;
        dlg->grab().save(file);
        auto apply =
            dlg->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
        if (apply->isEnabled())
          apply->click();
        else
          dlg->reject();
      });
    };
    acceptLayout("wide-layout.png");
    require(layoutPicker(nullptr, layouts, 1, {wide}, 1) &&
                layouts.sheets[1].frames.size() == 1 &&
                layouts.sheets[1].frames.first().rect ==
                    QRect(0, 0, 420000, 210000),
            "Edge-to-edge spread");
    layouts.sheets[1].frames[0].pinned = true;
    bool prevented = false;
    try {
      photoLayout(layouts, 1, 0, {Frame{tall}}, true, 0, 0, 0);
    } catch (...) {
      prevented = true;
    }
    require(prevented, "Full spread respects pinning");
    layouts.sheets[1].frames[0].pinned = false;
    acceptLayout("masonry-layout.png");
    require(layoutPicker(nullptr, layouts, 1,
                         {wide, tall, wide, tall, wide, tall, wide, tall, wide},
                         2),
            "Masonry dialog");
    const auto &tiles = layouts.sheets.at(1).frames;
    require(tiles.size() == 9 &&
                tiles[0].rect.height() != tiles[1].rect.height(),
            "Mixed masonry");
    for (int n = 0; n < 9; ++n)
      require(n < 5 ? tiles[n].rect.right() < layouts.width
                    : tiles[n].rect.left() >= layouts.width,
              "Masonry fold safety");
    auto rightOnly = photoLayout(layouts, 1, 2, {Frame{wide}, Frame{tall}},
                                 false, 2, 3000, 1500);
    require(rightOnly.frames.size() == 7 &&
                rightOnly.frames[0].id == tiles[0].id,
            "Keep opposite page");
    layouts.save("masonry.ophoto");
    require(Book::open("masonry.ophoto").sheets[1].frames.size() == 9,
            "Masonry round trip");
    for (int style = 1; style < gridNames.size(); ++style)
      for (int n = 1; n <= 12; ++n)
        for (int variant = 0; variant < 4; ++variant)
          for (QRect area :
               {QRect(210000, 0, 210000, 210000), QRect(0, 0, 420001, 210003),
                QRect(0, 0, 150000, 240000)}) {
            int margin = variant % 2 ? 0 : 4500;
            auto cells = creativeGrid(area, n, GridStyle(style), margin,
                                      variant ? 2600 : 0, variant);
            require(cells.size() == n, "Creative count");
            QList<QPolygonF> outlines;
            for (auto cell : cells) {
              require(area.adjusted(margin, margin, -margin, -margin)
                          .contains(cell.rect),
                      "Creative trim");
              Frame f;
              f.rect = cell.rect;
              f.mask = cell.mask;
              auto polygon = f.outline();
              auto center = QPointF();
              for (auto p : polygon)
                center += p;
              center /= polygon.size();
              require(polygon.containsPoint(center, Qt::OddEvenFill),
                      "Empty tile");
              for (const auto &other : outlines)
                require(!other.containsPoint(center, Qt::OddEvenFill),
                        "Overlapping tiles");
              outlines << polygon;
            }
          }
    Book geo;
    geo.add("wide.png", bytes);
    geo.add("tall.png", portraitBytes);
    acceptLayout("creative-layout.png");
    require(layoutPicker(nullptr, geo, 1,
                         {wide, tall, wide, tall, wide, tall, wide, tall}, 3),
            "Creative dialog");
    const auto &slices = geo.sheets.at(1).frames;
    require(slices.size() == 8 && slices.first().mask.size() > 70,
            "Circle slices");
    geo.save("shapes.ophoto");
    auto restoredShapes = Book::open("shapes.ophoto");
    require(restoredShapes.sheets[1].frames[0].mask == slices.first().mask &&
                makeTemplate(restoredShapes).sheets[1].frames[0].mask ==
                    slices.first().mask,
            "Creative round trip");
    swapFramePhotos(restoredShapes.sheets[1], 1, 2);
    require(restoredShapes.sheets[1].frames[0].asset == tall &&
                restoredShapes.sheets[1].frames[0].mask == slices.first().mask,
            "Swap keeps slice");
    QImage proofGrid(840, 420, QImage::Format_RGB32);
    QPainter proofPainter(&proofGrid);
    proofPainter.scale(.002, .002);
    geo.draw(proofPainter, 1, false);
    proofPainter.end();
    require(proofGrid.pixelColor(300, 120).lightness() < 50 &&
                proofGrid.pixelColor(380, 30).lightness() > 200,
            "Slice rendering");
    Canvas shaped;
    shaped.book = &geo;
    shaped.resize(950, 550);
    shaped.show();
    shaped.grab();
    require(shaped.hit(shaped.view.map(QPointF(150000, 60000)), true) == 1 &&
                !shaped.hit(shaped.view.map(QPointF(190000, 15000)), true) &&
                !shaped.hit(shaped.view.map(QPointF(105000, 105000)), true),
            "Shape hit testing");
    require(photoLayout(geo, 1, 0, {slices.first()}, true, 0, 0, 0)
                .frames.first()
                .mask.isEmpty(),
            "Reset mask on full spread");
    Book customBook = geo;
    auto chooseCustom = [](bool edit) {
      QTimer::singleShot(120, [edit] {
        auto dialog =
            qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog)
          return;
        for (auto button : dialog->findChildren<QToolButton *>())
          if (button->text() == "Custom")
            button->click();
        auto label = dialog->findChild<QLabel *>("gridPreview");
        if (!label) {
          dialog->reject();
          return;
        }
        if (edit) {
          auto moveHandle = [&](double u, double v, QPointF delta) {
            auto size = label->pixmap().deviceIndependentSize();
            QPointF a(label->width() * .5 + (u - .5) * size.width(),
                      label->height() * .5 + (v - .5) * size.height()),
                b = a + delta;
            QMouseEvent down(QEvent::MouseButtonPress, a, a, Qt::LeftButton,
                             Qt::LeftButton, Qt::NoModifier);
            QMouseEvent move(QEvent::MouseMove, b, b, Qt::NoButton,
                             Qt::LeftButton, Qt::NoModifier);
            QMouseEvent up(QEvent::MouseButtonRelease, b, b, Qt::LeftButton,
                           Qt::NoButton, Qt::NoModifier);
            for (auto event : {&down, &move, &up})
              QApplication::sendEvent(label, event);
          };
          moveHandle(.25, .27, {26, 0});
          for (auto button : dialog->findChildren<QPushButton *>())
            if (button->text() == "Undo")
              button->click();
          moveHandle(.25, .27, {16, 0});
          moveHandle(.75, .5, {-33, 22});
          for (auto name : {"Reset", "Undo"})
            for (auto button : dialog->findChildren<QPushButton *>())
              if (button->text() == name)
                button->click();
          dialog->grab().save("custom-grid.png");
        }
        auto apply = dialog->findChild<QDialogButtonBox *>()->button(
            QDialogButtonBox::Ok);
        if (apply->isEnabled())
          apply->click();
        else
          dialog->reject();
      });
    };
    chooseCustom(true);
    require(layoutPicker(nullptr, customBook, 1, {}, 3), "Custom grid dialog");
    auto edited = customBook.sheets[1].frames;
    require(edited[0].cell && edited[0].cell->corners[1].x() > .52 &&
                edited[0].cell->corners[1].x() < .57 &&
                edited[0].cell->corners[1] == edited[1].cell->corners[0] &&
                edited[4].cell->corners[2].y() > .53,
            "Divider, undo and shared corner");
    makeTemplate(customBook).save("grid17.otemplate");
    auto loadedGrid = Book::open("grid17.otemplate");
    chooseCustom(false);
    require(layoutPicker(nullptr, loadedGrid, 1, {}, 3) &&
                loadedGrid.sheets[1].frames[4].outline() == edited[4].outline(),
            "Reopen custom template");
    Book leftBook, rightBook;
    leftBook.add("wide.png", bytes);
    rightBook.add("tall.png", portraitBytes);
    leftBook.sheets[1].frames << photos.sheets[1].frames[0];
    rightBook.sheets[1].frames << photos.sheets[1].frames[1];
    auto leftId = leftBook.sheets[1].frames[0].id;
    auto wrong = leftBook;
    wrong.assets[wide].bytes = "invalid";
    bool failedImport = false;
    try {
      swapAcross(wrong, 1, 1, rightBook, 1, 1);
    } catch (...) {
      failedImport = true;
    }
    require(failedImport && wrong.order.size() == 1 &&
                rightBook.order.size() == 1 &&
                rightBook.sheets[1].frames[0].asset == tall,
            "Atomic import");
    swapAcross(leftBook, 1, 1, rightBook, 1, 1);
    require(leftBook.order.size() == 2 && rightBook.order.size() == 2 &&
                leftBook.sheets[1].frames.first().asset == tall &&
                rightBook.sheets[1].frames.first().asset == wide &&
                leftBook.sheets[1].frames.first().id == leftId,
            "Swap across albums");
    leftBook.sheets.insert(2, rightBook.sheets[1]);
    leftBook.sheets.insert(3, Spread{});
    auto spreadId = leftBook.sheets[1].id;
    swapAcross(leftBook, 1, 1, leftBook, 2, 1);
    require(leftBook.sheets[1].frames.first().asset == wide &&
                leftBook.sheets[2].frames.first().asset == tall,
            "Swap across sheets");
    leftBook.sheets[2].locked = true;
    require(!canMoveSpread(leftBook, 1, 3) && !canMoveSpread(leftBook, 2, 1) &&
                !canMoveSpread(leftBook, 1, 0) &&
                !canMoveSpread(leftBook, 3, 4),
            "Fixed spread boundaries");
    leftBook.sheets[2].locked = false;
    SpreadList strip;
    strip.resize(290, 500);
    for (int i = 0; i < 5; ++i)
      strip.addItem(QString::number(i));
    strip.movable = [&](int a, int b) { return canMoveSpread(leftBook, a, b); };
    strip.show();
    app.processEvents();
    auto atRow = [&](int i) { return strip.visualItemRect(strip.item(i)); };
    require(strip.destination(1, atRow(3).bottomLeft()) == 3 &&
                strip.destination(3, atRow(1).topLeft()) == 1 &&
                strip.destination(1, atRow(0).topLeft()) < 0,
            "Insertion line mapping");
    strip.reorder = [&](int a, int b) { moveSpread(leftBook, a, b); };
    auto sendDrag = [&](QEvent::Type type, QPoint point) {
      QMouseEvent event(
          type, point, strip.viewport()->mapToGlobal(point),
          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
          Qt::NoModifier);
      QApplication::sendEvent(strip.viewport(), &event);
    };
    auto dropAt = atRow(3).center() + QPoint(0, 4);
    sendDrag(QEvent::MouseButtonPress, atRow(1).center());
    sendDrag(QEvent::MouseMove, dropAt);
    strip.grab().save("reorder14.png");
    sendDrag(QEvent::MouseButtonRelease, dropAt);
    require(leftBook.sheets[3].id == spreadId, "Drag spread");
    leftBook.save("sorted.ophoto");
    require(Book::open("sorted.ophoto").sheets[3].id == spreadId,
            "Spread order persists");
    Flipbook reader(nullptr, photos, 0);
    reader.resize(920, 620);
    reader.show();
    app.processEvents();
    reader.go(-1);
    require(reader.index() == 0, "Front boundary");
    reader.go(1);
    QEventLoop waitTurn;
    QTimer::singleShot(145, &waitTurn, &QEventLoop::quit);
    waitTurn.exec();
    reader.grab().save("flipping.png");
    reader.go(2);
    reader.go(100);
    require(reader.index() == 2, "Back boundary");
    reader.go(1, false);
    reader.grab().save("spread-preview.png");
    QKeyEvent homeKey(QEvent::KeyPress, Qt::Key_Home, Qt::NoModifier);
    QApplication::sendEvent(&reader, &homeKey);
    require(reader.index() == 0, "Go to front cover");
    auto speed = reader.findChild<QComboBox *>();
    speed->setCurrentIndex(0);
    for (auto toggle : reader.findChildren<QCheckBox *>())
      toggle->setChecked(false);
    reader.setPlaying(true);
    reader.grab().save("show14.png");
    auto tick = [&] {
      QEventLoop loop;
      QTimer::singleShot(2250, &loop, &QEventLoop::quit);
      loop.exec();
    };
    tick();
    require(reader.index() == 1 && reader.isPlaying(), "Slideshow advance");
    reader.setPlaying(false);
    tick();
    require(reader.index() == 1 && !reader.isPlaying(), "Slideshow pause");
    reader.setPlaying(true);
    reader.go(2, false);
    tick();
    require(reader.index() == 2 && !reader.isPlaying(),
            "Stop after back cover");
    for (auto toggle : reader.findChildren<QCheckBox *>())
      if (toggle->text() == "Loop")
        toggle->setChecked(true);
    reader.setPlaying(true);
    require(reader.index() == 0, "Replay");
    reader.go(2, false);
    tick();
    require(reader.index() == 0 && reader.isPlaying(),
            "Loop from back to front");
    QApplication::sendEvent(&reader, &escape);
    require(!reader.isVisible(), "Exit preview");
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
