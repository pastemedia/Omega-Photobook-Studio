#pragma once
#include <QtWidgets>
#include <functional>

inline bool studioDark(const QWidget *w = nullptr) {
  if (w && w->window() && w->window()->property("omegaDark").isValid())
    return w->window()->property("omegaDark").toBool();
  return QSettings("Omega", "Photobook Studio").value("dark", false).toBool();
}

inline QSize fitDialogSize(QWidget *dialog, QSize preferred) {
  auto *screen =
      dialog->screen() ? dialog->screen() : QGuiApplication::primaryScreen();
  QSize avail =
      screen ? screen->availableGeometry().size() : QSize(1280, 720);
  QSize usable(qMax(640, avail.width() - 24), qMax(480, avail.height() - 56));
  return preferred.boundedTo(usable);
}

inline QString studioStyle(bool dark) {
  QString css = R"(
 QMainWindow, QWidget#library, QWidget#navigation, QWidget#inspector, QWidget#context, QWidget#papers, QWidget#layersPage, QWidget#ideas {background:PANEL;color:INK}
 QSplitter::handle{background:LINE;width:1px}
 QMenuBar {background:PANEL;color:INK;padding:3px}
 QMenuBar::item{padding:4px 10px}
 QMenuBar::item:selected{background:TINT;color:ACCENT;border-radius:4px}
 QToolBar{background:#172835;border:none;spacing:2px;padding:4px 5px}
 QToolBar::separator{background:#405360;width:1px;margin:5px 2px}
 QToolBar QToolButton{color:#f1f6f7;padding:5px 6px;border-radius:6px}
 QToolBar QToolButton:hover,QToolBar QToolButton:checked{background:#355267}
 QToolBar QToolButton#qt_toolbar_ext_button{min-width:24px;border:none;background:transparent;padding:0;margin-left:2px}
 QToolBar QToolButton#qt_toolbar_ext_button:hover{background:transparent}
 QLabel#brand{color:#86edd1;font-weight:800;letter-spacing:1.2px;padding:0 10px}
 QWidget#strip {background:BASE;border-bottom:1px solid LINE}
 QWidget#strip QTabBar::tab {background:BASE;color:INK;padding:9px 14px;border-right:1px solid LINE}
 QWidget#strip QTabBar::tab:selected{background:PANEL;color:ACCENT;border-bottom:3px solid ACCENT}
 QTabWidget::pane{border:none;background:PANEL}
 QTabWidget QTabBar::tab{background:PANEL;color:INK;padding:12px 9px;border-bottom:2px solid LINE}
 QTabWidget QTabBar::tab:selected{color:ACCENT;border-bottom:2px solid ACCENT;font-weight:bold}
 QListWidget{border:0;padding:3px;background:PANEL;color:INK;outline:none}
 QListWidget::item{padding:6px;border:1px solid transparent;border-radius:7px}
 QListWidget::item:hover{background:BASE}
 QListWidget::item:selected{background:TINT;border:1px solid ACCENT;color:INK}
 QListWidget#ranked::item{background:BASE;padding:3px;border:2px solid transparent}
 QListWidget#ranked::item:selected{background:TINT;border:2px solid ACCENT}
 QLabel{padding:4px;color:INK}
 QLabel#section{font-weight:700;padding:7px 3px;font-size:15px}
 QCheckBox{color:INK;padding:4px}
 QLineEdit,QComboBox{padding:7px;background:BASE;color:INK;border:1px solid LINE;border-radius:6px}
 QLineEdit:focus,QComboBox:focus{border-color:ACCENT}
 QPushButton{padding:7px 9px;background:BASE;color:INK;border:1px solid LINE;border-radius:6px}
 QPushButton:hover,QPushButton:checked{background:TINT;color:ACCENT;border-color:ACCENT}
 QPushButton#primary{background:#08745f;color:white;border-color:#08745f;font-weight:bold}
 QPushButton#primary:hover{background:#0c886e}
 QPushButton:disabled,QPushButton#primary:disabled{background:BASE;color:#83949e;border-color:LINE}
 QStatusBar{background:BASE;color:INK;padding:2px}
 QScrollBar:vertical{background:PANEL;width:10px}
 QScrollBar::handle:vertical{background:#96aaa9;min-height:24px;border-radius:4px}
 QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0}
 QDialog{background:PANEL;color:INK}
 QDialog QLabel,QDialog QCheckBox,QDialog QRadioButton,QDialog QGroupBox{color:INK}
 QDialog QListWidget,QDialog QLineEdit,QDialog QComboBox,QDialog QSpinBox,QDialog QDoubleSpinBox,QDialog QTextEdit{background:BASE;color:INK;border:1px solid LINE}
 QDialog QListWidget::item:hover{background:TINT;color:INK}
 QDialog QPushButton{background:BASE;color:INK;border:1px solid LINE}
 QDialog QPushButton:hover{background:TINT;color:ACCENT;border-color:ACCENT}
 QDialog QPushButton:disabled{background:BASE;color:#83949e;border-color:LINE}
 )";
  return css.replace("PANEL", dark ? "#202e39" : "#ffffff")
      .replace("BASE", dark ? "#16222e" : "#f1f5f7")
      .replace("INK", dark ? "#e3edf1" : "#253949")
      .replace("LINE", dark ? "#394957" : "#dae3e8")
      .replace("TINT", dark ? "#17453f" : "#e4f5ef")
      .replace("ACCENT", dark ? "#75dec5" : "#08725d");
}

inline void findCommand(QMainWindow *window) {
  QDialog dialog(window);
  dialog.setWindowTitle("Find a command");
  dialog.resize(fitDialogSize(&dialog, {540, 380}));
  auto layout = new QVBoxLayout(&dialog);
  QLineEdit query;
  query.setPlaceholderText("Search tools, layouts and export commands");
  QListWidget matches;
  matches.setMinimumSize(460, 300);
  layout->addWidget(&query);
  layout->addWidget(&matches);
  QList<QAction *> actions;
  auto filter = [&] {
    matches.clear();
    actions.clear();
    const QString needle = query.text().trimmed();
    std::function<void(QMenu *, const QString &)> walk =
        [&](QMenu *menu, const QString &prefix) {
          if (!menu)
            return;
          for (auto a : menu->actions()) {
            if (!a->isEnabled() || a->isSeparator())
              continue;
            QString label = a->text();
            label.remove('&');
            if (a->menu()) {
              walk(a->menu(), prefix + " / " + label);
              continue;
            }
            auto text = QString("%1    /    %2      %3")
                            .arg(prefix, label, a->shortcut().toString());
            QString haystack =
                text + " " + a->toolTip() + " " + a->statusTip();
            if (needle.isEmpty() ||
                haystack.contains(needle, Qt::CaseInsensitive)) {
              actions << a;
              matches.addItem(text);
            }
          }
        };
    for (auto menu : window->menuBar()->actions()) {
      if (!menu->menu())
        continue;
      QString root = menu->text();
      root.remove('&');
      walk(menu->menu(), root);
    }
    if (matches.count())
      matches.setCurrentRow(0);
  };
  QObject::connect(&query, &QLineEdit::textChanged, &dialog, filter);
  QObject::connect(&query, &QLineEdit::returnPressed, &dialog, [&] {
    if (matches.count() && matches.currentRow() >= 0)
      dialog.accept();
  });
  QObject::connect(&matches, &QListWidget::itemActivated, &dialog,
                   &QDialog::accept);
  for (int direction : {-1, 1}) {
    auto shortcut = new QShortcut(
        QKeySequence(direction < 0 ? Qt::Key_Up : Qt::Key_Down), &dialog);
    QObject::connect(shortcut, &QShortcut::activated, &dialog, [&, direction] {
      if (matches.count())
        matches.setCurrentRow(
            qBound(0, matches.currentRow() + direction, matches.count() - 1));
    });
  }
  filter();
  if (dialog.exec() && matches.currentRow() >= 0 &&
      matches.currentRow() < actions.size())
    actions[matches.currentRow()]->trigger();
}
