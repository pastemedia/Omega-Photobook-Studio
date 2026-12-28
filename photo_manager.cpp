#include "culling.h"
#include "photo_detail.h"
#include "worker.h"
#include "workspace_style.h"
#include <QtWidgets>

namespace {
class ReviewImage final : public QWidget {
  QImage image;
  bool detail = false;

public:
  ReviewImage() {
    setMinimumSize(140, 130);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  }
  void set(const Asset &a, bool zoom) {
    image = photoDetail(a, zoom ? 2560 : 1024);
    detail = zoom;
    update();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#132532"));
    if (image.isNull())
      return;
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    auto size = image.size().scaled(this->size(), Qt::KeepAspectRatio);
    if (detail)
      size *= 2;
    QRect target(QPoint(), size);
    target.moveCenter(rect().center());
    p.drawImage(target, image);
  }
};
bool lowRes(const Asset &a) {
  return qMax(a.pixels.width(), a.pixels.height()) < 1000 ||
         qint64(a.pixels.width()) * a.pixels.height() < 500000;
}
QString flag(Pick p) {
  return p == Pick::Keep ? "Keep" : p == Pick::Reject ? "Reject" : "Unmarked";
}
QString findings(const PhotoReview &r, const Asset &a) {
  QStringList labels;
  if (!r.match.isEmpty())
    labels << "Similar";
  if (r.soft)
    labels << "Soft";
  if (r.lowDetail)
    labels << "Low detail";
  if (lowRes(a))
    labels << "Low res";
  if (r.protectedPhoto)
    labels << "Protected";
  return labels.isEmpty() ? "Clear" : labels.join(" · ");
}
} // namespace

