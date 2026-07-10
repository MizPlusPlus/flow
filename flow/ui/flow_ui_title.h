#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class Title : public QWidget
{
  Q_OBJECT

public:
  explicit Title(const QString& text, QWidget* parent = nullptr);

  QString GetText() const { return label_->text(); }
  void SetText(const QString& text) { label_->setText(text); }
  void SetFocusWidget(QWidget* w);
  bool eventFilter(QObject* watched, QEvent* event) override;
  QHBoxLayout* titleLayout() { return layout_; }

protected:
  void mousePressEvent(QMouseEvent* event) override;
  void paintEvent(QPaintEvent* event) override;

private:
  QHBoxLayout* layout_ = nullptr;
  QWidget* bar_ = nullptr;
  QLabel* label_ = nullptr;
  QPointer<QWidget> focus_widget_;

  void UpdateStyle();
};
}  // namespace flow
