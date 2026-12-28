#include "decor.h"
#include "tools_ui.h"
#include "workspace_style.h"
#include <QtWidgets>
namespace {
QStringList categories = {"Backgrounds", "Textures", "Photo masks",
                          "Frames",      "Borders",  "Clipart"};
QIcon sample(Art role, int id, QColor accent, QColor paper) {
  QPixmap pix(284, 190);
  pix.fill(paper);
  QPainter p(&pix);
  p.scale(2, 2);
  QRectF r(0, 0, 142, 95);
  if (role == Art::Mask || role == Art::Motif)
    r = QRectF(35, 12, 72, 72);
  if (role == Art::Trim) {
    r = QRectF(12, 9, 118, 77);
    p.setClipRect(r);
    p.fillRect(r, QColor("#233d44"));
    p.setBrush(QColor("#547575"));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QRectF(40, 46, 105, 39));
    p.setBrush(QColor("#f8da9e"));
    p.drawEllipse(QPointF(43, 32), 9, 9);
    if (accent.lightness() < 120)
      accent = QColor("#f5d195");
  }
  // Show the corner detail at a readable size, with the full border in the
  // proof.
  if (role == Art::Border)
    r = QRectF(0, 0, 520, 520);
  drawDecor(p, r, role, {id, accent, role == Art::Texture ? 65 : 100});
  p.end();
  pix.setDevicePixelRatio(2);
  QIcon icon(pix);
  icon.addPixmap(pix, QIcon::Selected);
  return icon;
}
class Proof : public QLabel {
public:
  std::function<void()> updateImage;
  void resizeEvent(QResizeEvent *ev) override {
    QLabel::resizeEvent(ev);
    if (updateImage)
      updateImage();
  }
};
} // namespace
bool assetGallery(QWidget *parent, Book &album, int index, QList<int> keys) {
  require(!album.sheets[index].locked,
          "Unlock this sheet to use wedding assets.");
  QDialog d(parent);
  d.setWindowTitle("Wedding design assets");
  d.resize(fitDialogSize(&d, {1150, 720}));
  bool dark = studioDark(parent);
  QString css = R"(
 QDialog{background:BG;color:INK}
 QLabel,QCheckBox{color:INK}
 QLabel#headline{font-size:22px;font-weight:600}
 QLabel#sub{font-size:16px;font-weight:600}
 QLabel#proof{background:PROOF;border-radius:8px}
 QTabBar::tab{padding:10px 14px;color:MUTED;background:transparent;border-bottom:2px solid BORDER}
 QTabBar::tab:selected{color:ACCENT;border-bottom:3px solid ACCENT_LINE;font-weight:bold}
 QLineEdit,QPushButton,QComboBox,QSpinBox{background:SURFACE;border:1px solid BORDER;border-radius:6px;padding:7px 8px;color:INK}
 QPushButton:hover{background:HOVER;color:INK}
 QPushButton#apply{background:#106457;color:white;border:1px solid #106457;font-weight:bold;padding:9px 22px}
 QPushButton#apply:hover{background:#167a6a;color:white}
 QPushButton:disabled,QPushButton#apply:disabled{background:DIS_BG;color:DIS_FG;border:1px solid BORDER}
 QListWidget{background:SURFACE;border-radius:8px;border:1px solid BORDER;outline:0;color:INK;padding:4px}
 QListWidget::item{background:transparent;border:2px solid transparent;border-radius:6px;padding:4px;color:INK}
 QListWidget::item:hover{background:HOVER;border-color:#bc9d72;color:INK}
 QListWidget::item:selected{background:SEL_BG;border-color:ACCENT_LINE;color:SEL_FG}
 )";
  d.setStyleSheet(css.replace("SURFACE", dark ? "#202e39" : "#ffffff")
                      .replace("BG", dark ? "#16222e" : "#f6f4f0")
                      .replace("PROOF", dark ? "#263643" : "#e3e2dd")
                      .replace("BORDER", dark ? "#394957" : "#d7d8d2")
                      .replace("HOVER", dark ? "#2a3f4e" : "#f3ede4")
                      .replace("SEL_BG", dark ? "#17453f" : "#e6f1ec")
                      .replace("SEL_FG", dark ? "#e7f7f2" : "#15483d")
                      .replace("ACCENT_LINE", dark ? "#75dec5" : "#137766")
                      .replace("ACCENT", dark ? "#75dec5" : "#075648")
                      .replace("MUTED", dark ? "#9fb3bd" : "#465852")
                      .replace("DIS_BG", dark ? "#22303b" : "#dddcd7")
                      .replace("DIS_FG", dark ? "#728691" : "#757976")
                      .replace("INK", dark ? "#e3edf1" : "#243831"));
  auto root = new QVBoxLayout(&d);
  root->setContentsMargins(22, 18, 22, 18);
  root->setSpacing(13);
  auto head = new QHBoxLayout;
  root->addLayout(head);
  auto title = new QLabel("Wedding assets");
  title->setObjectName("headline");
  head->addWidget(title);
  head->addStretch();
  QLineEdit search;
  search.setPlaceholderText("Search all designs");
  search.setClearButtonEnabled(true);
  search.setMinimumWidth(210);
  head->addWidget(&search);
  QCheckBox starred("Favourites");
  head->addWidget(&starred);
  QTabBar tabs;
  tabs.setDrawBase(false);
  for (auto name : categories)
    tabs.addTab(name);
  root->addWidget(&tabs);
  auto body = new QHBoxLayout;
  body->setSpacing(18);
  root->addLayout(body, 1);
  QListWidget cards;
  cards.setObjectName("cards");
  cards.setViewMode(QListView::IconMode);
  cards.setMovement(QListView::Static);
  cards.setResizeMode(QListView::Adjust);
  cards.setSpacing(3);
  cards.setIconSize({142, 95});
  cards.setGridSize({164, 139});
  cards.setMinimumWidth(360);
  cards.setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  body->addWidget(&cards, 5);
  auto side = new QVBoxLayout;
  body->addLayout(side, 4);
  side->setSpacing(12);
  auto row = new QHBoxLayout;
  side->addLayout(row);
  QLabel name;
  name.setObjectName("sub");
  row->addWidget(&name);
  row->addStretch();
  QPushButton fav("☆ Save");
  row->addWidget(&fav);
  Proof proof;
  proof.setObjectName("proof");
  proof.setMinimumSize(300, 164);
  proof.setAlignment(Qt::AlignCenter);
  proof.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
  side->addWidget(&proof, 1);
  QLabel hint;
  hint.setWordWrap(true);
  hint.setMinimumHeight(36);
  side->addWidget(&hint);
  auto form = new QFormLayout;
  side->addLayout(form);
  QComboBox target;
  target.addItems({"Selected photos", "All photos on this sheet"});
  keys.removeIf(
      [&](int k) { return k <= 0 || k > album.sheets[index].frames.size(); });
  if (keys.empty())
    target.setCurrentIndex(1);
  form->addRow("Apply to", &target);
  QComboBox position;
  position.setObjectName("position");
  position.addItems(
      {"Centre", "Top left", "Top right", "Bottom left", "Bottom right"});
  if (album.span(index) > album.width) {
    position.setItemText(0, "Left page centre");
    position.addItem("Right page centre");
  }
  form->addRow("Position", &position);
  auto palette = new QHBoxLayout;
  form->addRow("Colour", palette);
  QPushButton custom("Custom…");
  QSpinBox opacity;
  opacity.setRange(1, 100);
  opacity.setValue(100);
  opacity.setSuffix(" %");
  opacity.setFixedWidth(96);
  auto opacityRow = new QHBoxLayout;
  opacityRow->addWidget(&opacity);
  opacityRow->addStretch();
  form->addRow("Opacity", opacityRow);
  auto footer = new QHBoxLayout;
  root->addLayout(footer);
  QLabel counter;
  counter.setMinimumWidth(172);
  footer->addWidget(&counter);
  footer->addStretch();
  QPushButton reset("Remove"), cancel("Cancel"), apply("Apply design");
  apply.setObjectName("apply");
  for (auto btn : {&reset, &cancel, &apply}) {
    footer->addWidget(btn);
    btn->setAutoDefault(false);
  }
  apply.setDefault(true);
  const auto &theme = themes()[album.sheets[index].theme];
  QColor paper(theme.paper), ink(theme.accent), chosen = paper;
  QSettings prefs("Omega", "PhotobookStudio");
  QStringList saved = prefs.value("designStars").toStringList();
  Book next = album;
  Art role = Art::Paper;
  auto show = [&] {
    proof.setPixmap(thumbnail(next, index, proof.size() - QSize(18, 18)));
  };
  proof.updateImage = show;
  auto preview = [&](bool remove) {
    next = album;
    auto card = cards.currentItem();
    apply.setEnabled(false);
    fav.setEnabled(card);
    reset.setEnabled(false);
    if (!card) {
      name.setText("No matching designs");
      hint.setText("Try another search or turn off Favourites.");
      show();
      return;
    }
    auto id = card->data(Qt::UserRole).toInt();
    role = Art(card->data(Qt::UserRole + 1).toInt());
    name.setText(card->text());
    fav.setText(saved.contains(card->text()) ? "★ Saved" : "☆ Save");
    bool photo = role == Art::Mask || role == Art::Trim;
    form->setRowVisible(&target, photo);
    form->setRowVisible(&position, role == Art::Motif);
    form->setRowVisible(palette, role != Art::Mask);
    form->setRowVisible(opacityRow, role != Art::Mask);
    reset.setVisible(role != Art::Motif);
    reset.setText("Remove " + QStringList{"background", "texture", "mask",
                                          "frame", "border", "clipart"}
                                  .at(int(role)));
    apply.setText(role == Art::Motif ? "Insert clipart" : "Apply design");
    custom.setStyleSheet("border:3px solid " + chosen.name() + ";");
    QList<int> ids = keys;
    if (photo && target.currentIndex()) {
      ids.clear();
      for (int k = 1; k <= album.sheets[index].frames.size(); k++)
        ids << k;
    }
    try {
      decorate(next, index, role, {remove ? 0 : id, chosen, opacity.value()},
               ids);
      if (role == Art::Motif) {
        auto &r = next.sheets[index].elements.last().rect;
        int pos = position.currentIndex(),
            gap = qMin(next.width, next.height) / 16;
        if (pos == 5)
          r.translate(next.width, 0);
        else if (pos)
          r.moveTo(pos % 2 ? gap : next.span(index) - gap - r.width(),
                   pos <= 2 ? gap : next.height - gap - r.height());
      }
      hint.setText(
          photo ? QString("Updates %1 photo frames. Crops stay in place.")
                      .arg(ids.size())
          : role == Art::Motif ? "Adds an editable layer. Drag, resize or "
                                 "rotate it on the canvas."
                               : "Applies to the current sheet. Check text "
                                 "contrast before saving.");
      apply.setEnabled(true);
      reset.setEnabled(true);
    } catch (std::exception &e) {
      hint.setText(QString::fromUtf8(e.what()));
    }
    show();
  };
  auto change = [&] { preview(false); };
  for (QColor c : {ink, paper, QColor("#c69a4a"), QColor("#69243c"),
                   QColor("#0d4d44"), QColor("#182f4c")}) {
    auto chip = new QPushButton;
    chip->setFixedSize(25, 25);
    chip->setToolTip(c.name());
    chip->setAccessibleName("Colour " + c.name());
    chip->setStyleSheet("background:" + c.name() +
                        ";border:1px solid #bbb;border-radius:12px;");
    palette->addWidget(chip);
    QObject::connect(chip, &QPushButton::clicked, &d, [&, c] {
      chosen = c;
      change();
    });
  }
  palette->addWidget(&custom);
  palette->addStretch();
  QObject::connect(&custom, &QPushButton::clicked, &d, [&] {
    auto c = QColorDialog::getColor(chosen, &d, "Asset colour");
    if (c.isValid()) {
      chosen = c;
      change();
    }
  });
  auto select = [&] {
    if (auto item = cards.currentItem()) {
      auto kind = Art(item->data(Qt::UserRole + 1).toInt());
      if (kind != role) {
        role = kind;
        chosen = kind == Art::Paper ? paper : ink;
        QSignalBlocker block(opacity);
        opacity.setValue(kind == Art::Texture ? 20 : 100);
      }
    }
    change();
  };
  auto updateCount = [&] {
    counter.setText(QString("%1 designs   /   %2 saved")
                        .arg(cards.count())
                        .arg(saved.size()));
  };
  auto list = [&] {
    QSignalBlocker block(cards);
    cards.clear();
    QString query = search.text().trimmed();
    for (int i = 0; i < categories.size(); ++i) {
      if (query.isEmpty() && !starred.isChecked() && i != tabs.currentIndex())
        continue;
      auto group = Art(i);
      auto names = designs(group);
      for (int j = 0; j < names.size(); j++) {
        auto text = names[j];
        if (starred.isChecked() && !saved.contains(text))
          continue;
        if (!(categories[i] + " " + text).contains(query, Qt::CaseInsensitive))
          continue;
        auto card = new QListWidgetItem(
            sample(group, j + 1, group == Art::Paper ? paper : ink, paper),
            text, &cards);
        card->setData(Qt::UserRole, j + 1);
        card->setData(Qt::UserRole + 1, i);
        card->setToolTip(categories[i] + "  ·  " + text);
      }
    }
    updateCount();
    cards.setCurrentRow(0);
    select();
  };
  QObject::connect(&tabs, &QTabBar::currentChanged, &d, [&] {
    QSignalBlocker a(search), b(starred);
    search.clear();
    starred.setChecked(false);
    list();
  });
  QObject::connect(&search, &QLineEdit::textChanged, &d, list);
  QObject::connect(&starred, &QCheckBox::toggled, &d, list);
  QObject::connect(&fav, &QPushButton::clicked, &d, [&] {
    if (!cards.currentItem())
      return;
    QString id = cards.currentItem()->text();
    if (!saved.removeAll(id))
      saved << id;
    prefs.setValue("designStars", saved);
    if (starred.isChecked())
      list();
    else {
      updateCount();
      change();
    }
  });
  QObject::connect(&cards, &QListWidget::currentRowChanged, &d, select);
  QObject::connect(&opacity, &QSpinBox::valueChanged, &d, change);
  QObject::connect(&position, &QComboBox::currentIndexChanged, &d, change);
  QObject::connect(&target, &QComboBox::currentIndexChanged, &d, change);
  QObject::connect(&reset, &QPushButton::clicked, &d, [&] {
    preview(true);
    if (apply.isEnabled())
      d.accept();
  });
  QObject::connect(&cancel, &QPushButton::clicked, &d, &QDialog::reject);
  QObject::connect(&apply, &QPushButton::clicked, &d, &QDialog::accept);
  list();
  if (!d.exec())
    return false;
  album = next;
  return true;
}