bool photoManager(QWidget *parent, Book &draft) {
  QList<PhotoReview> results;
  bool ok = runBackground(
      parent, "Checking sharpness, matches and events…", 2 * draft.order.size(),
      [&](const std::function<bool(int, int)> &report) {
        results = reviewPhotos(draft, [&](int i, int total) {
          return i % 8 == 0 ? report(i, total) : true;
        });
      });
  if (!ok || results.isEmpty() && !draft.order.isEmpty()) {
    if (!ok)
      return false;
    require(!results.isEmpty(), "Import photographs before starting a review.");
  }
  require(!results.isEmpty(), "Import photographs before starting a review.");
  QDialog d(parent);
  d.setWindowTitle("Photo review");
  d.setObjectName("photoReview");
  d.resize(fitDialogSize(&d, {1170, 760}));
  bool dark = studioDark(parent);
  QString css = R"(
 QDialog{background:BG;color:INK}
 QLabel{color:INK;padding:3px}
 QLabel#headline{font-size:19px;font-weight:700}
 QTableWidget{border:1px solid BORDER;border-radius:7px;background:SURFACE;color:INK;selection-background-color:SEL_BG;selection-color:SEL_FG;outline:none}
 QTableWidget::item:selected{background:SEL_BG;color:SEL_FG}
 QHeaderView::section{padding:7px;background:HDR_BG;color:HDR_FG;border:none;font-weight:bold}
 QPushButton{background:SURFACE;border-radius:6px;border:1px solid BORDER;color:INK;padding:7px}
 QPushButton:hover,QPushButton:checked{background:SEL_BG;border-color:ACCENT;color:SEL_FG}
 QPushButton#commit{background:#086e5e;color:white;border-color:#086e5e;padding:8px 18px;font-weight:bold}
 QPushButton#commit:hover{background:#0e8774;color:white}
 QPushButton#rate{color:RATE_FG;padding:6px}
 QLineEdit,QComboBox{background:SURFACE;color:INK;border-radius:5px;border:1px solid BORDER;padding:7px}
 )";
  d.setStyleSheet(css.replace("SURFACE", dark ? "#202e39" : "#ffffff")
                      .replace("BG", dark ? "#16222e" : "#f3f6f8")
                      .replace("BORDER", dark ? "#394957" : "#ccd9de")
                      .replace("HDR_BG", dark ? "#253643" : "#e4edee")
                      .replace("HDR_FG", dark ? "#cfe0e8" : "#30525c")
                      .replace("SEL_BG", dark ? "#17453f" : "#d2f1e9")
                      .replace("SEL_FG", dark ? "#e7f7f2" : "#103e37")
                      .replace("ACCENT", dark ? "#75dec5" : "#18826c")
                      .replace("RATE_FG", dark ? "#f2c478" : "#986010")
                      .replace("INK", dark ? "#e3edf1" : "#1c3441"));
  auto box = new QVBoxLayout(&d);
  box->setContentsMargins(18, 14, 18, 14);
  box->setSpacing(10);
  auto heading = new QHBoxLayout;
  auto title = new QLabel("Photo review");
  title->setObjectName("headline");
  heading->addWidget(title);
  auto totals = new QLabel;
  heading->addWidget(totals, 1);
  auto reset = new QPushButton("Restore original flags");
  reset->setToolTip("Discard proposed pick and reject decisions, keeping event "
                    "and rating changes.");
  heading->addWidget(reset);
  box->addLayout(heading);
  auto tools = new QHBoxLayout;
  auto filter = new QComboBox;
  filter->addItems({"All photos", "Similar photos", "Possible blur",
                    "Low detail", "Rejected", "Kept", "Unmarked",
                    "4 stars and up", "No event", "Low resolution"});
  auto search = new QLineEdit;
  search->setPlaceholderText("Find by filename or event");
  search->setClearButtonEnabled(true);
  auto visible = new QLabel;
  tools->addWidget(filter);
  tools->addWidget(search, 1);
  tools->addWidget(visible);
  box->addLayout(tools);
  auto split = new QSplitter;
  box->addWidget(split, 1);
  auto table = new QTableWidget(results.size(), 5);
  table->setHorizontalHeaderLabels(
      {"Photograph", "Rating", "Decision", "Findings", "Event"});
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::ExtendedSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setTextElideMode(Qt::ElideMiddle);
  table->setShowGrid(false);
  table->setIconSize({56, 42});
  table->verticalHeader()->hide();
  table->verticalHeader()->setDefaultSectionSize(51);
  table->horizontalHeader()->setMinimumSectionSize(65);
  table->setColumnWidth(0, 225);
  table->setColumnWidth(1, 68);
  table->setColumnWidth(2, 88);
  table->setColumnWidth(3, 152);
  table->setColumnWidth(4, 135);
  table->horizontalHeader()->setStretchLastSection(true);
  split->addWidget(table);
  auto view = new QWidget;
  auto preview = new QVBoxLayout(view);
  preview->setContentsMargins(12, 0, 0, 0);
  auto current = new QLabel;
  current->setTextFormat(Qt::PlainText);
  current->setWordWrap(true);
  auto mainImage = new ReviewImage;
  auto other = new QLabel;
  other->setTextFormat(Qt::PlainText);
  other->setWordWrap(true);
  auto matchImage = new ReviewImage;
  preview->addWidget(current);
  preview->addWidget(mainImage, 1);
  preview->addWidget(other);
  preview->addWidget(matchImage, 1);
  auto zoom = new QPushButton("Inspect centre   ·   2×");
  zoom->setCheckable(true);
  preview->addWidget(zoom);
  auto eventName = new QLabel;
  eventName->setTextFormat(Qt::PlainText);
  eventName->setWordWrap(true);
  preview->addWidget(eventName);
  auto detail = new QLabel;
  detail->setWordWrap(true);
  preview->addWidget(detail);
  split->addWidget(view);
  split->setSizes({685, 440});
  auto actions = new QHBoxLayout;
  box->addLayout(actions);
  auto footer = new QLabel(
      "Proposed flags and events are ready to review. Reject excludes photos "
      "from automatic placement. Originals and placed photos stay intact.");
  footer->setWordWrap(true);
  box->addWidget(footer);
  auto end = new QHBoxLayout;
  end->addWidget(new QLabel("Ctrl / Shift for multiple photos    ·    0–5 rate "
                            "   ·    P keep    ·    X reject    ·    U clear"));
  end->addStretch();
  auto cancel = new QPushButton("Cancel"),
       apply = new QPushButton("Apply review");
  apply->setObjectName("commit");
  end->addWidget(cancel);
  end->addWidget(apply);
  box->addLayout(end);
  QObject::connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
  QObject::connect(apply, &QPushButton::clicked, &d, &QDialog::accept);
  auto index = [&](int row) {
    return table->item(row, 0)->data(Qt::UserRole).toInt();
  };
  auto updateRow = [&](int row) {
    auto &r = results.at(index(row));
    auto &a = draft.assets.constFind(r.id).value();
    table->item(row, 1)->setText(a.stars ? QString::number(a.stars) + " ★"
                                         : "–");
    table->item(row, 2)->setText(flag(r.proposal));
    table->item(row, 2)->setForeground(QColor(
        r.proposal == Pick::Reject ? (dark ? "#ff8e7a" : "#af4530")
        : r.proposal == Pick::Keep ? (dark ? "#6fe3c4" : "#08745e")
                                   : (dark ? "#9ab0bc" : "#677984")));
    table->item(row, 3)->setText(findings(r, a));
    table->item(row, 4)->setText(r.event);
    for (int c = 0; c < 5; ++c)
      table->item(row, c)->setToolTip(table->item(row, c)->text());
  };
  for (int i = 0; i < results.size(); ++i) {
    const auto &r = results.at(i);
    const auto &a = draft.assets.constFind(r.id).value();
    for (int c = 0; c < 5; ++c)
      table->setItem(i, c, new QTableWidgetItem);
    auto item = table->item(i, 0);
    item->setData(Qt::UserRole, i);
    item->setText(a.name);
    auto image = QPixmap::fromImage(
        a.proxy.scaled(56, 42, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QIcon icon(image);
    icon.addPixmap(image, QIcon::Selected);
    item->setIcon(icon);
    updateRow(i);
  }
  table->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
  table->setSortingEnabled(true);
  auto show = [&] {
    int row = table->currentRow();
    bool valid = row >= 0 && !table->isRowHidden(row);
    view->setVisible(valid);
    if (!valid)
      return;
    auto &r = results.at(index(row));
    auto &a = draft.assets.constFind(r.id).value();
    current->setText(QString("%1   ·   %2 × %3   ·   %4")
                         .arg(a.name)
                         .arg(a.pixels.width())
                         .arg(a.pixels.height())
                         .arg(flag(r.proposal)));
    mainImage->set(a, zoom->isChecked());
    bool pair = !r.match.isEmpty();
    other->setVisible(pair);
    matchImage->setVisible(pair);
    if (pair) {
      const auto &ref = draft.assets.constFind(r.match).value();
      other->setText("Similar to   /   " + ref.name);
      matchImage->set(ref, zoom->isChecked());
    }
    eventName->setText(r.event.isEmpty() ? QString("No event assigned")
                                         : "Event   /   " + r.event);
    QString note =
        r.lowDetail ? "Insufficient detail to judge sharpness. Review manually."
                    : QString("Edge strength %1   ·   %2")
                          .arg(r.sharpness, 0, 'f', 1)
                          .arg(findings(r, a));
    if (lowRes(a))
      note += "\nLow resolution — may warn in Preflight (< 250 ppi).";
    detail->setText(note);
  };
  auto refresh = [&] {
    int shown = 0, first = -1, rejects = 0, dupes = 0, soft = 0, kept = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
      auto &r = results.at(index(row));
      auto &a = draft.assets.constFind(r.id).value();
      rejects += r.proposal == Pick::Reject;
      kept += r.proposal == Pick::Keep;
      dupes += !r.match.isEmpty();
      soft += r.soft;
      bool flags[] = {true,
                      !r.match.isEmpty(),
                      r.soft,
                      r.lowDetail,
                      r.proposal == Pick::Reject,
                      r.proposal == Pick::Keep,
                      r.proposal == Pick::Unmarked,
                      a.stars >= 4,
                      r.event.isEmpty(),
                      lowRes(a)};
      bool ok = flags[filter->currentIndex()] &&
                (a.name + " " + r.event)
                    .contains(search->text(), Qt::CaseInsensitive);
      table->setRowHidden(row, !ok);
      if (ok) {
        ++shown;
        if (first < 0)
          first = row;
      }
    }
    if (table->currentRow() < 0 || table->isRowHidden(table->currentRow())) {
      table->clearSelection();
      table->setCurrentCell(first, 0);
    }
    totals->setText(
        QString(
            "%1 kept    ·    %2 rejected    ·    %3 similar    ·    %4 soft")
            .arg(kept)
            .arg(rejects)
            .arg(dupes)
            .arg(soft));
    visible->setText(QString("%1 of %2").arg(shown).arg(results.size()));
    show();
  };
  QObject::connect(table->horizontalHeader(),
                   &QHeaderView::sortIndicatorChanged, &d, refresh,
                   Qt::QueuedConnection);
  QObject::connect(filter, &QComboBox::currentIndexChanged, &d, refresh);
  QObject::connect(search, &QLineEdit::textChanged, &d, refresh);
  QObject::connect(zoom, &QPushButton::toggled, &d, show);
  QObject::connect(table, &QTableWidget::currentCellChanged, &d, show);
  QObject::connect(reset, &QPushButton::clicked, &d, [&] {
    table->setSortingEnabled(false);
    for (int row = 0; row < table->rowCount(); ++row) {
      auto &r = results[index(row)];
      r.proposal = draft.assets.constFind(r.id)->pick;
      updateRow(row);
    }
    table->setSortingEnabled(true);
    refresh();
  });
  auto action = [&](QString text, QString key,
                    std::function<void(PhotoReview &, Asset &)> fn) {
    auto btn = new QPushButton(text);
    btn->setAutoDefault(false);
    if (key.size() && key[0].isDigit())
      btn->setObjectName("rate");
    actions->addWidget(btn);
    if (!key.isEmpty()) {
      auto shortcut = new QShortcut(QKeySequence(key), table);
      shortcut->setContext(Qt::WidgetWithChildrenShortcut);
      QObject::connect(shortcut, &QShortcut::activated, btn,
                       &QPushButton::click);
    }
    QObject::connect(btn, &QPushButton::clicked, &d, [&, fn] {
      auto rows = table->selectionModel()->selectedRows();
      if (rows.isEmpty())
        return;
      table->setSortingEnabled(false);
      for (auto item : rows) {
        if (table->isRowHidden(item.row()))
          continue;
        auto &r = results[index(item.row())];
        fn(r, draft.assets[r.id]);
        updateRow(item.row());
      }
      table->setSortingEnabled(true);
      refresh();
      table->setFocus();
    });
  };
  action("Keep", "P", [](PhotoReview &r, Asset &) { r.proposal = Pick::Keep; });
  action("Reject", "X",
         [](PhotoReview &r, Asset &) { r.proposal = Pick::Reject; });
  action("Clear flag", "U",
         [](PhotoReview &r, Asset &) { r.proposal = Pick::Unmarked; });
  actions->addSpacing(10);
  for (int i = 0; i <= 5; ++i)
    action(i ? QString::number(i) + " ★" : "Unrate", QString::number(i),
           [i](PhotoReview &r, Asset &a) {
             a.stars = i;
             if (i >= 4 && a.pick == Pick::Unmarked &&
                 r.proposal == Pick::Reject)
               r.proposal = Pick::Keep;
           });
  actions->addStretch();
  auto tag = new QPushButton("Assign event…");
  actions->addWidget(tag);
  QObject::connect(tag, &QPushButton::clicked, &d, [&] {
    bool ok = false;
    auto event = QInputDialog::getText(&d, "Assign event",
                                       "Event name for selected photos",
                                       QLineEdit::Normal, {}, &ok)
                     .trimmed();
    if (!ok)
      return;
    table->setSortingEnabled(false);
    for (auto item : table->selectionModel()->selectedRows()) {
      if (table->isRowHidden(item.row()))
        continue;
      results[index(item.row())].event = event;
      updateRow(item.row());
    }
    table->setSortingEnabled(true);
    refresh();
  });
  refresh();
  table->setFocus();
  if (!d.exec())
    return false;
  applyReview(draft, results);
  return true;
}
