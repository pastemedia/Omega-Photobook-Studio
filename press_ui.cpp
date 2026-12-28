#include "lab_presets.h"
#include "production.h"
#include "worker.h"
#include "workspace_style.h"
#include <QtWidgets>
void pressDialog(QWidget *parent, const Book &book) {
  QDialog dialog(parent);
  dialog.setWindowTitle("Binding & CMYK production");
  QFormLayout form(&dialog);
  form.setVerticalSpacing(5);
  form.setContentsMargins(14, 10, 14, 10);
  QComboBox labCombo;
  labCombo.addItem("Custom binding");
  for (const auto &p : labPresets())
    labCombo.addItem(p.name);
  form.addRow("Lab preset", &labCombo);
  QComboBox kind;
  kind.addItems(
      {"Perfect bound", "Case bound", "Layflat spreads", "Saddle stitch"});
  form.addRow("Binding", &kind);
  auto field = [&](QString label, double max, double min = 0.) {
    auto n = new QDoubleSpinBox;
    n->setDecimals(3);
    n->setRange(min, max);
    n->setSingleStep(.1);
    n->setSuffix(" mm");
    form.addRow(label, n);
    return n;
  };
  auto cal = field("Sheet caliper", 3),
       block = field("Measured block instead", 150),
       board = field("Board thickness per side", 10),
       hinge = field("Hinge per side", 25), wrap = field("Turn-in", 40),
       extra = field("Spine adjustment", 20, -20), bleed = field("Bleed", 15);
  bleed->setValue(3);
  QLineEdit title;
  form.addRow("Spine title", &title);
  QCheckBox vecText("Vector text outlines (sharp typography)");
  vecText.setChecked(true);
  form.addRow(&vecText);
  QCheckBox kBlack("K-only black text (0 0 0 K)");
  kBlack.setChecked(true);
  form.addRow(&kBlack);
  QCheckBox pdfX4Box("PDF/X-4 output intent && XMP metadata");
  pdfX4Box.setChecked(true);
  form.addRow(&pdfX4Box);
  QLabel summary;
  summary.setWordWrap(true);
  summary.setMinimumWidth(440);
  form.addRow(&summary);
  QLabel note("Use measured values. Bleed repeats edge pixels. Opaque "
              "unoccluded text exports as vector outlines with optional K-only "
              "black. Spot foil/UV layers export as /Separation plates. Verify "
              "PDF/X-4 output with your lab RIP.");
  note.setMinimumWidth(440);
  note.setWordWrap(true);
  note.setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
  note.setStyleSheet("font-size:11px;padding:2px 0;");
  form.addRow(&note);
  QPushButton profile("Select CMYK printer ICC…");
  QString path;
  form.addRow(&profile);
  QCheckBox approved(
      "I reviewed placement and binding against the lab specification.");
  form.addRow(&approved);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel);
  auto go = buttons.addButton("Export job…", QDialogButtonBox::AcceptRole);
  form.addRow(&buttons);
  Binding b;
  auto update = [&] {
    kBlack.setEnabled(vecText.isChecked());
    auto um = [](QDoubleSpinBox *n) { return qRound(n->value() * 1000); };
    b = {Binding::Kind(kind.currentIndex()),
         um(cal),
         um(block),
         um(board),
         um(hinge),
         um(wrap),
         um(bleed),
         um(extra),
         title.text(),
         vecText.isChecked(),
         vecText.isChecked() && kBlack.isChecked(),
         pdfX4Box.isChecked()};
    try {
      int spine = b.spine(book);
      summary.setText(QString("%1 interior pages  •  %2 leaves\nSpine %3 mm   "
                              "/   Cover trim %4 × %5 mm")
                          .arg(book.pages() - 2)
                          .arg(book.pages() / 2 - 1)
                          .arg(spine / 1000.)
                          .arg(b.coverWidth(book) / 1000.)
                          .arg((book.height + 2 * b.wrap) / 1000.));
      go->setEnabled(!path.isEmpty() && approved.isChecked());
    } catch (std::exception &e) {
      summary.setText(e.what());
      go->setEnabled(false);
    }
  };
  auto changed = [&] {
    approved.setChecked(false);
    update();
  };
  QObject::connect(&labCombo, &QComboBox::currentIndexChanged, &dialog,
                   [&](int idx) {
                     if (idx <= 0 || idx > labPresets().size())
                       return;
                     const auto &p = labPresets().at(idx - 1);
                     kind.setCurrentIndex(int(p.kind));
                     cal->setValue(p.caliperUm / 1000.0);
                     block->setValue(p.blockUm / 1000.0);
                     board->setValue(p.boardUm / 1000.0);
                     hinge->setValue(p.hingeUm / 1000.0);
                     wrap->setValue(p.wrapUm / 1000.0);
                     bleed->setValue(p.bleedUm / 1000.0);
                     changed();
                   });
  for (auto n : {cal, block, board, hinge, wrap, extra, bleed})
    QObject::connect(n, &QDoubleSpinBox::valueChanged, &dialog, changed);
  QObject::connect(&kind, &QComboBox::currentIndexChanged, &dialog, changed);
  QObject::connect(&title, &QLineEdit::textChanged, &dialog, changed);
  QObject::connect(&vecText, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&kBlack, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&pdfX4Box, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&approved, &QCheckBox::toggled, &dialog, update);
  QObject::connect(&profile, &QPushButton::clicked, &dialog, [&] {
    auto f = QFileDialog::getOpenFileName(&dialog, "CMYK output profile", {},
                                          "ICC (*.icc *.icm)");
    if (!f.isEmpty()) {
      path = f;
      profile.setText(QFileInfo(f).fileName());
      changed();
    }
  });
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  update();
  dialog.adjustSize();
  dialog.resize(
      fitDialogSize(&dialog, dialog.sizeHint().expandedTo(QSize(490, 0))));
  if (dialog.exec() != QDialog::Accepted || !go->isEnabled())
    return;
  auto dir = QFileDialog::getExistingDirectory(
      parent, "Parent folder for a new Omega-CMYK directory");
  if (dir.isEmpty())
    return;
  bool done = runBackground(
      parent, "Converting pages…", 1,
      [&](const std::function<bool(int, int)> &report) {
        exportPress(book, b, path, dir + "/Omega-CMYK", report);
      });
  if (!done)
    return;
  QMessageBox::information(parent, "CMYK export",
                           "Saved cover.pdf, interior.pdf and job.json in " +
                               dir + "/Omega-CMYK");
}
