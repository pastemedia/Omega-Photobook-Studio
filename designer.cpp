#include "designer.h"
#include "workspace_style.h"
namespace {
QPixmap preview(const Book &b, int i, QSize size) {
  QSize fit = QSize(b.span(i), b.height).scaled(size * 2, Qt::KeepAspectRatio);
  QPixmap image(fit);
  image.fill(Qt::transparent);
  QPainter p(&image);
  p.scale(double(fit.width()) / b.span(i), double(fit.height()) / b.height);
  b.draw(p, i, true);
  p.end();
  image.setDevicePixelRatio(2);
  return image;
}
} // namespace
std::optional<Book> designWedding(QWidget *parent, const Book &source,
                                  int index, bool single) {
  QDialog dialog(parent);
  dialog.resize(fitDialogSize(&dialog, {1000, 680}));
  dialog.setWindowTitle(single ? "Wedding templates" : "Wedding auto design");
  bool dark = studioDark(parent);
  QString css = R"(
 QDialog { background:BG; color:INK; }
 QLabel { color:INK; padding:4px 0; }
 QComboBox, QLineEdit, QSpinBox { color:INK; background:SURFACE; border:1px solid BORDER; padding:7px 4px; border-radius:4px; }
 QCheckBox { color:INK; padding:6px 0; }
 QListWidget { background:STRIP; border:0; padding:4px; color:INK; }
 QListWidget::item { background:transparent; color:INK; border-radius:5px; padding:4px; }
 QListWidget::item:hover { background:HOVER; color:INK; }
 QListWidget::item:selected { color:SEL_FG; background:SEL_BG; border:2px solid SEL_BORDER; }
 QPushButton { background:BTN_BG; color:INK; border:1px solid BORDER; border-radius:4px; padding:9px 20px; }
 QPushButton#apply { background:#193e38; color:#ffffff; border:1px solid #193e38; font-weight:bold; }
 QPushButton#apply:hover { background:#23574e; color:#ffffff; }
 QPushButton:hover { background:HOVER; color:INK; }
 QPushButton:disabled, QPushButton#apply:disabled { background:DIS_BG; color:DIS_FG; border:1px solid BORDER; }
 )";
  dialog.setStyleSheet(css.replace("SURFACE", dark ? "#202e39" : "#ffffff")
                           .replace("BG", dark ? "#16222e" : "#faf9f5")
                           .replace("STRIP", dark ? "#1c2a35" : "#f1f1ec")
                           .replace("BORDER", dark ? "#394957" : "#ccd5cf")
                           .replace("HOVER", dark ? "#2a3f4e" : "#e5ede8")
                           .replace("BTN_BG", dark ? "#253643" : "#e4e9e5")
                           .replace("SEL_BG", dark ? "#17453f" : "#d3e7dc")
                           .replace("SEL_FG", dark ? "#e7f7f2" : "#18362b")
                           .replace("SEL_BORDER", dark ? "#75dec5" : "#236348")
                           .replace("DIS_BG", dark ? "#22303b" : "#dddcd7")
                           .replace("DIS_FG", dark ? "#728691" : "#757976")
                           .replace("INK", dark ? "#e3edf1" : "#1c3933"));
  QVBoxLayout main(&dialog);
  QHBoxLayout body;
  main.addLayout(&body, 1);
  auto sidebar = new QWidget;
  sidebar->setFixedWidth(276);
  body.addWidget(sidebar);
  auto controls = new QVBoxLayout(sidebar);
  controls->addWidget(new QLabel(single ? "<h2>Style this sheet</h2>"
                                        : "<h2>Tell the story</h2>"));
  auto theme = new QComboBox;
  for (int k = 1; k < themes().size(); k++) {
    const auto &style = themes()[k];
    QPixmap swatch(40, 20);
    swatch.fill(QColor(style.paper));
    QPainter p(&swatch);
    p.fillRect(22, 0, 10, 20, QColor(style.ink));
    p.fillRect(32, 0, 8, 20, QColor(style.accent));
    p.end();
    theme->addItem(QIcon(swatch), style.name);
  }
  theme->setCurrentIndex(qMax(0, source.sheets[index].theme - 1));
  controls->addWidget(theme);
  auto title = new QLineEdit(source.sheets[index].title, sidebar),
       date = new QLineEdit(source.sheets[index].subtitle, sidebar);
  auto mode = new QComboBox(sidebar), scope = new QComboBox(sidebar),
       order = new QComboBox(sidebar);
  auto seed = new QSpinBox(sidebar);
  if (single) {
    title->setPlaceholderText("Names or chapter title");
    date->setPlaceholderText("Date or location");
    controls->addWidget(title);
    controls->addWidget(date);
    mode->hide();
    scope->hide();
    order->hide();
    seed->hide();
  } else {
    title->hide();
    date->hide();
    mode->addItems({"Minimal · about 2 per spread",
                    "Story · about 3 per spread",
                    "Editorial · about 4 per spread"});
    mode->setCurrentIndex(1);
    scope->addItems({"Rebuild editable interiors", "Use unused photos only"});
    order->addItems({"Events • import order", "Events • filename order"});
    seed->setRange(0, 9999);
    seed->setPrefix("Variation  ");
    for (auto box : {mode, scope, order})
      controls->addWidget(box);
    controls->addWidget(seed);
  }
  auto panorama = new QCheckBox("Allow photos across the fold");
  if (!single || source.span(index) > source.width)
    controls->addWidget(panorama);
  else {
    panorama->setParent(sidebar);
    panorama->hide();
  }
  auto protectFaces = new QCheckBox("Protect faces & gutter fold");
  protectFaces->setChecked(true);
  controls->addWidget(protectFaces);
  auto note = new QLabel(
      single ? "Choose a layout below the preview. Crops and captions follow "
               "their photos."
             : "Covers, locks, pins, text and custom crops stay intact. "
               "Rebuilding uses each available photo once. Mark favorites and "
               "events in the photo library before designing.");
  note->setWordWrap(true);
  controls->addWidget(note);
  controls->addStretch();
  auto result = new QLabel;
  result->setWordWrap(true);
  controls->addWidget(result);
  QVBoxLayout right;
  body.addLayout(&right, 1);
  QLabel display;
  display.setAlignment(Qt::AlignCenter);
  display.setStyleSheet(dark ? "background:#263643;" : "background:#d9dfdc;");
  display.setMinimumSize(280, 180);
  display.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
  right.addWidget(&display, 1);
  QLabel caption;
  caption.setAlignment(Qt::AlignCenter);
  right.addWidget(&caption);
  QListWidget strip;
  strip.setFlow(QListView::LeftToRight);
  strip.setWrapping(false);
  strip.setViewMode(QListView::IconMode);
  strip.setMovement(QListView::Static);
  strip.setIconSize({140, 76});
  strip.setGridSize({170, 116});
  strip.setFixedHeight(148);
  strip.setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
  right.addWidget(&strip);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel);
  auto apply = buttons.addButton(single ? "Apply template" : "Apply draft",
                                 QDialogButtonBox::AcceptRole);
  apply->setObjectName("apply");
  apply->setEnabled(false);
  main.addWidget(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  Book candidate = source;
  QList<Spread> options;
  auto select = [&](int row) {
    if (row < 0)
      return;
    int i = single ? index : row;
    if (single)
      candidate.sheets[i] = options.at(row);
    display.setPixmap(preview(candidate, i, display.size() - QSize(32, 32)));
    auto &s = candidate.sheets[i];
    caption.setText(
        QString("%1    •    %2 %3")
            .arg(s.layout.isEmpty() ? QString("Sheet %1").arg(i + 1) : s.layout)
            .arg(s.frames.size())
            .arg(s.frames.size() == 1 ? "photo" : "photos"));
  };
  QObject::connect(&strip, &QListWidget::currentRowChanged, &dialog, select);
  auto rebuild = [&] {
    int old = strip.currentRow();
    const QString chosen = strip.currentItem() ? strip.currentItem()->text()
                                               : source.sheets[index].layout;
    strip.clear();
    display.clear();
    caption.clear();
    apply->setEnabled(false);
    WeddingOptions settings{theme->currentIndex() + 1,
                            mode->currentIndex() + 2,
                            seed->value(),
                            panorama->isChecked(),
                            scope->currentIndex() == 1,
                            order->currentIndex() == 1,
                            protectFaces->isChecked()};
    try {
      if (single) {
        candidate = source;
        auto &s = candidate.sheets[index];
        s.title = title->text();
        s.subtitle = date->text();
        options = candidate.alternatives(index, settings);
        for (auto &choice : options) {
          s = choice;
          strip.addItem(new QListWidgetItem(
              QIcon(preview(candidate, index, {140, 76})), choice.layout));
        }
        auto matching = strip.findItems(chosen, Qt::MatchExactly);
        old = matching.isEmpty() ? 0 : strip.row(matching.first());
        result->setText(
            QString("%1 templates • best fit first").arg(options.size()));
      } else {
        candidate = source.wedding(settings);
        QSet<QString> used;
        for (int i = 0; i < candidate.sheets.size(); i++) {
          auto &s = candidate.sheets.at(i);
          for (auto &f : s.frames)
            used.insert(f.asset);
          auto item = new QListWidgetItem(
              QIcon(preview(candidate, i, {140, 76})),
              i == 0 ? "Front"
              : i == candidate.sheets.size() - 1
                  ? "Back"
                  : QString("%1 – %2").arg(i * 2).arg(i * 2 + 1));
          strip.addItem(item);
        }
        int spreads = candidate.sheets.size() - 2;
        int warnings = candidate.check().size();
        result->setText(QString("%1 %2 • %3 unused\n%4 proof %5")
                            .arg(spreads)
                            .arg(spreads == 1 ? "spread" : "spreads")
                            .arg(candidate.order.size() - used.size())
                            .arg(warnings)
                            .arg(warnings == 1 ? "warning" : "warnings"));
      }
      strip.setCurrentRow(
          qBound(0, old < 0 ? (single ? 0 : 1) : old, strip.count() - 1));
      apply->setEnabled(true);
    } catch (std::exception &e) {
      result->setText(QString::fromUtf8(e.what()));
    }
  };
  for (auto box : {theme, mode, scope, order})
    QObject::connect(box, &QComboBox::currentIndexChanged, &dialog, rebuild);
  QObject::connect(seed, &QSpinBox::valueChanged, &dialog, rebuild);
  QObject::connect(panorama, &QCheckBox::toggled, &dialog, rebuild);
  QObject::connect(protectFaces, &QCheckBox::toggled, &dialog, rebuild);
  for (auto field : {title, date})
    QObject::connect(field, &QLineEdit::textChanged, &dialog, rebuild);
  QTimer::singleShot(0, &dialog, rebuild);
  if (dialog.exec() == QDialog::Accepted && apply->isEnabled())
    return candidate;
  return {};
}
