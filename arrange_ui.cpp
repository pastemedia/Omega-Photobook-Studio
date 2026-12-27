#include "tools_ui.h"
#include <QtWidgets>

namespace {
QIcon arrangeIcon(Arrange mode, bool vertical) {
  QPixmap icon(48, 48);
  icon.fill(Qt::transparent);
  QPainter p(&icon);
  p.scale(2, 2);
  if (vertical) {
    p.translate(24, 0);
    p.rotate(90);
  }
  p.setPen(Qt::NoPen);
  p.setBrush(QColor("#20735f"));
  if (mode <= Arrange::End) {
    int edge = mode == Arrange::Start ? 3 : mode == Arrange::End ? 21 : 12;
    for (int n = 0; n < 3; n++) {
      int w = 16 - 4 * n;
      p.drawRect(edge - int(mode) * w / 2, 4 + n * 6, w, 4);
    }
    p.fillRect(edge, 1, 1, 22, QColor("#cd713b"));
  } else {
    for (int n = 0; n < 3; n++) {
      int x = 2 + 8 * n;
      p.drawRect(x, 4 + n * 2, 4, 16 - n * 2);
      if (mode != Arrange::Gaps && mode != Arrange::FixedGap)
        p.fillRect(x + (mode == Arrange::Starts ? 0
                        : mode == Arrange::Ends ? 4
                                                : 2),
                   2, 1, 20, QColor("#cd713b"));
      else if (n < 2)
        p.fillRect(x + 4, 12, 4, 2, QColor("#cd713b"));
    }
  }
  icon.setDevicePixelRatio(2);
  return QIcon(icon);
}
} // namespace

