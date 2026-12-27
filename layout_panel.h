#pragma once
#include "smart.h"
#include "tools_ui.h"
#include <QtWidgets>

class LayoutPanel final : public QWidget {
  QComboBox *ranking = new QComboBox;
  bool restorePriority = true;
  QComboBox *source = new QComboBox;
  QLabel *note = new QLabel;
  QListWidget *list = new QListWidget;
  QPushButton *apply = new QPushButton("Apply layout");
  QPushButton *compare = new QPushButton("Compare");
  QList<Suggestion> options;
  QList<QPixmap> images;
  QTimer delayed;
  QString caption(int row) const {
    auto &option = options.at(row);
    return QString("%1   %2    ·    %3% fit")
        .arg(row + 1)
        .arg(option.sheet.layout)
        .arg(option.fit);
  }
  void compareAll() {
    if (options.empty())
      return;
    QDialog d(this);
    d.setWindowTitle("Compare layouts");
    auto grid = new QGridLayout(&d);
    grid->setSpacing(12);
    auto screen = d.screen()->availableGeometry().size();
    int columns = screen.width() >= 1040 ? 3 : 2;
    QSize size(qMin(380, (screen.width() - 130) / columns),
               qMin(225, (screen.height() - 290) /
                             ((int(options.size()) + columns - 1) / columns)));
    grid->addWidget(
        new QLabel("<b>Choose a layout</b> &nbsp; / &nbsp; Fit estimates how "
                   "much of each original fits before crop zoom."),
        0, 0, 1, columns);
    for (int i = 0; i < options.size(); ++i) {
      auto card = new QToolButton;
      card->setText(caption(i));
      card->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
      card->setIcon(QIcon(images.at(i)));
      card->setIconSize(size);
      card->setCheckable(true);
      card->setChecked(i == list->currentRow());
      card->setStyleSheet("QToolButton{background:white;color:#183c39;padding:"
                          "10px;border:2px solid #dde6e4;border-radius:9px} "
                          "QToolButton:hover,QToolButton:checked{background:#"
                          "e7faf4;border-color:#10856f}");
      grid->addWidget(card, 1 + i / columns, i % columns);
      connect(card, &QToolButton::clicked, &d, [&, i] {
        list->setCurrentRow(i);
        d.accept();
      });
    }
    auto cancel = new QPushButton("Close");
    connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    grid->addWidget(cancel, grid->rowCount(), columns - 1);
    d.exec();
  }

public:
  QCheckBox *flow = new QCheckBox("Reflow on add or remove");
  std::function<void()> reload;
  std::function<void(Spread)> commit;
  LayoutPanel() {
    auto box = new QVBoxLayout(this);
    box->setContentsMargins(12, 12, 12, 12);
    box->setSpacing(8);
    source->addItems(
        {"On this sheet", "Add library selection", "Replace with selection"});
    source->setAccessibleName("Photos for suggestions");
    box->addWidget(source);
    ranking->addItems({"Balanced", "Least cropping", "Feature favourites"});
    ranking->setAccessibleName("Layout priority");
    ranking->setToolTip(
        "Balanced weighs crop and frame size. Least cropping maximises average "
        "fit. Feature favourites gives starred photos more space.");
    box->addWidget(ranking);
    connect(ranking, &QComboBox::currentIndexChanged, this, [this] {
      restorePriority = false;
      if (reload)
        reload();
    });
    note->setWordWrap(true);
    box->addWidget(note);
    list->setObjectName("ranked");
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);
    list->setWrapping(false);
    list->setFlow(QListView::TopToBottom);
    list->setIconSize({204, 102});
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setSpacing(4);
    box->addWidget(list, 1);
    flow->setToolTip(
        "After applying, additions and deletions choose the highest-ranked "
        "arrangement on this sheet. Dropping on a photo still replaces it.");
    box->addWidget(flow);
    auto buttons = new QHBoxLayout;
    apply->setObjectName("primary");
    buttons->addWidget(compare);
    buttons->addWidget(apply);
    box->addLayout(buttons);
    delayed.setSingleShot(true);
    connect(&delayed, &QTimer::timeout, this, [this] {
      if (reload)
        reload();
    });
    connect(source, &QComboBox::currentIndexChanged, this, [this] {
      if (reload)
        reload();
    });
    connect(compare, &QPushButton::clicked, this, [this] { compareAll(); });
    connect(apply, &QPushButton::clicked, this, [this] {
      int i = list->currentRow();
      if (i < 0 || i >= options.size())
        return;
      Spread next = options[i].sheet;
      next.reflow = flow->isChecked();
      {
        QSignalBlocker block(source);
        source->setCurrentIndex(0);
      }
      commit(next);
    });
    connect(list, &QListWidget::itemDoubleClicked, apply, &QPushButton::click);
  }
  void schedule(bool changed) {
    if (changed) {
      QSignalBlocker block(source);
      source->setCurrentIndex(0);
      flow->setChecked(true);
      restorePriority = true;
    }
    apply->setEnabled(false);
    compare->setEnabled(false);
    delayed.start(100);
  }
  void updateIdeas(const Book &b, int index, QStringList selected) {
    delayed.stop();
    list->clear();
    options.clear();
    images.clear();
    auto &sheet = b.sheets.at(index);
    try {
      Book draft = b;
      if (restorePriority) {
        QSignalBlocker block(ranking);
        ranking->setCurrentIndex(int(sheet.priority));
        restorePriority = false;
      }
      draft.sheets[index].priority = LayoutPriority(ranking->currentIndex());
      int mode = source->currentIndex();
      if (!mode && !sheet.frames.empty())
        selected.clear();
      if (mode)
        require(!selected.empty(),
                "Select photos on the left. Use Shift or Ctrl for several.");
      if (mode == 2) {
        for (auto &f : sheet.frames)
          require(!f.pinned && !sheet.blocked(f.layer) &&
                      !sheet.hidden(f.layer) && !f.layer.parent,
                  "Unlock, show and ungroup the existing photos first.");
        draft.sheets[index].frames.clear();
      }
      options = suggestions(draft, index, selected);
      for (int i = 0; i < options.size(); ++i) {
        draft.sheets[index] = options[i].sheet;
        auto image = thumbnail(draft, index, {420, 230});
        images << image;
        QIcon icon(image);
        icon.addPixmap(image, QIcon::Selected);
        auto item = new QListWidgetItem(icon, caption(i), list);
        item->setSizeHint({230, 138});
        item->setToolTip("Fit estimates the average visible area before zoom. "
                         "Double-click to apply.");
      }
      list->setCurrentRow(0);
      note->setText(QString("%1 photos   ·   Best match first. %2")
                        .arg(options.first().sheet.frames.size())
                        .arg(mode == 2 ? "Replaces placed photos."
                                       : "Keeps photo order."));
    } catch (const std::exception &e) {
      note->setText(QString::fromUtf8(e.what()));
    }
    apply->setEnabled(!options.empty());
    compare->setEnabled(!options.empty());
  }
};
