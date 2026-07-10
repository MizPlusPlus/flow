#include "flow_ui_busy_indicator.h"

#include "flow_leak_detector.h"

namespace flow
{
BusyIndicator::BusyIndicator(QWidget* parent /* =nullptr */, Qt::WindowFlags f /* =Qt::WindowFlags() */)
  : QWidget(parent, f)
  , angle_(0)
{
  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this, &BusyIndicator::onTimeout);
}

void BusyIndicator::showEvent(QShowEvent* /*event*/)
{
  elapsed_timer_.start();
  timer_->start(10);
}

void BusyIndicator::hideEvent(QHideEvent* /*event*/)
{
  timer_->stop();
}

void BusyIndicator::paintEvent(QPaintEvent* /*event*/)
{
  int minSize = qMin(width(), height());
  qreal pen_width = (minSize * 0.15);
  int border = static_cast<int>(ceil(pen_width * 0.5 + 1.0));
  QRect r(border, border, width() - border * 2 - 1, height() - border * 2 - 1);

  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);

  // background
  painter.setBrush(Qt::NoBrush);
  painter.setPen(QPen(palette().color(QPalette::Window), pen_width));
  painter.drawEllipse(r);

  // foreground
  painter.setPen(QPen(palette().color(QPalette::Text), pen_width * 0.8));
  painter.drawArc(r, qRound(angle_ * -16), 120 * 16);
}

void BusyIndicator::onTimeout()
{
  angle_ += (elapsed_timer_.restart() * 0.2);
  update();
}

BusyOverlay::BusyOverlay(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  indicator_ = new BusyIndicator(this);

  ensurePolished();
  QColor color = palette().color(QPalette::Window);
  color.setAlpha(215);
  setStyleSheet(QStringLiteral("QWidget {background-color: %1;}").arg(color.name(QColor::HexArgb)));
}

void BusyOverlay::paintEvent(QPaintEvent* /*event*/)
{
  QPainter painter(this);
  painter.fillRect(rect(), palette().color(QPalette::Window));
}

void BusyOverlay::resizeEvent(QResizeEvent* /*event*/)
{
  QSize s = indicator_->sizeHint();
  if (s.isEmpty())
  {
    indicator_->hide();
    return;
  }

  if (s.width() > width() || s.height() > height())
  {
    // shrink to width
    float scale = width() / static_cast<float>(s.width());
    int h = qRound(s.height() * scale);
    if (h > height())
    {
      // shrink to height
      scale = height() / static_cast<float>(s.height());
      s.setWidth(qRound(s.width() * scale));
    }
    else
      s.setHeight(h);
  }

  if (s.isEmpty())
  {
    indicator_->hide();
    return;
  }

  indicator_->setGeometry(qRound((width() - s.width()) / 2.0), qRound((height() - s.height()) / 2.0), s.width(), s.height());
  indicator_->show();
}
}  // namespace flow