std::optional<Spread> arrangeDialog(QWidget *parent, const Book &book,
                                    int index, const QList<int> &ids, int key,
                                    QString keyName) {
  require(!ids.empty(), "Ctrl-click rows in Layers to choose artwork.");
  QDialog dialog(parent);
  dialog.setWindowTitle("Align & distribute");
  dialog.setStyleSheet(
      "QDialog{background:#f6f8f5} QLabel{color:#21493e} "
      "QPushButton{padding:6px 9px;background:#e4ede9;color:#18463a;border:1px "
      "solid transparent;border-radius:5px} "
      "QPushButton:hover{border-color:#60a695} "
      "QPushButton:checked{background:#c6e9dd;border-color:#237760} "
      "QPushButton:disabled{color:#92a29d} "
      "QPushButton#apply:enabled{background:#17594a;color:white} "
      "QComboBox,QDoubleSpinBox{background:white;color:#193e38;padding:5px;"
      "border:1px solid #b8cfc6;border-radius:4px}");
  auto &s = book.sheets.at(index);
  QRect paper(0, 0, book.span(index), book.height);
  QVBoxLayout layout(&dialog);
  layout.setContentsMargins(18, 16, 18, 16);
  layout.setSpacing(10);
  QComboBox reference;
  reference.addItems({"Selection", "Whole spread", "Inside margins"});
  if (paper.width() > book.width)
    reference.addItems({"Left page", "Right page"});
  if (ids.size() > 1 && ids.contains(key))
    reference.addItem("Key layer  •  " + keyName.left(28), "key");
  if (ids.size() == 1)
    reference.setCurrentIndex(1);
  auto top = new QHBoxLayout;
  top->addWidget(new QLabel(QString("<b>%1 selected</b>").arg(ids.size())));
  top->addStretch();
  top->addWidget(new QLabel("Relative to"));
  top->addWidget(&reference);
  layout.addLayout(top);
  auto columns = new QHBoxLayout;
  columns->setSpacing(16);
  auto grid = new QGridLayout;
  grid->setSpacing(5);
  columns->addLayout(grid);
  QButtonGroup choices;
  QStringList labels = {
      "Left",       "Center X",    "Right",        "Top",
      "Center Y",   "Bottom",      "Centers",      "Equal gaps",
      "Left edges", "Right edges", "Fixed gap",    "Centers",
      "Equal gaps", "Top edges",   "Bottom edges", "Fixed gap"};
  auto add = [&](int n, Arrange mode, bool y, int row, int col) {
    auto button = new QPushButton(arrangeIcon(mode, y), labels[n]);
    button->setIconSize({21, 21});
    button->setCheckable(true);
    button->setAutoDefault(false);
    button->setAccessibleName((mode <= Arrange::End ? "Align "
                               : y                  ? "Vertical "
                                                    : "Horizontal ") +
                              labels[n]);
    choices.addButton(button, int(mode) + (y ? 8 : 0));
    grid->addWidget(button, row, col);
  };
  grid->addWidget(new QLabel("<b>Align</b>"), 0, 0, 1, 3);
  for (int n = 0; n < 6; n++)
    add(n, Arrange(n % 3), n >= 3, 1 + n / 3, n % 3);
  grid->addWidget(new QLabel("<b>Distribute</b>"), 3, 0, 1, 3);
  grid->addWidget(new QLabel("Horizontal"), 4, 1);
  grid->addWidget(new QLabel("Vertical"), 4, 2);
  QStringList rows = {"Centers", "Gaps", "Start edges", "End edges",
                      "Exact spacing"};
  for (int n = 0; n < 5; n++) {
    grid->addWidget(new QLabel(rows[n]), 5 + n, 0);
    add(6 + n, Arrange(3 + n), false, 5 + n, 1);
    add(11 + n, Arrange(3 + n), true, 5 + n, 2);
  }
  QDoubleSpinBox gap;
  gap.setDecimals(3);
  gap.setRange(0, 1200000 / factor(book.unit));
  gap.setSuffix(" " + units[book.unit]);
  gap.setValue(5000 / factor(book.unit));
  grid->addWidget(new QLabel("Gap"), 10, 0);
  grid->addWidget(&gap, 10, 1, 1, 2);
  auto side = new QVBoxLayout;
  QLabel image;
  image.setFixedSize(348, 270);
  image.setAlignment(Qt::AlignCenter);
  image.setStyleSheet("background:#dce6e1;border-radius:6px;");
  QCheckBox before("Show original");
  side->addWidget(&image);
  side->addWidget(&before);
  QLabel message;
  message.setFixedWidth(348);
  message.setMinimumHeight(52);
  message.setWordWrap(true);
  side->addWidget(&message);
  columns->addLayout(side);
  layout.addLayout(columns);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
  auto apply = buttons.button(QDialogButtonBox::Ok);
  apply->setText("Apply");
  apply->setObjectName("apply");
  layout.addWidget(&buttons);
  auto keep = buttons.addButton("Keep step", QDialogButtonBox::ActionRole);
  keep->setToolTip(
      "Keep this preview and add another operation before applying.");
  auto reset = buttons.addButton("Reset", QDialogButtonBox::ResetRole);
  Spread base = s;
  QStringList steps;
  QLabel history;
  history.setStyleSheet("color:#285c50;font-weight:600");
  layout.insertWidget(2, &history);
  std::optional<Spread> result;
  auto update = [&] {
    Arrangement op;
    op.mode = Arrange(choices.checkedId() % 8);
    op.vertical = choices.checkedId() >= 8;
    gap.setEnabled(op.mode == Arrange::FixedGap);
    op.gap = gap.value() * factor(book.unit);
    if (reference.currentData().toString() == "key")
      op.key = key;
    else
      switch (reference.currentIndex()) {
      case 1:
        op.area = paper;
        break;
      case 2:
        op.area = paper.adjusted(book.margin, book.margin, -book.margin,
                                 -book.margin);
        break;
      case 3:
      case 4:
        op.area = QRect((reference.currentIndex() - 3) * book.width, 0,
                        book.width, book.height);
        break;
      }
    reset->setEnabled(!steps.empty() || choices.checkedId() >= 0);
    history.setVisible(!steps.empty());
    history.setText("Kept    " +
                    dialog.fontMetrics().elidedText(steps.join("   →   "),
                                                    Qt::ElideLeft, 540));
    result.reset();
    keep->setEnabled(false);
    if (choices.checkedId() < 0) {
      if (!steps.empty())
        result = base;
      message.setText("Choose another operation or apply the steps together.");
      op.area.reset();
    } else
      try {
        result = arrangeLayers(base, ids, op, paper);
        keep->setEnabled(!before.isChecked());
        message.setStyleSheet("color:#275f50");
        message.setText(
            op.key ? "The key layer stays in place."
            : op.mode == Arrange::FixedGap
                ? "Spacing begins at the first edge of the reference area."
                : "Outlines mark selected artwork. Apply creates one undo "
                  "step.");
      } catch (const std::exception &error) {
        message.setStyleSheet("color:#963f28");
        message.setText(QString::fromUtf8(error.what()));
      }
    apply->setEnabled(result.has_value() && !before.isChecked());
    Book preview = book;
    if (!before.isChecked())
      preview.sheets[index] = result ? *result : base;
    auto pix = thumbnail(preview, index, {330, 252});
    QPainter p(&pix);
    p.scale(pix.width() / pix.devicePixelRatio() / paper.width(),
            pix.height() / pix.devicePixelRatio() / paper.height());
    if (op.area) {
      p.setPen(QPen(QColor("#893e98"), 0, Qt::DashLine));
      p.drawRect(*op.area);
    }
    for (int id : ids)
      if (id) {
        QPen pen(op.key == id ? QColor("#db722e") : QColor("#008060"));
        pen.setCosmetic(true);
        pen.setWidth(2);
        p.setPen(pen);
        p.drawRect(visualBounds(preview.sheets.at(index), id));
      }
    p.end();
    image.setPixmap(pix);
  };
  auto clearChoice = [&] {
    choices.setExclusive(false);
    if (choices.checkedButton())
      choices.checkedButton()->setChecked(false);
    choices.setExclusive(true);
    update();
  };
  QObject::connect(keep, &QPushButton::clicked, &dialog, [&] {
    if (!result || !choices.checkedButton())
      return;
    base = *result;
    steps << choices.checkedButton()->accessibleName();
    clearChoice();
  });
  QObject::connect(reset, &QPushButton::clicked, &dialog, [&] {
    base = s;
    steps.clear();
    before.setChecked(false);
    clearChoice();
  });
  choices.button(0)->setChecked(true);
  QObject::connect(&choices, &QButtonGroup::idClicked, &dialog, update);
  QObject::connect(&gap, &QDoubleSpinBox::valueChanged, &dialog, update);
  QObject::connect(&reference, &QComboBox::currentIndexChanged, &dialog,
                   update);
  QObject::connect(&before, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  update();
  if (dialog.exec() == QDialog::Accepted)
    return result;
  return {};
}
