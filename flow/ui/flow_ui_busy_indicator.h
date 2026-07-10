#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class BusyIndicator : public QWidget
{
  Q_OBJECT

public:
  BusyIndicator(QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());

  QSize sizeHint() const override { return QSize(64, 64); }

private Q_SLOTS:
  void onTimeout();

protected:
  void showEvent(QShowEvent* event) override;
  void hideEvent(QHideEvent* event) override;
  void paintEvent(QPaintEvent* event) override;

private:
  QTimer* timer_;
  QElapsedTimer elapsed_timer_;
  qreal angle_;
};

class BusyOverlay : public QWidget
{
  Q_OBJECT

public:
  BusyOverlay(QWidget* parent = nullptr);

protected:
  void paintEvent(QPaintEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;

private:
  BusyIndicator* indicator_ = nullptr;
};
}  // namespace flow
