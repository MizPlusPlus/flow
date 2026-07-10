#pragma once
#include "flow_globals.h"
#include "etc_qt_widgets.h"

namespace flow
{
class IconButton : public QAbstractButton
{
  Q_OBJECT

public:
  IconButton(IconType icon, QWidget* parent = nullptr);

  QSize sizeHint() const override { return QSize(30, 30); }
  IconType GetIcon() const { return icon_; }
  bool GetOn() const { return on_; }
  void SetIcon(IconType icon, bool on = true);

Q_SIGNALS:
  void iconClicked(IconType icon, bool on);

protected:
  void paintEvent(QPaintEvent* event) override;
  void enterEvent(QEnterEvent* event) override;
  void leaveEvent(QEvent* event) override;

private Q_SLOTS:
  void onClicked(bool checked);

private:
  IconType icon_ = IconType::kInvalid;
  bool on_ = true;
};
}  // namespace flow
