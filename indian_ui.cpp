#include "indian.h"
#include "tools_ui.h"
#include "workspace_style.h"
#include <QtWidgets>

namespace {
class ProofLabel : public QLabel {
public:
  std::function<void()> refresh;
  void resizeEvent(QResizeEvent *event) override {
    QLabel::resizeEvent(event);
    if (refresh)
      refresh();
  }
};
QIcon faithful(QPixmap pixmap) {
  QIcon icon(pixmap);
  icon.addPixmap(pixmap, QIcon::Selected);
  return icon;
}
QLabel *section(QString name) {
  auto label = new QLabel(name);
  label->setObjectName("section");
  return label;
}
} // namespace
std::optional<TemplateChoice> indianGallery(QWidget *parent, const Book &album,
                                            int active) {
  QDialog d(parent);
  d.setObjectName("indianGallery");
  d.setWindowTitle("Indian wedding library");
  d.resize(fitDialogSize(&d, {1240, 790}));
  bool dark = studioDark(parent);
  QString css = R"(
 QDialog{background:BG;color:INK}
 QLabel{color:INK;padding:2px}
 QLabel#title{font-size:20px;font-weight:bold}
 QLabel#section{font-weight:bold;letter-spacing:1px;color:SEC;padding:4px}
 QLabel#proof{background:PROOF;border-radius:8px;padding:10px}
 QListWidget{outline:none;background:SURFACE;border:1px solid BORDER;border-radius:8px;padding:4px;color:INK}
 QListWidget::item{background:transparent;border:2px solid transparent;border-radius:5px;padding:5px;color:INK}
 QListWidget::item:hover{background:HOVER;color:INK}
 QListWidget::item:selected{border-color:SEL_BORDER;color:SEL_FG;background:SEL_BG}
 QLineEdit,QComboBox,QDoubleSpinBox{background:SURFACE;border:1px solid BORDER;border-radius:5px;padding:7px;color:INK}
 QPushButton{background:SURFACE;border:1px solid BORDER;color:INK;border-radius:5px;padding:7px 10px}
 QPushButton:hover{background:HOVER;color:INK}
 QPushButton:disabled,QPushButton#start:disabled{color:DIS_FG;background:DIS_BG;border:1px solid BORDER}
 QPushButton#start:enabled{background:#116450;color:white;border:1px solid #116450;font-weight:bold;padding:9px 15px}
 QPushButton#start:enabled:hover{background:#177c64;color:white}
 QCheckBox{color:INK}
 )";
  d.setStyleSheet(css.replace("SURFACE", dark ? "#202e39" : "#ffffff")
                      .replace("BG", dark ? "#16222e" : "#f5f4f1")
                      .replace("PROOF", dark ? "#263643" : "#e4e4e1")
                      .replace("BORDER", dark ? "#394957" : "#deddd7")
                      .replace("SEC", dark ? "#d8b499" : "#5c4742")
                      .replace("HOVER", dark ? "#2a3f4e" : "#f5efea")
                      .replace("SEL_BG", dark ? "#3d2f27" : "#f7ebe1")
                      .replace("SEL_FG", dark ? "#f7e8dc" : "#472e25")
                      .replace("SEL_BORDER", dark ? "#d89c72" : "#9d6747")
                      .replace("DIS_BG", dark ? "#22303b" : "#e5e6e3")
                      .replace("DIS_FG", dark ? "#728691" : "#8b928e")
                      .replace("INK", dark ? "#e3edf1" : "#263b40"));
  auto outer = new QVBoxLayout(&d);
  outer->setContentsMargins(16, 14, 16, 14);
  outer->setSpacing(10);
  auto head = new QHBoxLayout;
  auto title = new QLabel("Indian wedding library");
  title->setObjectName("title");
  head->addWidget(title);
  head->addStretch();
  auto count = new QLabel;
  head->addWidget(count);
  outer->addLayout(head);
  auto body = new QHBoxLayout;
  body->setSpacing(14);
  outer->addLayout(body, 1);
  auto left = new QVBoxLayout;
  body->addLayout(left);
  left->addWidget(section("COLLECTIONS"));
  QListWidget collections;
  collections.setObjectName("collections");
  collections.setFixedWidth(203);
  collections.setIconSize({58, 68});
  collections.setSpacing(2);
  left->addWidget(&collections, 1);
  CollectionSettings settings;
  for (int k = firstIndianTheme; k < themes().size(); ++k) {
    settings.theme = k;
    auto sample = weddingCollection(album, settings);
    auto item = new QListWidgetItem(faithful(thumbnail(sample, 0, {58, 68})),
                                    themes()[k].name, &collections);
    item->setSizeHint({168, 78});
  }
  collections.setCurrentRow(0);
  auto center = new QVBoxLayout;
  body->addLayout(center, 1);
  auto label = new QLabel;
  label->setObjectName("section");
  center->addWidget(label);
  auto preview = new ProofLabel;
  preview->setObjectName("proof");
  preview->setAlignment(Qt::AlignCenter);
  preview->setMinimumSize(220, 150);
  preview->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
  center->addWidget(preview, 1);
  auto description = new QLabel;
  description->setWordWrap(true);
  center->addWidget(description);
  auto controls = new QGridLayout;
  center->addLayout(controls);
  QLineEdit names(settings.names), date(settings.date), heading;
  names.setObjectName("couple");
  heading.setObjectName("chapterTitle");
  for (auto input : {&names, &date, &heading})
    input->setMaxLength(72);
  QComboBox font, shape, layout;
  font.addItems({"Collection font", "Georgia", "Palatino Linotype", "Cambria",
                 "Segoe UI"});
  shape.addItems(
      {"Collection frames", "Rectangles", "Palace arches", "Ovals", "Rounded"});
  layout.addItems({"Signature", "Portrait story", "Mosaic"});
  layout.setObjectName("variation");
  QDoubleSpinBox gap;
  gap.setRange(0, 4);
  gap.setDecimals(1);
  gap.setSingleStep(.1);
  gap.setValue(settings.spacing / 10.);
  gap.setSuffix(" %");
  gap.setToolTip(
      "Space between photographs, as a percentage of the short page edge.");
  auto field = [&](int row, int col, QString text, QWidget *input) {
    controls->addWidget(new QLabel(text), row, 2 * col);
    input->setAccessibleName(text);
    controls->addWidget(input, row, 2 * col + 1);
  };
  field(0, 0, "Couple", &names);
  field(0, 1, "Date / place", &date);
  field(1, 0, "Typeface", &font);
  field(1, 1, "Frames", &shape);
  field(2, 0, "Event title", &heading);
  field(2, 1, "Layout", &layout);
  auto extra = new QHBoxLayout;
  extra->addWidget(new QLabel("Gap"));
  extra->addWidget(&gap);
  auto fill = new QCheckBox("Fill from matching event tags");
  fill->setToolTip(
      "Uses non-rejected photographs from this album in a new tab. Starred "
      "favourites go first. Choose the cover photo manually.");
  extra->addWidget(fill);
  extra->addStretch();
  center->addLayout(extra);
  auto right = new QVBoxLayout;
  body->addLayout(right);
  right->addWidget(section("INCLUDE EVENTS"));
  QListWidget events;
  events.setObjectName("events");
  events.setFixedWidth(251);
  events.setIconSize({88, 48});
  events.setSpacing(1);
  right->addWidget(&events, 1);
  for (int i = 0; i < chapters().size() + 2; ++i) {
    auto item = new QListWidgetItem(&events);
    if (i && i <= chapters().size()) {
      auto name = chapters()[i - 1].name;
      bool optional =
          name == "Pheras" || name == "Anand Karaj" || name == "Nikah";
      item->setCheckState(optional ? Qt::Unchecked : Qt::Checked);
    }
    item->setSizeHint({210, 61});
  }
  events.setCurrentRow(active == 0                         ? 0
                       : active == album.sheets.size() - 1 ? events.count() - 1
                                                           : 4);
  auto toggles = new QHBoxLayout;
  right->addLayout(toggles);
  auto all = new QPushButton("All events"),
       one = new QPushButton("Only selected");
  toggles->addWidget(all);
  toggles->addWidget(one);
  auto buttons = new QHBoxLayout;
  outer->addLayout(buttons);
  auto close = new QPushButton("Cancel");
  auto apply = new QPushButton("Replace current sheet…");
  auto create = new QPushButton("Create album");
  create->setObjectName("start");
  apply->setObjectName("replaceSheet");
  for (auto b : {all, one, apply, close, create})
    b->setAutoDefault(false);
  buttons->addWidget(close);
  buttons->addStretch();
  buttons->addWidget(apply);
  buttons->addWidget(create);
  auto current = [&] { return events.currentRow() - 1; };
  auto chapter = [&] {
    return current() >= 0 && current() < chapters().size();
  };
  Book catalogue;
  auto display = [&] {
    int i = events.currentRow();
    if (i < 0 || i >= catalogue.sheets.size())
      return;
    auto &s = catalogue.sheets.at(i);
    bool interior = chapter();
    bool match = (album.span(active) == album.width) == !interior;
    bool locked = album.sheets[active].locked;
    for (int id : album.sheets[active].stack(true))
      locked |= album.sheets[active].fixed(id);
    apply->setEnabled(match && !locked);
    apply->setToolTip(
        !match   ? "Choose the same type as the open sheet."
        : locked ? "Unlock or unpin destination artwork."
                 : "Replaces artwork and keeps placed photos in frame order.");
    label->setText(themes()[settings.theme].name.toUpper() + "    /    " +
                   s.layout.toUpper());
    int included = 0, slotsCount = 0, filled = 0;
    for (int j = 0; j < events.count(); ++j) {
      if (j > 0 && j < events.count() - 1) {
        if (events.item(j)->checkState() != Qt::Checked)
          continue;
        ++included;
      }
      for (const auto &f : catalogue.sheets.at(j).frames) {
        ++slotsCount;
        if (!catalogue.assets.constFind(f.asset)->placeholder())
          ++filled;
      }
    }
    count->setText(
        QString("%1 events    /    %2 pages    /    %3 of %4 frames filled")
            .arg(included)
            .arg(2 + included * 2)
            .arg(filled)
            .arg(slotsCount));
    create->setEnabled(included > 0);
    one->setEnabled(interior);
    description->setText(
        !included ? "Tick an event to create an album."
        : interior && events.currentItem()->checkState() != Qt::Checked
            ? "Preview only. Tick this event to include it."
            : QString("%1 photo frames   ·   %2")
                  .arg(s.frames.size())
                  .arg(fill->isChecked()
                           ? "Unmatched frames stay open."
                           : "Add photos after creating the album."));
    preview->setPixmap(thumbnail(
        catalogue, i,
        {qMax(160, preview->width() - 24), qMax(116, preview->height() - 24)}));
  };
  auto rebuild = [&] {
    settings.theme = firstIndianTheme + collections.currentRow();
    settings.names = names.text().trimmed();
    settings.date = date.text().trimmed();
    settings.shape = shape.currentIndex();
    settings.spacing = qRound(gap.value() * 10);
    settings.font = font.currentIndex() ? font.currentText() : QString();
    settings.fill = fill->isChecked();
    catalogue = weddingCollection(album, settings);
    QSignalBlocker block(events);
    for (int i = 0; i < events.count(); ++i) {
      auto item = events.item(i);
      auto &s = catalogue.sheets.at(i);
      item->setIcon(faithful(thumbnail(catalogue, i, {88, 48})));
      item->setText(s.layout);
      item->setToolTip(s.layout +
                       QString("  ·  %1 photos").arg(s.frames.size()));
    }
    display();
  };
  auto select = [&] {
    QSignalBlocker block(layout), block2(heading);
    heading.setEnabled(chapter());
    layout.setEnabled(chapter());
    layout.setCurrentIndex(settings.variations.value(current(), 0));
    heading.setText(
        chapter() ? settings.titles.value(current(), chapters()[current()].name)
                  : QString());
    display();
  };
  QTimer debounce;
  debounce.setSingleShot(true);
  QObject::connect(&debounce, &QTimer::timeout, &d, rebuild);
  for (auto field : {&names, &date, &heading})
    QObject::connect(field, &QLineEdit::textChanged, &d, [&, field] {
      if (field == &heading && chapter())
        settings.titles[current()] = heading.text();
      debounce.start(140);
    });
  QObject::connect(&layout, &QComboBox::currentIndexChanged, &d, [&](int n) {
    if (chapter())
      settings.variations[current()] = n;
    rebuild();
  });
  for (auto cb : {&font, &shape})
    QObject::connect(cb, &QComboBox::currentIndexChanged, &d, rebuild);
  QObject::connect(&gap, &QDoubleSpinBox::valueChanged, &d, rebuild);
  QObject::connect(fill, &QCheckBox::toggled, &d, rebuild);
  QObject::connect(&collections, &QListWidget::currentRowChanged, &d, rebuild);
  QObject::connect(&events, &QListWidget::currentRowChanged, &d, select);
  QObject::connect(&events, &QListWidget::itemChanged, &d, display);
  for (auto button : {all, one})
    QObject::connect(button, &QPushButton::clicked, &d, [&, button] {
      QSignalBlocker block(events);
      for (int i = 1; i < events.count() - 1; ++i)
        events.item(i)->setCheckState(button == all || i == events.currentRow()
                                          ? Qt::Checked
                                          : Qt::Unchecked);
      display();
    });
  std::optional<TemplateChoice> choice;
  QObject::connect(close, &QPushButton::clicked, &d, &QDialog::reject);
  QObject::connect(create, &QPushButton::clicked, &d, [&] {
    rebuild();
    auto final = settings;
    for (int i = 0; i < chapters().size(); ++i)
      if (events.item(i + 1)->checkState() != Qt::Checked)
        final.excluded << i;
    auto next = weddingCollection(album, final);
    choice = TemplateChoice{next, -1, themes()[settings.theme].name};
    d.accept();
  });
  QObject::connect(apply, &QPushButton::clicked, &d, [&] {
    rebuild();
    Book actual = album;
    applyTemplate(actual, active, catalogue, events.currentRow());
    QMessageBox confirmation(
        QMessageBox::Question, "Replace current sheet",
        "Replace all artwork on this sheet? Placed photos stay in frame "
        "order, with reset crops. Surplus photos stay in the library. "
        "Event filling applies only to new albums.",
        QMessageBox::Yes | QMessageBox::Cancel, &d);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.setIconPixmap(thumbnail(actual, active, {370, 185}));
    if (confirmation.exec() != QMessageBox::Yes)
      return;
    choice = TemplateChoice{catalogue, events.currentRow(),
                            themes()[settings.theme].name};
    d.accept();
  });
  select();
  rebuild();
  preview->refresh = display;
  if (!d.exec())
    return {};
  return choice;
}
