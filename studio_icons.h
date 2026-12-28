#pragma once
#include <QtWidgets>

QIcon commandIcon(const QString &name);
QIcon toolIcon(const QString &name);

class ElidedLabel : public QLabel {
  QString full;

public:
  explicit ElidedLabel(const QString &text = {}, QWidget *parent = nullptr);
  void setText(const QString &text);

protected:
  void resizeEvent(QResizeEvent *event) override;

private:
  void updateElided();
};
