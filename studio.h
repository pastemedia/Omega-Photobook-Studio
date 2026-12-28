#pragma once
#include "canvas.h"
#include "culling.h"
#include "decor.h"
#include "designer.h"
#include "flipbook.h"
#include "indian.h"
#include "layout_panel.h"
#include "placement.h"
#include "production.h"
#include "proofing.h"
#include "spread_list.h"
#include "studio_icons.h"
#include "tools_ui.h"
#include "worker.h"
#include "workspace.h"
#include "workspace_style.h"
#include <QtWidgets>
#include <functional>
#include <optional>

struct History : Book {
  QString link;
  History(const Book &b, QString pair = {}) : Book(b), link(pair) {}
};

struct Document {
  Book b;
  QString file, recovery, name, filter;
  bool dirty = false, needsRecovery = false;
  QList<History> past, future;
  QMap<QString, QSet<int>> collapsed;
  int view = 1;
  double scale = 1;
  QPointF offset;
  QList<int> selection;
  QSet<QString> selectedPhotos;
};

struct SwapSource {
  QString tab, spread, frame, photo;
};

class Studio : public QMainWindow, private Document {
  std::optional<ArtworkClip> clipboard;
  QAction *pasteAction = nullptr, *pasteHere = nullptr;
  LayoutPanel *ideas = new LayoutPanel;
  QTabWidget *inspector = new QTabWidget;
  QComboBox *libraryFilter = new QComboBox;
  QComboBox *sortPhotos = new QComboBox;
  QPushButton *flowStatus = new QPushButton;
  QLabel *sheetName = new QLabel;
  QPushButton *cropQuick = new QPushButton("Crop");
  Canvas *canvas = new Canvas;
  QListWidget *photos = new QListWidget;
  SpreadList *pages = new SpreadList;
  QLabel *info = new QLabel;
  QLineEdit *search = new QLineEdit;
  QListWidget *layers = new QListWidget;
  std::optional<SwapSource> pending;
  QWidget *swapNotice = new QWidget;
  QLabel *swapName = new QLabel;
  QLabel *swapImage = new QLabel;
  QTabBar *tabs = new QTabBar;
  QList<Document> docs;
  int current = -1, serial = 0;
  QString directory, templates;

  Spread &sheet() { return b.sheets[canvas->sheet]; }
  Frame &frame() {
    require(canvas->selected >= 0 && canvas->selected < sheet().frames.size(),
            "Click a photo on the spread first");
    return sheet().frames[canvas->selected];
  }
  int rowKey(int n) { return layers->item(n)->data(Qt::UserRole).toInt(); }

  // Layer, selection, clipboard, layout, and history (studio_layers.cpp)
  void copySelection();
  void pasteSelection(const ArtworkClip &clip, bool inPlace = false);
  void sheetChanged();
  void run(std::function<void()> fn);
  void mirrorSelection(const QList<int> &ids);
  void removeMany();
  void focusLayer(int k);
  void rebuildLayers();
  void layerAction(QString cmd);
  void arrange();
  void addLayers(QVBoxLayout *panel);
  void markTab(int i);
  void historyStep(bool redo);
  void reorderSpread(int from, int to);
  void pickSwap(int id);
  void refresh();
  void edit(std::function<void()> fn, bool anywhere = false);
  QStringList chosenPhotos() const;
  bool dropPhotos(int target, QPoint point, QStringList paths);
  void autoFill();
  void place();

  // Documents, tabs, templates, import/export, review (studio_docs.cpp)
  bool save(bool as = false);
  bool leave();
  QString label() const;
  void switchTo(int index);
  void load(Book next, QString path, QString title = {}, QString restore = {});
  int findOpen(QString path) const;
  void closeTab(int index, bool exiting = false);
  void closeEvent(QCloseEvent *e) override;
  void saveTemplate();
  void useTemplate(bool builtIn = false);
  void reviewLibrary();
  void rateLibrary(int value);
  QString importPhoto(Book &book, const QString &path, const QByteArray &data,
                      int &duplicates);
  QString importLinkedPhoto(Book &book, const QString &path, int &duplicates);
  void importPhotoPaths(const QStringList &paths);
  void importPhotos();
  void importFolder();
  void exportProofPdf();
  void exportClientProof();
  void importClientReview();
  void showClientNotes();
  void exportLab(bool singles);
  void showPreview(bool autoPlay = false);
  void crop();

public:
  Studio();
  void smokeLayers(const QString &path);
};
