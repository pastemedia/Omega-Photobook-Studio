#include "decor.h"
#include "indian.h"
#include "tools_ui.h"
#include <QtWidgets>
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  try {
    Book base;
    auto book = weddingCollection(base, {});
    int count = 0;
    for (auto role : {Art::Paper, Art::Texture, Art::Mask, Art::Trim,
                      Art::Border, Art::Motif}) {
      for (int j = 1; j <= designs(role).size(); j++) {
        count++;
        auto b = book;
        decorate(b, 1, role, {j, QColor("#c5a972"), 72}, {1, 2});
        b.check();
        require(thumbnail(b, 1, {380, 190}).toImage() !=
                    thumbnail(book, 1, {380, 190}).toImage(),
                "Invisible " + designs(role)[j - 1]);
        b.save("asset-check.ophoto");
        auto again = Book::open("asset-check.ophoto");
        require(thumbnail(b, 1, {400, 200}).toImage() ==
                    thumbnail(again, 1, {400, 200}).toImage(),
                "Round trip " + designs(role)[j - 1]);
      }
    }
    require(count == 44, "Catalogue");
    auto &s = book.sheets[1];
    s.frames[1].pinned = true;
    bool blocked = false;
    try {
      decorate(book, 1, Art::Trim, {2}, {1, 2});
    } catch (std::exception &) {
      blocked = true;
    }
    require(blocked && !s.frames.first().trim.style, "Atomic pin protection");
    s.frames[1].pinned = false;
    s.frames[0].cell = GridCell{};
    blocked = false;
    try {
      decorate(book, 1, Art::Mask, {2}, {1});
    } catch (std::exception &) {
      blocked = true;
    }
    require(blocked, "Grid protection");
    s.frames[0].cell.reset();
    for (int j = 0; j < book.sheets.size(); j++) {
      auto &sheet = book.sheets[j];
      sheet.theme = 5 + j % 6;
      auto accent = QColor(themes()[sheet.theme].accent);
      auto paper = QColor(themes()[sheet.theme].paper);
      for (auto &e : sheet.elements)
        e.color = e.type == 0 ? QColor(themes()[sheet.theme].ink) : accent;
      if (j > 0 && j <= 12) {
        decorate(book, j, Art::Motif, {j, accent});
        auto &r = sheet.elements.last().rect;
        r = QRect(16500, sheet.elements.first().rect.y(), 15500, 15500);
      }
      decorate(book, j, Art::Paper, {1 + j % 6, paper});
      decorate(book, j, Art::Texture, {1 + j % 6, accent, 8});
      decorate(book, j, Art::Border, {1 + j % 6, accent});
      for (int k = 1; k <= sheet.frames.size(); k++) {
        decorate(book, j, Art::Trim, {1 + j % 6, accent}, {k});
        if (k == 1)
          decorate(book, j, Art::Mask, {1 + j % 8}, {k});
      }
    }
    book.save("Wedding-Assets.otemplate");
    auto opened = Book::open("Wedding-Assets.otemplate");
    opened.proof("Wedding-Assets.pdf", true);
    QTimer::singleShot(200, [] {
      auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dlg)
        return;
      dlg->resize(1160, 740);
      auto tabs = dlg->findChild<QTabBar *>();
      for (int i = 0; i < 6; i++) {
        tabs->setCurrentIndex(i);
        dlg->grab().save(QString("assets-%1.png").arg(i));
      }
      dlg->findChild<QComboBox *>("position")->setCurrentIndex(4);
      dlg->findChild<QListWidget *>("cards")->setCurrentRow(5);
      dlg->findChild<QPushButton *>("apply")->click();
    });
    require(assetGallery(nullptr, opened, 0, {1}) &&
                opened.sheets[0].elements.last().motif == 6 &&
                opened.sheets[0].elements.last().rect.left() > opened.width / 2,
            "Gallery insertion");
    QTimer::singleShot(150, [] {
      auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (dlg)
        dlg->reject();
    });
    require(!assetGallery(nullptr, opened, 1, {}) &&
                opened.sheets[1].paper.style == 2,
            "Cancel");
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
