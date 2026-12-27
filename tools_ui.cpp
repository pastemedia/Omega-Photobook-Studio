#include "tools_ui.h"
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
  QComboBox unit, preset;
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
  form.addRow("Page width", w);
  form.addRow("Page height", h);
  if (!fresh) {
    preset.setCurrentIndex(sizes.size());
    preset.setEnabled(false);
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
      w->setValue(sizes[k].width() / factor(u));
      h->setValue(sizes[k].height() / factor(u));
    }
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
bool layoutPicker(QWidget *parent, Book &b, int i, QStringList keys) {
  auto &s = b.sheets[i];
  require(!s.locked, "Unlock this sheet first.");
  bool pair = b.span(i) > b.width;
  QDialog d(parent);
  d.setWindowTitle("Photo layouts");
  QVBoxLayout box(&d);
  d.setStyleSheet(R"(
 QDialog{background:#f8f8f5;color:#203931}
 QLabel{color:#244b43;padding:5px;}
 QListWidget{background:#f8f8f5;border:none;padding:2px}
 QListWidget::item{background:white;border:1px solid #d9e3de;border-radius:7px;color:#284138;padding:5px;margin:3px}
 QListWidget::item:selected{background:#d9eee3;border:2px solid #1e7358;color:#15382c}
 QComboBox{padding:7px;background:#fff;color:#1b4037;border:1px solid #d0ddd7;border-radius:4px}
 QPushButton{padding:8px 20px;border-radius:5px;background:#1c5147;color:white}
 QPushButton:disabled{background:#acbdb7}
 )");
  box.addWidget(new QLabel("<b>PHOTO LAYOUTS</b> &nbsp; / &nbsp; Choose a "
                           "page, photo source and arrangement"));
  QComboBox side, source, style;
  side.addItems(pair ? QStringList{"Both pages", "Left page", "Right page"}
                     : QStringList{"Cover"});
  QSet<QString> used;
  for (auto &spread : std::as_const(b.sheets))
    for (auto &f : spread.frames)
      used.insert(f.asset);
  QStringList unused;
  for (auto key : b.order)
    if (!used.contains(key))
      unused << key;
  source.addItems({"Rearrange placed photos",
                   QString("Use selected photos (%1)").arg(keys.size()),
                   QString("Fill from unused (%1)").arg(unused.size())});
  if (s.frames.empty())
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
  list.setMinimumSize(730, 445);
  box.addWidget(&list);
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
      require(!f.pinned, "Unpin photos on this page first.");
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
        f.rect = r.translated(start + page * b.width, 0);
        result.frames << f;
      }
    result.layout = style.currentText() + QString(" · %1").arg(n);
    return result;
  };
  auto validate = [&] {
    try {
      proposal();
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
      status.setText(e.what());
      ok->setEnabled(false);
    }
  };
  auto suggest = [&] {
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
  refresh();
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
  QFormLayout form(&d);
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
  QPlainTextEdit text;
  QSpinBox points;
  QPushButton color;
  type.addItems({"Heading", "Subheading", "Paragraph", "Rectangle", "Ellipse",
                 "Triangle", "Rounded rectangle", "Line"});
  type.setCurrentIndex(e.type);
  if (object) {
    form.addRow("Element", &type);
    text.setPlainText(e.text);
    text.setPlaceholderText("Enter text…");
    text.setMaximumHeight(110);
    form.addRow(&text);
    points.setRange(1, 500);
    points.setValue(e.points);
    form.addRow("Type / stroke (pt)", &points);
    auto update = [&] {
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
      e.type = type.currentIndex();
      e.points = points.value();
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
      s.frames[frame].fade = e.fade;
      s.frames[frame].rect = e.rect;
    } else
      s.titleFade = e.fade;
    return true;
  }
  return false;
}
