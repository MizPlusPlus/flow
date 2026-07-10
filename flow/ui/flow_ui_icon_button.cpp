#include "flow_ui_icon_button.h"
#include "flow_lib.h"
#include "flow_ui_icons.h"

#include "flow_leak_detector.h"

namespace flow
{
IconButton::IconButton(IconType icon, QWidget* parent /*= nullptr*/)
  : QAbstractButton(parent)
{
  setCursor(Qt::PointingHandCursor);
  SetIcon(icon);
  connect(this, &QAbstractButton::clicked, this, &IconButton::onClicked);
}

void IconButton::SetIcon(IconType icon, bool on /*= true*/)
{
  if (icon_ == icon && on_ == on)
    return;

  icon_ = icon;
  on_ = on;

  switch (icon_)
  {
    case IconType::kSeekStart: setToolTip(tr("To Start")); break;
    case IconType::kSeekPrev: setToolTip(tr("Previous")); break;
    case IconType::kPlay: setToolTip(tr("Play")); break;
    case IconType::kPause: setToolTip(tr("Pause")); break;
    case IconType::kSeekNext: setToolTip(tr("Next")); break;
    case IconType::kSeekEnd: setToolTip(tr("To End")); break;
    case IconType::kLoop: setToolTip(on_ ? tr("Loop: On") : tr("Loop: Off")); break;
    case IconType::kSpeaker: setToolTip(on_ ? tr("Audio: On") : tr("Audio: Off")); break;
    case IconType::kNetwork: setToolTip(on_ ? tr("Network Output: On") : tr("Network Output: Off")); break;
    default: setToolTip(QString()); break;
  }

  update();
}

void IconButton::onClicked(bool /*checked*/)
{
  emit iconClicked(icon_, on_);
}

void IconButton::paintEvent(QPaintEvent* /*event*/)
{
  QPainter painter(this);
  IconKey icon(icon_, size(), devicePixelRatioF());
  if (!on_)
    icon.pen = QColor(80, 80, 80);
  if (underMouse())
    icon.brush = QColor(22, 59, 96);
  painter.drawImage(0, 0, FLOWICONS.Get(icon));
}

void IconButton::enterEvent(QEnterEvent* event)
{
  QAbstractButton::enterEvent(event);
  update();
}

void IconButton::leaveEvent(QEvent* event)
{
  QAbstractButton::leaveEvent(event);
  update();
}
}  // namespace flow
