#include "flow_ui_title.h"

#include "flow_leak_detector.h"

namespace flow
{
Title::Title(const QString& text, QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setObjectName(QLatin1String("title"));

  QHBoxLayout* internal_layout = new QHBoxLayout(this);
  internal_layout->setContentsMargins(QMargins(0, 0, 0, 0));

  bar_ = new QWidget(this);
  bar_->setAutoFillBackground(true);
  bar_->setFixedWidth(6);
  internal_layout->addWidget(bar_);

  layout_ = new QHBoxLayout();
  layout_->setContentsMargins(QMargins(3, 3, 3, 3));
  internal_layout->addLayout(layout_);
  layout_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

  label_ = new QLabel(text, this);
  layout_->addWidget(label_);
  layout_->addSpacing(10);

  UpdateStyle();
}

void Title::SetFocusWidget(QWidget* w)
{
  if (focus_widget_ == w)
    return;

  if (focus_widget_)
    focus_widget_->removeEventFilter(this);

  focus_widget_ = w;

  if (focus_widget_)
    focus_widget_->installEventFilter(this);

  UpdateStyle();
}

void Title::UpdateStyle()
{
  if (focus_widget_ && focus_widget_->hasFocus())
  {
    setStyleSheet(QLatin1String("QWidget#title { color: #ffffff; background: #163b60; }"));
    bar_->setStyleSheet(QLatin1String("QWidget { background: #2c76c0; }"));
    label_->setStyleSheet(QLatin1String("QLabel { color: #ffffff; }"));
  }
  else
  {
    setStyleSheet(QString());
    bar_->setStyleSheet(QLatin1String("QWidget { background: transparent; }"));
    label_->setStyleSheet(QString());
  }

  update();
}

bool Title::eventFilter(QObject* watched, QEvent* event)
{
  switch (event->type())
  {
    case QEvent::FocusIn:
    case QEvent::FocusOut: UpdateStyle(); break;
    default: break;
  }

  return QWidget::eventFilter(watched, event);
}

void Title::mousePressEvent(QMouseEvent* event)
{
  if (focus_widget_)
    focus_widget_->setFocus();

  event->accept();
}

void Title::paintEvent(QPaintEvent* /*event*/)
{
  QStyleOption opt;

  opt.initFrom(this);
  QPainter painter(this);

  painter.fillRect(rect(), opt.palette.color(QPalette::Window));
}
}  // namespace flow
