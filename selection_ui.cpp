#include "selection.h"
#include "tools_ui.h"
#include <QtWidgets>

std::optional<Spread> selectionDialog(QWidget *parent, const Book &book,
                                      int sheet, const QList<int> &ids) {
  const auto &s = book.sheets.at(sheet);
  const auto leaves = selectionLeaves(s, ids);
  auto source = artworkBounds(s, leaves);
  require(source.isValid(), "Select artwork first.");
  for (int id : ids)
    require(id && !s.hidden(s.layer(id)),
            "Exclude hidden layers and fixed titles.");
  int photos = 0, lines = 0, texts = 0;
  for (int id : leaves) {
    require(id && !s.fixed(id), "Unlock or unpin selected layers first.");
    if (id > 0)
      ++photos;
    else {
      int type = s.elements.at(-id - 1).type;
      texts += type < 3;
      lines += type == 7;
    }
  }
  QDialog dialog(parent);
  dialog.setWindowTitle("Selection properties");
  dialog.setStyleSheet(
      "QDialog{background:#f6f8f5} QLabel,QCheckBox{color:#244c42} "
      "QLabel#heading{font-size:16px;font-weight:600} "
      "QDoubleSpinBox,QFontComboBox{padding:5px;border:1px solid "
      "#c1d6cd;border-radius:4px;background:white;color:#183d34} "
      "QDoubleSpinBox:disabled,QFontComboBox:disabled{background:#e9f0ec;color:"
      "#778b84} "
      "QPushButton{background:#dfebe6;color:#20493d;border-radius:5px;padding:"
      "7px 15px} QPushButton#apply:enabled{background:#185748;color:white}");
  QVBoxLayout layout(&dialog);
  layout.setContentsMargins(18, 16, 18, 16);
  layout.setSpacing(12);
  auto heading = new QLabel(QString("Edit %1 objects").arg(leaves.size()));
  heading->setObjectName("heading");
  layout.addWidget(heading);
  auto body = new QHBoxLayout;
  body->setSpacing(20);
  layout.addLayout(body);
  auto form = new QFormLayout;
  form->setVerticalSpacing(7);
  body->addLayout(form);
  QDoubleSpinBox width, height, turn, opacity, angle, points, weight, zoom;
  QCheckBox link("Keep proportions");
  link.setChecked(true);
  auto setNumber = [](QDoubleSpinBox &field, double low, double high,
                      double value, QString suffix) {
    field.setRange(low, high);
    field.setValue(value);
    field.setSuffix(suffix);
    field.setMinimumWidth(148);
  };
  setNumber(width, 1, 1000, 100, " %");
  setNumber(height, 1, 1000, 100, " %");
  height.setEnabled(false);
  setNumber(turn, -360, 360, 0, "°");
  turn.setSingleStep(15);
  form->addRow(new QLabel("<b>Transform together</b>"));
  form->addRow("Width", &width);
  form->addRow("Height", &height);
  form->addRow(&link);
  form->addRow("Rotate by", &turn);
  form->addRow(new QLabel("<b>Change checked properties only</b>"));
  setNumber(opacity, 0, 100, 100, " %");
  opacity.setDecimals(0);
  setNumber(angle, -360, 360, 0, "°");
  angle.setSingleStep(15);
  setNumber(points, .01, 500, 24, " pt");
  points.setSingleStep(.25);
  setNumber(weight, .01, 500, 1, " pt");
  weight.setSingleStep(.25);
  setNumber(zoom, 1, 10, 1, " ×");
  zoom.setSingleStep(.1);
  QPushButton swatch;
  QFontComboBox family;
  family.setMaximumWidth(180);
  QSet<double> angles, opacities, sizes, weights, zooms;
  QSet<QString> colors, families;
  for (int k : leaves) {
    angles.insert(s.layer(k).angle);
    const Fade &fade = k > 0 ? s.frames[k - 1].fade : s.elements[-1 - k].fade;
    opacities.insert(fade.mode ? -1 : fade.start);
    if (k > 0) {
      zooms.insert(s.frames[k - 1].zoom);
      continue;
    }
    const auto &e = s.elements[-k - 1];
    colors.insert(e.color.name());
    if (e.type < 3) {
      sizes.insert(e.points);
      families.insert(e.font.family.isEmpty()
                          ? (e.type == 0 ? "Georgia" : "Segoe UI")
                          : e.font.family);
    }
    if (e.type == 7)
      weights.insert(e.points);
  }
  QColor color(colors.size() == 1 ? *colors.cbegin() : QString("#1b5547"));
  auto refreshColor = [&] {
    swatch.setText(color.name());
    swatch.setStyleSheet(
        QString("QPushButton:enabled{background:%1;color:%2}")
            .arg(color.name(), color.lightness() > 135 ? "black" : "white"));
  };
  refreshColor();
  auto check = [&](QString title, QWidget &widget, int count) {
    auto enabled = new QCheckBox(title);
    widget.setEnabled(false);
    form->addRow(enabled, &widget);
    if (!count) {
      enabled->hide();
      widget.hide();
    }
    QObject::connect(enabled, &QCheckBox::toggled, &widget,
                     &QWidget::setEnabled);
    return enabled;
  };
  auto op = check("Uniform opacity", opacity, leaves.size());
  auto individual = check("Object angle", angle, leaves.size());
  auto tint = check("Text && shape color", swatch, leaves.size() - photos);
  auto font = check("Font family", family, texts);
  auto size = check("Text size", points, texts);
  auto stroke = check("Line weight", weight, lines);
  auto crop = check("Photo zoom", zoom, photos);
  auto current = [&](QCheckBox *enabled, QDoubleSpinBox &field,
                     const QSet<double> &values, bool gradient = false) {
    if (values.isEmpty())
      return;
    if (values.size() == 1 && !gradient) {
      field.setValue(*values.cbegin());
      return;
    }
    auto value = field.value();
    auto minimum = field.minimum();
    auto show = [&field, minimum, value, gradient](bool active) {
      QSignalBlocker guard(&field);
      field.setSpecialValueText(active     ? QString()
                                : gradient ? "Gradient"
                                           : "Mixed");
      field.setMinimum(active ? minimum : minimum - 1);
      field.setValue(active ? value : minimum - 1);
    };
    show(false);
    QObject::connect(enabled, &QCheckBox::toggled, &dialog, show);
  };
  current(op, opacity, opacities,
          opacities.size() == 1 && opacities.contains(-1));
  current(individual, angle, angles);
  current(size, points, sizes);
  current(stroke, weight, weights);
  current(crop, zoom, zooms);
  if (colors.size() > 1) {
    swatch.setText("Mixed");
    QObject::connect(tint, &QCheckBox::toggled, &dialog, [&](bool on) {
      swatch.setText(on ? color.name() : "Mixed");
    });
  }
  if (families.size() == 1)
    family.setCurrentFont(QFont(*families.cbegin()));
  if (families.size() > 1) {
    family.setEditText("Mixed");
    QObject::connect(font, &QCheckBox::toggled, &dialog, [&](bool on) {
      family.setEditText(on ? family.currentFont().family() : QString("Mixed"));
    });
  }
  auto right = new QVBoxLayout;
  body->addLayout(right);
  QLabel image;
  image.setFixedSize(354, 254);
  image.setAlignment(Qt::AlignCenter);
  image.setStyleSheet("background:#dae5e0;border-radius:7px;");
  right->addWidget(&image);
  QCheckBox original("Show original");
  right->addWidget(&original);
  QLabel message;
  message.setWordWrap(true);
  message.setFixedWidth(354);
  message.setMinimumHeight(45);
  right->addWidget(&message);
  auto note =
      new QLabel("Unchecked properties and inline text overrides are "
                 "preserved. Object angle sets each layer’s final rotation.");
  note->setFixedWidth(354);
  note->setWordWrap(true);
  right->addWidget(note);
  right->addStretch();
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  auto apply = buttons.button(QDialogButtonBox::Ok);
  apply->setObjectName("apply");
  apply->setText("Apply to selection");
  layout.addWidget(&buttons);
  std::optional<Spread> result;
  auto update = [&] {
    if (link.isChecked()) {
      QSignalBlocker guard(&height);
      height.setValue(width.value());
    }
    height.setEnabled(!link.isChecked());
    result.reset();
    try {
      auto next = s;
      if (width.value() != 100 || height.value() != 100 || turn.value() != 0) {
        QRect target(0, 0,
                     qMax(1, qRound(source.width() * width.value() / 100)),
                     qMax(1, qRound(source.height() * height.value() / 100)));
        target.moveCenter(source.center());
        next = transformArtwork(s, leaves, target, turn.value(),
                                {0, 0, book.span(sheet), book.height});
      }
      SharedChanges changes;
      if (op->isChecked())
        changes.opacity = int(opacity.value());
      if (individual->isChecked())
        changes.angle = angle.value();
      if (tint->isChecked())
        changes.color = color;
      if (font->isChecked())
        changes.family = family.currentFont().family();
      if (size->isChecked())
        changes.typeSize = points.value();
      if (stroke->isChecked())
        changes.stroke = weight.value();
      if (crop->isChecked())
        changes.zoom = zoom.value();
      result = changeArtwork(next, leaves, changes);
      auto bounds = artworkBounds(*result, leaves);
      int overflow = 0;
      for (int id : leaves)
        if (id < 0) {
          const auto &e = result->elements.at(-id - 1);
          if (e.type < 3 && !drawType(nullptr, e))
            ++overflow;
        }
      message.setStyleSheet(overflow ? "color:#a44c1c" : "color:#205d4d");
      message.setText(
          overflow ? QString("Text exceeds %1 box(es). Reduce the size or "
                             "enlarge the frames.")
                         .arg(overflow)
                   : QString("Selection   %1 × %2 %3")
                         .arg(bounds.width() / factor(book.unit), 0, 'f', 2)
                         .arg(bounds.height() / factor(book.unit), 0, 'f', 2)
                         .arg(units[book.unit]));
    } catch (const std::exception &ex) {
      message.setStyleSheet("color:#963f28");
      message.setText(QString::fromUtf8(ex.what()));
    }
    Book sample = book;
    if (result && !original.isChecked())
      sample.sheets[sheet] = *result;
    image.setPixmap(thumbnail(sample, sheet, {338, 238}));
    bool changed =
        width.value() != 100 || height.value() != 100 || turn.value() != 0;
    for (auto box : {op, individual, tint, font, size, stroke, crop})
      changed |= box->isChecked();
    apply->setEnabled(changed && result.has_value() && !original.isChecked());
  };
  for (auto field :
       {&width, &height, &turn, &opacity, &angle, &points, &weight, &zoom})
    QObject::connect(field, &QDoubleSpinBox::valueChanged, &dialog, update);
  for (auto box :
       {&link, op, individual, tint, font, size, stroke, crop, &original})
    QObject::connect(box, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&swatch, &QPushButton::clicked, &dialog, [&] {
    auto c = QColorDialog::getColor(color, &dialog);
    if (c.isValid()) {
      color = c;
      refreshColor();
      update();
    }
  });
  QObject::connect(&family, &QFontComboBox::currentFontChanged, &dialog,
                   update);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  update();
  if (dialog.exec() == QDialog::Accepted)
    return result;
  return {};
}
