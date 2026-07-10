#include "flow_ui_inspector_view.h"
#include "flow_utils.h"
#include "flow_lib.h"

#include "flow_leak_detector.h"

namespace flow
{
InspectorView::InspectorView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  main_layout_ = new QGridLayout(this);
  main_layout_->setContentsMargins(4, 4, 4, 4);
  main_layout_->setSpacing(0);

  QScrollArea* scroll = new QScrollArea(this);
  main_layout_->addWidget(scroll);

  base_ = new QWidget(scroll);
  scroll->setWidget(base_);
  scroll->setWidgetResizable(true);

  grid_ = new QGridLayout(base_);
  grid_->setContentsMargins(0, 0, 0, 0);
  grid_->setSpacing(4);
  grid_->setAlignment(Qt::AlignTop);
}

void InspectorView::SetWidgetState(QWidget* w, bool enabled, bool conflict /*= false*/)
{
  w->setEnabled(enabled);

  if (conflict)
    w->setStyleSheet(QLatin1String("QWidget{color:#fc4241;}"));
  else
    w->setStyleSheet(QString());
}

void InspectorView::paintEvent(QPaintEvent* /*event*/)
{
  QStyleOption opt;
  opt.initFrom(this);

  QPainter painter(this);
  painter.fillRect(rect(), opt.palette.color(QPalette::Window));
}
}  // namespace flow
