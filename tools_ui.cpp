#include "tools_ui.h"
#include "grid_preview.h"
#include "lab_presets.h"
#include "masonry.h"
#include "workspace_style.h"
#include <QtWidgets>
namespace {
void finish(QDialog &d, QLayout &l) {
  auto box =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  QObject::connect(box, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(box, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  l.addWidget(box);
}
QDoubleSpinBox *measure(int unit, int value, int max, int min = 0) {
  auto n = new QDoubleSpinBox;
  n->setDecimals(unit == 0 ? 3 : 5);
  n->setRange(min / factor(unit), max / factor(unit));
  n->setValue(value / factor(unit));
  n->setSuffix(" " + units[unit]);
  n->setSingleStep(unit == 0 ? 1 : .1);
  return n;
}
} // namespace
bool setupPage(QWidget *parent, Book &b, bool fresh) {
  QDialog d(parent);
  d.setWindowTitle(fresh ? "New album" : "Grid, guides & units");
  QFormLayout form(&d);
  QComboBox unit, preset, labPreset;
  unit.addItems(units);
  unit.setCurrentIndex(b.unit);
  form.addRow("Display units", &unit);
  auto w = measure(b.unit, b.width, 600000, 50000),
       h = measure(b.unit, b.height, 600000, 50000);
  QList<QSize> sizes = {{210000, 210000}, {210000, 297000}, {297000, 210000},
                        {148000, 210000}, {203200, 203200}, {254000, 254000},
                        {304800, 304800}, {304800, 203200}, {203200, 304800},
                        {215900, 279400}};
  preset.addItems({"210 mm square", "A4 portrait", "A4 landscape",
                   "A5 portrait", "8 × 8 in", "10 × 10 in", "12 × 12 in",
                   "12 × 8 in", "8 × 12 in", "US Letter", "Custom"});
  form.addRow("Page preset", &preset);
  labPreset.addItem("Custom / Generic");
  for (const auto &lp : labPresets())
    labPreset.addItem(lp.name);
  form.addRow("Print lab preset", &labPreset);
  QLabel labInfo;
  labInfo.setWordWrap(true);
  labInfo.setStyleSheet("font-size:11px;color:#5f7480;padding:0;");
  labInfo.hide();
  form.addRow(&labInfo);
  form.addRow("Page width", w);
  form.addRow("Page height", h);
  if (!fresh) {
    preset.setCurrentIndex(sizes.size());
    preset.setEnabled(false);
    labPreset.setEnabled(false);
    w->setEnabled(false);
    h->setEnabled(false);
  }
  QCheckBox grid("Show grid"), guide("Show safe margins and fold"),
      snap("Snap dragged items to grid");
  grid.setChecked(b.grid);
  guide.setChecked(b.guides);
  snap.setChecked(b.snap);
  auto spacing = measure(b.unit, b.spacing, 600000, 1000),
       margin = measure(b.unit, b.margin, 300000);
  form.addRow(&grid);
  form.addRow("Grid interval", spacing);
  form.addRow(&snap);
  form.addRow(&guide);
  form.addRow("Margin per page", margin);
  int u = b.unit;
  QObject::connect(&unit, &QComboBox::currentIndexChanged, &d, [&](int next) {
    for (auto n : {w, h, spacing, margin}) {
      auto old = factor(u), scale = factor(next);
      int v = qRound(n->value() * old), lo = qRound(n->minimum() * old),
          hi = qRound(n->maximum() * old);
      n->setDecimals(next ? 5 : 3);
      n->setRange(lo / scale, hi / scale);
      n->setValue(v / scale);
      n->setSuffix(" " + units[next]);
      n->setSingleStep(next ? .1 : 1);
    }
    u = next;
  });
  QObject::connect(&preset, &QComboBox::currentIndexChanged, &d, [&](int k) {
    if (k < sizes.size()) {
      QSignalBlocker block(labPreset);
      labPreset.setCurrentIndex(0);
      labInfo.hide();
      w->setValue(sizes[k].width() / factor(u));
      h->setValue(sizes[k].height() / factor(u));
    }
  });
  QObject::connect(&labPreset, &QComboBox::currentIndexChanged, &d,
                   [&](int idx) {
                     if (idx <= 0 || idx > labPresets().size()) {
                       labInfo.hide();
                       return;
                     }
                     const auto &lp = labPresets().at(idx - 1);
                     QSignalBlocker block(preset);
                     preset.setCurrentIndex(sizes.size());
                     w->setValue(lp.widthUm / factor(u));
                     h->setValue(lp.heightUm / factor(u));
                     margin->setValue(lp.marginUm / factor(u));
                     labInfo.setText(lp.summary());
                     labInfo.show();
                   });
  for (auto n : {w, h})
    QObject::connect(n, &QDoubleSpinBox::editingFinished, &d, [&, n] {
      if (n->isEnabled() && preset.currentIndex() < sizes.size() &&
          QSize(qRound(w->value() * factor(u)),
                qRound(h->value() * factor(u))) != sizes[preset.currentIndex()])
        preset.setCurrentIndex(sizes.size());
    });
  finish(d, form);
  if (!d.exec())
    return false;
  auto val = [&](auto n) { return qRound(n->value() * factor(u)); };
  require(val(margin) * 2 < qMin(val(w), val(h)),
          "Use a margin smaller than half the short edge.");
  b.width = val(w);
  b.height = val(h);
  b.unit = u;
  b.margin = val(margin);
  b.spacing = val(spacing);
  b.grid = grid.isChecked();
  b.guides = guide.isChecked();
  b.snap = snap.isChecked();
  return true;
}
QPixmap thumbnail(const Book &b, int i, QSize size) {
  auto fit = QSize(b.span(i), b.height).scaled(size * 2, Qt::KeepAspectRatio);
  QPixmap image(fit);
  image.fill(Qt::white);
  QPainter p(&image);
  p.scale(double(fit.width()) / b.span(i), double(fit.height()) / b.height);
  b.draw(p, i, true);
  p.end();
  image.setDevicePixelRatio(2);
  return image;
}
bool layoutPicker(QWidget *parent, Book &b, int i, QStringList keys,
                  int initial, int frame) {
  auto &s = b.sheets[i];
  require(!s.locked, "Unlock this sheet first.");
  bool pair = b.span(i) > b.width;
  QDialog d(parent);
  d.setWindowTitle("Photo layouts");
  bool dark = studioDark(parent);
  QVBoxLayout box(&d);
  QString css = R"(
 QTabBar::tab{padding:10px 26px;background:TAB_BG;color:INK;border-bottom:3px solid transparent}
 QTabBar::tab:selected{background:SURFACE;color:ACCENT;border-bottom:3px solid ACCENT_LINE;font-weight:bold}
 QTabBar::tab:disabled{color:MUTED}
 QSpinBox,QDoubleSpinBox{padding:6px;background:SURFACE;color:INK;border:1px solid BORDER;border-radius:4px}
 QDialog{background:BG;color:INK}
 QLabel{color:INK;padding:5px;}
 QListWidget{background:BG;border:none;padding:2px;color:INK}
 QListWidget::item{background:SURFACE;border:1px solid BORDER;border-radius:7px;color:INK;padding:5px;margin:3px}
 QListWidget::item:hover{background:HOVER;color:INK}
 QListWidget::item:selected{background:SEL_BG;border:2px solid ACCENT_LINE;color:SEL_FG}
 QComboBox{padding:7px;background:SURFACE;color:INK;border:1px solid BORDER;border-radius:4px}
 QPushButton{padding:8px 20px;border-radius:5px;background:#1c5147;color:white;border:1px solid #1c5147}
 QPushButton:hover{background:#236759;color:white}
 QPushButton:disabled{background:DIS_BG;color:DIS_FG;border:1px solid BORDER}
 )";
  d.setStyleSheet(css.replace("SURFACE", dark ? "#202e39" : "#ffffff")
                      .replace("BG", dark ? "#16222e" : "#f8f8f5")
                      .replace("TAB_BG", dark ? "#1f2e3a" : "#e6eee9")
                      .replace("BORDER", dark ? "#394957" : "#cedbd5")
                      .replace("HOVER", dark ? "#2a3f4e" : "#e6f4ee")
                      .replace("SEL_BG", dark ? "#17453f" : "#d9eee3")
                      .replace("SEL_FG", dark ? "#e7f7f2" : "#15382c")
                      .replace("ACCENT_LINE", dark ? "#75dec5" : "#197b60")
                      .replace("ACCENT", dark ? "#75dec5" : "#164f40")
                      .replace("MUTED", dark ? "#6f828d" : "#98aaa1")
                      .replace("DIS_BG", dark ? "#22303b" : "#acbdb7")
                      .replace("DIS_FG", dark ? "#728691" : "#f1f5f7")
                      .replace("INK", dark ? "#e3edf1" : "#203931"));
  box.addWidget(new QLabel("<b>PHOTO LAYOUTS</b> &nbsp; / &nbsp; Choose a "
                           "page, photo source and arrangement"));
  QTabBar mode;
  mode.addTab("Page grids");
  mode.addTab("Full spread");
  mode.addTab("Masonry grid");
  mode.addTab("Creative grids");
  mode.setTabEnabled(1, pair);
  mode.setTabToolTip(1, pair ? "One photo across the fold"
                             : "Available on interior spreads");
  box.addWidget(&mode);
  QComboBox side, source, style;
  side.addItems(pair ? QStringList{"Both pages", "Left page", "Right page"}
                     : QStringList{"Cover"});
  QSet<QString> used;
  for (auto &spread : std::as_const(b.sheets))
    for (auto &f : spread.frames)
      used.insert(f.asset);
  QStringList unused;
  for (auto key : b.order)
    if (!used.contains(key) && !b.assets.constFind(key)->placeholder() &&
        !b.assets.constFind(key)->rejected())
      unused << key;
  source.addItems({"Rearrange placed photos",
                   QString("Use selected photos (%1)").arg(keys.size()),
                   QString("Fill from unused (%1)").arg(unused.size())});
  if (s.frames.empty() || (initial && frame < 0 && !keys.empty()))
    source.setCurrentIndex(keys.empty() ? 2 : 1);
  style.addItems({"Balanced", "Landscape", "Portrait", "Mixed • lead photo"});
  QHBoxLayout row;
  for (auto cb : {&side, &source, &style})
    row.addWidget(cb);
  box.addLayout(&row);
  QListWidget list;
  list.setViewMode(QListView::IconMode);
  list.setMovement(QListView::Static);
  list.setIconSize({140, 92});
  list.setGridSize({172, 136});
  bool compact = d.screen() && d.screen()->availableGeometry().height() < 800;
  list.setMinimumSize(compact ? 680 : 730, compact ? 340 : 445);
  box.addWidget(&list);
  auto palette = new QWidget;
  auto styles = new QGridLayout(palette);
  styles->setContentsMargins(0, 0, 0, 0);
  QButtonGroup choices;
  palette->setStyleSheet(
      dark ? "QToolButton{background:#202e39;color:#e3edf1;border:1px solid "
             "#394957;border-radius:6px;padding:5px} "
             "QToolButton:checked{background:#17453f;border:2px solid #75dec5} "
             "QToolButton:hover{background:#2a3f4e}"
           : "QToolButton{background:white;color:#274a42;border:1px solid "
             "#ccdcd5;border-radius:6px;padding:5px} "
             "QToolButton:checked{background:#d5ede2;border:2px solid #16765b} "
             "QToolButton:hover{background:#e6f4ee}");
  for (int k = 1; k < gridNames.size(); ++k) {
    auto button = new QToolButton;
    button->setText(gridNames[k]);
    button->setCheckable(true);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    button->setIconSize({36, 30});
    QPixmap icon(104, 84);
    icon.fill(Qt::transparent);
    QPainter p(&icon);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.scale(.001, .001);
    for (const auto &tile :
         creativeGrid({2000, 2000, 100000, 80000}, k == 4 ? 4 : 6, GridStyle(k),
                      0, 4400, 0)) {
      Frame f;
      f.rect = tile.rect;
      f.mask = tile.mask;
      p.setBrush(QColor(dark ? "#5fd0b4" : "#287263"));
      p.drawPolygon(f.outline());
    }
    p.end();
    button->setIcon(QIcon(icon));
    choices.addButton(button, k);
    styles->addWidget(button, (k - 1) / 5, (k - 1) % 5);
    if (k == int(GridStyle::Hearts))
      button->setToolTip(
          "Variations 1–2 form one heart. 3–4 use individual hearts.");
    if (k == int(GridStyle::Custom))
      button->setToolTip("Drag corners and dividers in the preview.");
    if (k == int(GridStyle::Diagonal))
      button->setText("Diagonal");
  }
  choices.button(1)->setChecked(true);
  auto editTools = new QWidget;
  auto editRow = new QHBoxLayout(editTools);
  editRow->setContentsMargins(0, 0, 0, 0);
  auto undo = new QPushButton("Undo");
  auto reset = new QPushButton("Reset");
  for (auto button : {undo, reset}) {
    button->setAutoDefault(false);
    button->setStyleSheet(
        dark ? "QPushButton{padding:6px;background:#253643;color:#e3edf1;"
               "border:1px solid #394957} QPushButton:disabled{color:#728691}"
             : "QPushButton{padding:6px;background:#e5efe9;color:#145343} "
               "QPushButton:disabled{color:#8a9c93}");
    editRow->addWidget(button);
  }
  undo->setShortcut(QKeySequence::Undo);
  styles->addWidget(editTools, 1, 4);
  box.addWidget(palette);
  auto options = new QWidget;
  auto controls = new QHBoxLayout(options);
  controls->setContentsMargins(0, 0, 0, 0);
  auto number = [&](QString name, int low, int high, int value) {
    controls->addWidget(new QLabel(name));
    auto spin = new QSpinBox;
    spin->setRange(low, high);
    spin->setValue(value);
    controls->addWidget(spin);
    return spin;
  };
  auto total = number("Photos", 1, 24, 6);
  auto columns = number("Columns / page", 0, 6, 0);
  columns->setSpecialValueText("Auto");
  auto columnLabel = controls->itemAt(2)->widget();
  auto variation = number("Variation", 1, 4, 1);
  auto variantLabel = controls->itemAt(4)->widget();
  int shortest = qMin(b.width, b.height);
  auto margin = measure(b.unit, shortest / 25, shortest / 3);
  auto gap = measure(b.unit, shortest / 50, shortest / 4);
  controls->addWidget(new QLabel("Margin"));
  controls->addWidget(margin);
  controls->addWidget(new QLabel("Gap"));
  controls->addWidget(gap);
  box.addWidget(options);
  auto hero = new QComboBox;
  hero->setIconSize({60, 36});
  hero->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  hero->setAccessibleName("Full spread photograph");
  row.addWidget(hero);
  auto preview = new GridPreview;
  preview->setMinimumSize(compact ? 640 : 704, compact ? 260 : 332);
  preview->setAlignment(Qt::AlignCenter);
  preview->setStyleSheet(
      dark ? "background:#263643;border-radius:8px;color:#cfe0e8"
           : "background:#e2ebe6;border-radius:8px;color:#365c54");
  box.addWidget(preview, 1);
  QList<Frame> available;
  auto custom = [&] {
    return mode.currentIndex() == 3 &&
           choices.checkedId() == int(GridStyle::Custom);
  };
  preview->sheet = {b.span(i), b.height};
  QString meshKey;
  auto sync = [&] {
    bool full = mode.currentIndex() == 1, masonry = mode.currentIndex() == 2;
    bool creative = mode.currentIndex() == 3;
    palette->setVisible(creative);
    for (auto widget : {columnLabel, static_cast<QWidget *>(columns)})
      widget->setVisible(masonry);
    for (auto widget : {variantLabel, static_cast<QWidget *>(variation)})
      widget->setVisible(creative);
    side.setEnabled(!full && pair);
    style.setVisible(mode.currentIndex() == 0);
    hero->setVisible(full);
    options->setVisible(masonry || creative);
    list.setVisible(mode.currentIndex() == 0);
    preview->setVisible(mode.currentIndex() != 0);
    if (mode.currentIndex() == 0)
      return;
    available.clear();
    int start = side.currentIndex() == 2 ? b.width : 0;
    int width = side.currentIndex() == 0 || side.currentIndex() == 3 ? b.span(i)
                                                                     : b.width;
    if (source.currentIndex() == 0) {
      for (const auto &f : std::as_const(s.frames))
        if (f.rect.left() < start + width && f.rect.right() >= start)
          available << f;
    } else {
      const auto &ids = source.currentIndex() == 1 ? keys : unused;
      for (const auto &id : ids)
        available.append(Frame{id});
    }
    QSignalBlocker block(hero), blockTotal(total);
    hero->clear();
    if (full) {
      for (const auto &f : std::as_const(available)) {
        auto &a = b.assets.constFind(f.asset).value();
        hero->addItem(
            QIcon(QPixmap::fromImage(a.proxy.scaled(60, 36, Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation))),
            a.name);
      }
      if (!source.currentIndex() && frame >= 0 && frame < available.size())
        hero->setCurrentIndex(frame);
    }
    int limit = pair && !side.currentIndex() ? 24 : 12;
    total->setMaximum(qMax(1, qMin(limit, int(available.size()))));
    total->setValue(source.currentIndex() == 2 ? qMin(8, int(available.size()))
                                               : int(available.size()));
    total->setEnabled(source.currentIndex() != 0);
  };
  QLabel status;
  status.setWordWrap(true);
  box.addWidget(&status);
  finish(d, box);
  auto ok = d.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
  ok->setText("Apply layout");
  auto refresh = [&] {
    list.clear();
    for (int n = 1; n <= 12; n++) {
      QPixmap sample(140, 92);
      sample.fill(QColor("#f6f3eb"));
      QPainter p(&sample);
      double z = qMin(136. / b.width, 88. / b.height);
      p.translate((140 - z * b.width) / 2, (92 - z * b.height) / 2);
      p.scale(z, z);
      p.fillRect(0, 0, b.width, b.height, Qt::white);
      for (auto r : pageGrid(b.width, b.height, n, style.currentIndex()))
        p.fillRect(r, QColor("#367369"));
      p.end();
      list.addItem(
          new QListWidgetItem(QIcon(sample), QString("%1 per page").arg(n)));
    }
  };
  auto proposal = [&] {
    if (mode.currentIndex()) {
      bool full = mode.currentIndex() == 1;
      require(!available.empty(),
              "Choose a source with photos, or import photographs first.");
      if (!full && !source.currentIndex())
        require(available.size() <= total->maximum(),
                "Too many placed frames. Choose one side or replace from the "
                "library.");
      auto input = full ? QList<Frame>{available.at(hero->currentIndex())}
                        : available.mid(0, total->value());
      int inset = qRound(margin->value() * factor(b.unit));
      if (custom()) {
        int pages = pair && side.currentIndex() == 0 ? 2 : 1;
        int width = side.currentIndex() == 3 ? b.span(i) : b.width;
        int start = side.currentIndex() == 2 ? b.width : 0;
        preview->split = (int(input.size()) + pages - 1) / pages;
        preview->areas.clear();
        for (int page = 0; page < pages; ++page)
          preview->areas << QRect(start + page * width, 0, width, b.height)
                                .adjusted(inset, inset, -inset, -inset);
        QString key = QString("%1/%2/%3/%4")
                          .arg(side.currentIndex())
                          .arg(source.currentIndex())
                          .arg(input.size())
                          .arg(variation->value());
        if (key != meshKey) {
          Mesh fresh;
          for (int page = 0; page < pages; ++page) {
            int count =
                page ? int(input.size()) - preview->split : preview->split;
            fresh.append(
                gridMesh({width, b.height}, count, variation->value() - 1));
          }
          preview->mesh = fresh;
          preview->history.clear();
          if (meshKey.isEmpty() && !source.currentIndex() &&
              std::all_of(input.cbegin(), input.cend(), [&](const Frame &f) {
                return f.cell && f.cell->across == (side.currentIndex() == 3) &&
                       f.cell->variant == variation->value() - 1;
              })) {
            for (int j = 0; j < input.size(); ++j)
              preview->mesh[j] = input[j].cell->corners;
          }
          meshKey = key;
        }
      }
      return photoLayout(
          b, i, side.currentIndex(), input, full, columns->value(),
          qRound(margin->value() * factor(b.unit)),
          qRound(gap->value() * factor(b.unit)),
          mode.currentIndex() == 3 ? GridStyle(choices.checkedId())
                                   : GridStyle::Masonry,
          variation->value() - 1, custom() ? preview->mesh : Mesh{});
    }
    Spread result = s;
    result.frames.clear();
    QList<Frame> original;
    int start = side.currentIndex() == 2 ? b.width : 0,
        count = pair && side.currentIndex() == 0 ? 2 : 1;
    for (auto f : s.frames) {
      if (f.rect.right() < start || f.rect.left() >= start + b.width * count) {
        result.frames << f;
        continue;
      }
      require(!f.pinned && !s.blocked(f.layer),
              "Unpin photos on this page first.");
      require(f.rect.x() >= start && f.rect.right() < start + b.width * count,
              "Choose both pages for a crossing photo.");
      original << f;
    }
    int n = list.currentRow() + 1;
    require(n > 0, "Choose a layout.");
    QList<Frame> input = original;
    if (source.currentIndex()) {
      input.clear();
      for (auto key :
           (source.currentIndex() == 2 ? unused.mid(0, n * count) : keys))
        input.append(Frame{key});
    }
    require(input.size() == n * count,
            QString("Needs %1 photos. You have %2. Change the layout, page "
                    "side or photo selection.")
                .arg(n * count)
                .arg(input.size()));
    auto boxes = pageGrid(b.width, b.height, n, style.currentIndex());
    for (int page = 0; page < count; page++)
      for (auto r : boxes) {
        auto f = input.takeFirst();
        f.mask.clear();
        f.cell.reset();
        f.rect = r.translated(start + page * b.width, 0);
        result.frames << f;
      }
    result.reflow = false;
    result.layout = style.currentText() + QString(" · %1").arg(n);
    return result;
  };
  auto validate = [&] {
    preview->enabled = custom();
    editTools->setVisible(custom());
    preview->setToolTip(custom() ? "Drag green corners or orange dividers. "
                                   "Undo reverses the most recent drag."
                                 : "");
    try {
      auto result = proposal();
      if (mode.currentIndex()) {
        Book sample = b;
        sample.sheets[i] = result;
        auto image = thumbnail(sample, i,
                               {qMax(690, preview->width() - 24),
                                qMax(306, preview->height() - 24)});
        if (pair) {
          QPainter p(&image);
          auto area = image.deviceIndependentSize();
          double center = area.width() / 2;
          p.setPen(QPen(QColor(255, 255, 255, 180), 2));
          p.drawLine(QPointF(center, 0), QPointF(center, area.height()));
          p.setPen(QPen(QColor("#156954"), 1, Qt::DashLine));
          p.drawLine(QPointF(center, 0), QPointF(center, area.height()));
        }
        preview->setPixmap(image);
        status.setText(
            mode.currentIndex() == 1
                ? "One photo replaces all photo frames across both pages. "
                  "The dashed fold guide is preview-only. Other artwork stays "
                  "in place."
                : QString("Arrange %1 photos in upright frames. Other photos "
                          "on the chosen pages return to the library.")
                      .arg(total->value()));
        if (mode.currentIndex() == 3) {
          status.setText(
              QString("%1   •   %2 photos   •   ")
                  .arg(gridNames[choices.checkedId()])
                  .arg(total->value()) +
              (side.currentIndex() == 3
                   ? "Frames can cross the fold. Check faces near the dashed "
                     "guide."
                   : "Double-click a photo on the canvas to adjust its crop."));
        }
        if (custom()) {
          status.setText("Drag green corners or orange dividers. Change "
                         "Variation for a new starting grid.");
          undo->setEnabled(!preview->history.empty());
        } else if (mode.currentIndex() == 3 &&
                   choices.checkedId() == int(GridStyle::Hearts))
          status.setText("Hearts   •   1–2   Single heart collage     /     "
                         "3–4   Individual heart frames");
        ok->setEnabled(true);
        return;
      }
      status.setText(source.currentIndex() == 2
                         ? "Fill chosen pages with the next unused photos in "
                           "import order. This replaces placed photos."
                     : source.currentIndex()
                         ? "Replace photos on the chosen pages with the "
                           "library selection. Undo is available."
                         : "Keep existing crops and captions. Only the chosen "
                           "pages will reflow.");
      ok->setEnabled(true);
    } catch (std::exception &e) {
      preview->setText(QString::fromUtf8(e.what()));
      status.setText(e.what());
      ok->setEnabled(false);
    }
  };
  preview->redraw = [&] {
    validate();
    return ok->isEnabled();
  };
  QObject::connect(undo, &QPushButton::clicked, &d, [&] {
    if (!preview->history.empty())
      preview->mesh = preview->history.takeLast();
    validate();
  });
  QObject::connect(reset, &QPushButton::clicked, &d, [&] {
    auto previous = preview->mesh;
    auto history = preview->history;
    meshKey = "reset";
    validate();
    if (previous != preview->mesh && previous.size() == preview->mesh.size()) {
      preview->history = history;
      preview->history << previous;
      undo->setEnabled(true);
    }
  });
  auto suggest = [&] {
    sync();
    if (custom())
      meshKey.clear();
    int amount = source.currentIndex() == 2 ? qMin(6, int(unused.size()))
                 : source.currentIndex()    ? keys.size()
                                            : s.frames.size();
    list.setCurrentRow(
        qBound(0, amount / (pair && !side.currentIndex() ? 2 : 1) - 1, 11));
    validate();
  };
  QObject::connect(&style, &QComboBox::currentIndexChanged, &d, [&] {
    int n = list.currentRow();
    refresh();
    list.setCurrentRow(n);
  });
  for (auto cb : {&side, &source})
    QObject::connect(cb, &QComboBox::currentIndexChanged, &d, suggest);
  QObject::connect(&list, &QListWidget::currentRowChanged, &d, validate);
  QObject::connect(&mode, &QTabBar::currentChanged, &d, [&](int tab) {
    {
      QSignalBlocker block(side);
      if (tab == 3 && pair) {
        side.addItem("Across the fold");
        auto n = source.currentIndex() == 1   ? keys.size()
                 : source.currentIndex() == 2 ? unused.size()
                                              : s.frames.size();
        if (!side.currentIndex() && n <= 3)
          side.setCurrentIndex(3);
      } else if (side.count() > 3) {
        if (side.currentIndex() == 3)
          side.setCurrentIndex(0);
        side.removeItem(3);
      }
      if (tab == 1)
        side.setCurrentIndex(0);
    }
    suggest();
  });
  QObject::connect(hero, &QComboBox::currentIndexChanged, &d, validate);
  QObject::connect(&choices, &QButtonGroup::idClicked, &d, [&] {
    if (custom() && meshKey.isEmpty() && !source.currentIndex() &&
        !available.empty() && available.first().cell) {
      auto cell = *available.first().cell;
      QSignalBlocker block1(margin), block2(gap), block3(variation);
      margin->setValue(cell.margin / factor(b.unit));
      gap->setValue(cell.gap / factor(b.unit));
      variation->setValue(cell.variant + 1);
      if (pair && (side.currentIndex() == 0 || side.currentIndex() == 3)) {
        int target = cell.across ? 3 : 0;
        if (!cell.across) {
          bool left = false, right = false;
          for (const auto &f : std::as_const(available)) {
            left |= f.rect.left() < b.width;
            right |= f.rect.right() >= b.width;
          }
          if (!left || !right)
            target = left ? 1 : 2;
        }
        side.setCurrentIndex(target);
      }
    }
    validate();
  });
  for (auto spin : {columns, total, variation})
    QObject::connect(spin, &QSpinBox::valueChanged, &d, validate);
  for (auto spin : {gap, margin})
    QObject::connect(spin, &QDoubleSpinBox::valueChanged, &d, validate);
  refresh();
  if (pair && s.frames.empty() && keys.size() == 1 && initial == 0)
    initial = 1;
  mode.setCurrentIndex(initial);
  suggest();
  if (!d.exec())
    return false;
  s = proposal();
  return true;
}
bool properties(QWidget *parent, Book &b, int i, int frame, int element,
                int insert) {
  auto &s = b.sheets[i];
  require(!s.locked, "Unlock this sheet first.");
  bool add = insert >= 0, object = add || element >= 0;
  bool photo = !object && frame >= 0;
  require(!photo || !s.frames.at(frame).pinned, "Unpin the frame first.");
  QDialog d(parent);
  require(add || !s.fixed(object  ? -element - 1
                          : photo ? frame + 1
                                  : 0),
          "Unlock the layer first.");
  bool dark = studioDark(parent);
  d.setStyleSheet(
      dark ? "QDialog{background:#16222e;color:#e3edf1;} QGroupBox{border:1px solid "
             "#394957;border-radius:6px;margin-top:12px;padding-top:12px;"
             "color:#75dec5;font-weight:bold;} "
             "QGroupBox::title{subcontrol-origin:margin;left:10px;} "
             "QTextEdit,QSpinBox,QDoubleSpinBox,QComboBox{color:#e3edf1;"
             "background:#202e39;border:1px solid #394957;border-radius:4px;padding:4px;} "
             "QLabel,QCheckBox{color:#e3edf1;padding:2px;} "
             "QPushButton{background:#1c5447;color:white;border:1px solid #1c5447;"
             "padding:7px 15px;border-radius:5px;}"
           : "QDialog{background:#f6f8f5;} QGroupBox{border:1px solid "
             "#cadbd3;border-radius:6px;margin-top:12px;padding-top:12px;"
             "color:#205345;font-weight:bold;} "
             "QGroupBox::title{subcontrol-origin:margin;left:10px;} "
             "QTextEdit,QSpinBox,QDoubleSpinBox,QComboBox{color:#173f36;"
             "background:white;border:1px solid #cddbd6;border-radius:4px;padding:4px;} "
             "QLabel,QCheckBox{color:#244b41;padding:2px;} "
             "QPushButton{background:#1c5447;color:white;padding:7px "
             "15px;border-radius:5px;}");
  QHBoxLayout columns(&d);
  QFormLayout form;
  columns.addLayout(&form);
  d.setWindowTitle(object  ? "Text & shapes"
                   : photo ? "Photo properties"
                           : "Title opacity");
  Element e;
  if (add) {
    e.type = insert;
    e.rect = {b.width / 10, b.height / 8, b.width * 8 / 10, b.height / 4};
    e.points = insert == 0 ? 36 : insert == 1 ? 22 : insert == 7 ? 2 : 13;
  } else if (object)
    e = s.elements.at(element);
  else if (photo) {
    e.fade = s.frames.at(frame).fade;
    e.rect = s.frames.at(frame).rect;
  } else
    e.fade = s.titleFade;
  QComboBox type, mode;
  QTextEdit text;
  text.setAcceptRichText(false);
  QDoubleSpinBox points;
  QPushButton color;
  type.addItems({"Heading", "Subheading", "Paragraph", "Rectangle", "Ellipse",
                 "Triangle", "Rounded rectangle", "Line"});
  if (e.type == 8) {
    type.addItem("Wedding clipart");
    type.setEnabled(false);
  }
  type.setCurrentIndex(e.type);
  if (object) {
    form.addRow("Element", &type);
    loadText(text, e);
    auto bar = new QWidget;
    auto tools = new QHBoxLayout(bar);
    tools->setContentsMargins(0, 0, 0, 0);
    tools->setSpacing(3);
    for (QString label : {"B", "I", "U", "Color", "Size", "Clear"}) {
      auto btn = new QPushButton(label);
      btn->setFocusPolicy(Qt::NoFocus);
      btn->setStyleSheet(
          dark ? "QPushButton{padding:5px 8px;background:#253643;color:#e3edf1;"
                 "border:1px solid #394957;} "
                 "QPushButton:hover{background:#17453f;color:#75dec5;}"
               : "QPushButton{padding:5px 8px;background:#e0ede7;color:#184638;} "
                 "QPushButton:hover{background:#b8dace;}");
      auto font = btn->font();
      font.setBold(label == "B");
      font.setItalic(label == "I");
      font.setUnderline(label == "U");
      btn->setFont(font);
      if (label.size() == 1)
        btn->setShortcut(QKeySequence("Ctrl+" + label));
      btn->setToolTip(label == "Clear"
                          ? "Restore box style"
                          : "Select text or place the cursor to format typing");
      tools->addWidget(btn);
      QObject::connect(btn, &QPushButton::clicked, &d, [&, label] {
        QTextCharFormat f;
        auto old = text.currentCharFormat();
        if (label == "B")
          f.setFontWeight((old.hasProperty(QTextFormat::FontWeight)
                               ? old.fontWeight()
                               : e.font.weight) >= 600
                              ? 400
                              : 700);
        else if (label == "I")
          f.setFontItalic(!(old.hasProperty(QTextFormat::FontItalic)
                                ? old.fontItalic()
                                : e.font.italic));
        else if (label == "U")
          f.setFontUnderline(!(old.hasProperty(QTextFormat::TextUnderlineStyle)
                                   ? old.fontUnderline()
                                   : e.font.underline));
        else if (label == "Color") {
          auto c = QColorDialog::getColor(
              old.hasProperty(QTextFormat::ForegroundBrush)
                  ? old.foreground().color()
                  : e.color,
              &d);
          if (!c.isValid())
            return;
          f.setForeground(c);
        } else if (label == "Size") {
          bool ok;
          double pt = QInputDialog::getDouble(
              &d, "Inline size", "Points",
              old.fontPointSize() ? old.fontPointSize() : points.value(), .01,
              500, 2, &ok);
          if (!ok)
            return;
          f.setFontPointSize(pt);
        }
        if (label == "Clear")
          text.setCurrentCharFormat({});
        else
          text.mergeCurrentCharFormat(f);
        text.setFocus();
      });
    }
    form.addRow(bar);
    text.setPlaceholderText("Select words to style, or type here…");
    text.setMaximumHeight(110);
    form.addRow(&text);
    points.setRange(.01, 500);
    points.setSingleStep(.25);
    points.setDecimals(2);
    points.setValue(e.points);
    form.addRow("Type / stroke (pt)", &points);
    auto update = [&, bar] {
      bar->setVisible(type.currentIndex() < 3);
      text.setVisible(type.currentIndex() < 3);
      points.setEnabled(type.currentIndex() < 3 || type.currentIndex() == 7);
    };
    QObject::connect(&type, &QComboBox::currentIndexChanged, &d, update);
    update();
    color.setText(e.color.name());
    form.addRow("Color", &color);
    QObject::connect(&color, &QPushButton::clicked, &d, [&] {
      auto c = QColorDialog::getColor(e.color, &d);
      if (c.isValid()) {
        e.color = c;
        color.setText(c.name());
      }
    });
  } else {
    type.hide();
    text.hide();
    points.hide();
    color.hide();
  }
  QList<QDoubleSpinBox *> fields;
  if (object || photo) {
    fields = {measure(b.unit, e.rect.x(), b.span(i)),
              measure(b.unit, e.rect.y(), b.height),
              measure(b.unit, e.rect.width(), b.span(i), 1),
              measure(b.unit, e.rect.height(), b.height, 1)};
    int j = 0;
    for (QString label : {"Left", "Top", "Width", "Height"})
      form.addRow(label, fields[j++]);
  }
  QFontComboBox family;
  QComboBox weight, align, vertical;
  QCheckBox italic("Italic"), underline("Underline");
  QSpinBox tracking, leading;
  QLabel sample;
  QDoubleSpinBox angle;
  angle.setRange(-360, 360);
  angle.setDecimals(1);
  angle.setSuffix("°");
  if (object || photo) {
    angle.setValue(photo ? s.frames[frame].layer.angle : e.layer.angle);
    form.addRow("Rotation", &angle);
  }
  if (object) {
    auto panel = new QGroupBox("Typography");
    auto options = new QFormLayout(panel);
    columns.addWidget(panel);
    family.setCurrentFont(QFont(e.font.family.isEmpty()
                                    ? (e.type == 0 ? "Georgia" : "Segoe UI")
                                    : e.font.family));
    family.setMaximumWidth(245);
    options->addRow("Family", &family);
    weight.addItems({"Thin", "Extra light", "Light", "Regular", "Medium",
                     "Semibold", "Bold", "Extra bold", "Black"});
    weight.setCurrentIndex(e.font.weight ? e.font.weight / 100 - 1
                           : e.type == 0 ? 6
                                         : 3);
    options->addRow("Weight", &weight);
    italic.setChecked(e.font.italic);
    underline.setChecked(e.font.underline);
    options->addRow(&italic, &underline);
    align.addItems({"Left", "Center", "Right", "Justify"});
    align.setCurrentIndex(e.font.align);
    options->addRow("Alignment", &align);
    vertical.addItems({"Top", "Middle", "Bottom"});
    vertical.setCurrentIndex(e.font.vertical);
    options->addRow("Vertical", &vertical);
    tracking.setRange(-100, 500);
    tracking.setValue(e.font.tracking);
    tracking.setSuffix(" / 1000 em");
    options->addRow("Tracking", &tracking);
    leading.setRange(60, 300);
    leading.setValue(e.font.leading);
    leading.setSuffix(" %");
    options->addRow("Line spacing", &leading);
    sample.setFixedSize(300, 150);
    sample.setAlignment(Qt::AlignCenter);
    options->addRow(&sample);
    auto update = [&, panel] {
      panel->setVisible(type.currentIndex() < 3);
      e.font = {family.currentFont().family(),
                (weight.currentIndex() + 1) * 100,
                align.currentIndex(),
                vertical.currentIndex(),
                tracking.value(),
                leading.value(),
                italic.isChecked(),
                underline.isChecked()};
      Element copy = e;
      copy.runs = inlineFormats(text);
      copy.text = text.toPlainText();
      copy.points = points.value();
      copy.rect = {0, 0, qMax(1, qRound(fields[2]->value() * factor(b.unit))),
                   qMax(1, qRound(fields[3]->value() * factor(b.unit)))};
      QPixmap pic(600, 300);
      pic.fill(Qt::white);
      QPainter p(&pic);
      double scale = qMin(596. / copy.rect.width(), 296. / copy.rect.height());
      p.translate(2, 2);
      p.scale(scale, scale);
      p.setClipRect(copy.rect);
      bool fits = drawType(&p, copy);
      p.end();
      pic.setDevicePixelRatio(2);
      sample.setPixmap(pic);
      panel->setTitle(fits ? "Typography" : "Typography • text exceeds box");
    };
    for (auto box : {&type, &weight, &align, &vertical})
      QObject::connect(box, &QComboBox::currentIndexChanged, &d, update);
    QObject::connect(&points, &QDoubleSpinBox::valueChanged, &d, update);
    for (auto n : {&tracking, &leading})
      QObject::connect(n, &QSpinBox::valueChanged, &d, update);
    for (auto n : fields)
      QObject::connect(n, &QDoubleSpinBox::valueChanged, &d, update);
    for (auto check : {&italic, &underline})
      QObject::connect(check, &QCheckBox::toggled, &d, update);
    QObject::connect(&text, &QTextEdit::textChanged, &d, update);
    QObject::connect(&family, &QFontComboBox::currentFontChanged, &d, update);
    QObject::connect(&color, &QPushButton::clicked, &d, update);
    update();
  }
  QComboBox spotFinishCombo;
  spotFinishCombo.addItems({"Standard CMYK", "Gold Foil (spot)",
                            "Silver Foil (spot)", "Spot UV Varnish (spot)"});
  if (object) {
    spotFinishCombo.setCurrentIndex(qBound(0, e.spotFinish, 3));
    form.addRow("Press finish", &spotFinishCombo);
  }
  ToneAdjust toneDraft = photo ? s.frames[frame].tone : ToneAdjust{};
  QDoubleSpinBox expSpin;
  QSpinBox contrastSpin, warmthSpin, satSpin;
  QCheckBox monoCheck("Black && white");
  QLabel tonePreview;
  if (photo) {
    auto panel = new QGroupBox("Photo tone (non-destructive)");
    auto options = new QFormLayout(panel);
    columns.addWidget(panel);
    expSpin.setRange(-2.0, 2.0);
    expSpin.setSingleStep(0.1);
    expSpin.setDecimals(2);
    expSpin.setSuffix(" EV");
    expSpin.setValue(toneDraft.exposure);
    options->addRow("Exposure", &expSpin);
    for (auto *sp : {&contrastSpin, &warmthSpin, &satSpin}) {
      sp->setRange(-100, 100);
      sp->setSingleStep(5);
    }
    contrastSpin.setValue(toneDraft.contrast);
    warmthSpin.setValue(toneDraft.warmth);
    satSpin.setValue(toneDraft.saturation);
    options->addRow("Contrast", &contrastSpin);
    options->addRow("Warmth", &warmthSpin);
    options->addRow("Saturation", &satSpin);
    monoCheck.setChecked(toneDraft.monochrome);
    auto resetBtn = new QPushButton("Reset tone");
    resetBtn->setAutoDefault(false);
    options->addRow(&monoCheck, resetBtn);
    tonePreview.setFixedSize(260, 170);
    tonePreview.setAlignment(Qt::AlignCenter);
    tonePreview.setStyleSheet("background:#132532;border-radius:6px;");
    options->addRow(&tonePreview);
    QImage baseProxy;
    auto assetIt = b.assets.constFind(s.frames[frame].asset);
    if (assetIt != b.assets.cend())
      baseProxy = assetIt->proxy.scaled(260, 170, Qt::KeepAspectRatio,
                                        Qt::SmoothTransformation);
    auto refreshTone = [&, baseProxy] {
      toneDraft = {expSpin.value(), contrastSpin.value(), warmthSpin.value(),
                   satSpin.value(), monoCheck.isChecked()};
      satSpin.setEnabled(!toneDraft.monochrome);
      if (!baseProxy.isNull())
        tonePreview.setPixmap(
            QPixmap::fromImage(applyTone(baseProxy, toneDraft)));
    };
    QObject::connect(&expSpin, &QDoubleSpinBox::valueChanged, &d, refreshTone);
    for (auto *sp : {&contrastSpin, &warmthSpin, &satSpin})
      QObject::connect(sp, &QSpinBox::valueChanged, &d, refreshTone);
    QObject::connect(&monoCheck, &QCheckBox::toggled, &d, refreshTone);
    QObject::connect(resetBtn, &QPushButton::clicked, &d, [&] {
      expSpin.setValue(0.0);
      contrastSpin.setValue(0);
      warmthSpin.setValue(0);
      satSpin.setValue(0);
      monoCheck.setChecked(false);
    });
    refreshTone();
  }
  QSpinBox from, to;
  for (auto spin : {&from, &to}) {
    spin->setRange(0, 100);
    spin->setSuffix(" %");
  }
  mode.addItems({"Uniform", "Linear • left to right", "Linear • top to bottom",
                 "Radial • center to edge"});
  mode.setCurrentIndex(e.fade.mode);
  from.setValue(e.fade.start);
  to.setValue(e.fade.end);
  form.addRow("Opacity", &mode);
  form.addRow("Start / uniform", &from);
  form.addRow("End", &to);
  to.setEnabled(e.fade.mode);
  QObject::connect(&mode, &QComboBox::currentIndexChanged, &d,
                   [&](int m) { to.setEnabled(m); });
  finish(d, form);
  while (d.exec()) {
    e.fade = {mode.currentIndex(), from.value(), to.value()};
    if (object || photo) {
      auto v = [&](int k) {
        return qRound(fields[k]->value() * factor(b.unit));
      };
      e.rect = {v(0), v(1), v(2), v(3)};
      if (!QRect(0, 0, b.span(i), b.height).contains(e.rect)) {
        QMessageBox::warning(
            &d, "Outside sheet",
            "Reduce the size or move the element inside the sheet.");
        continue;
      }
    }
    if (object) {
      e.layer.angle = angle.value();
      e.type = type.currentIndex();
      e.spotFinish = spotFinishCombo.currentIndex();
      if (qAbs(e.points - points.value()) > .005)
        e.points = points.value();
      e.runs = inlineFormats(text);
      e.text = text.toPlainText();
      if (e.type < 3 && e.text.trimmed().isEmpty()) {
        QMessageBox::warning(&d, "Empty text", "Enter text first.");
        continue;
      }
      if (add)
        s.elements << e;
      else
        s.elements[element] = e;
    } else if (photo) {
      s.frames[frame].layer.angle = angle.value();
      s.frames[frame].fade = e.fade;
      s.frames[frame].rect = e.rect;
      s.frames[frame].tone = toneDraft;
    } else
      s.titleFade = e.fade;
    return true;
  }
  return false;
}

QList<QTextLayout::FormatRange> inlineFormats(const QTextEdit &text) {
  QList<QTextLayout::FormatRange> runs;
  for (auto block = text.document()->begin(); block.isValid();
       block = block.next())
    for (auto it = block.begin(); !it.atEnd(); ++it) {
      auto frag = it.fragment();
      auto fmt = frag.charFormat();
      if (fmt.propertyCount())
        runs.append({frag.position(), frag.length(), fmt});
    }
  return runs;
}
void loadText(QTextEdit &text, const Element &e) {
  text.setPlainText(e.text);
  for (auto &r : e.runs) {
    QTextCursor cur(text.document());
    cur.setPosition(r.start);
    cur.setPosition(r.start + r.length, QTextCursor::KeepAnchor);
    cur.setCharFormat(r.format);
  }
  text.document()->clearUndoRedoStacks();
}
