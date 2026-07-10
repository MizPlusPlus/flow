#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class TimelineInspectorView;

class InspectorEditor : public QWidget
{
  Q_OBJECT

public:
  InspectorEditor(QWidget* parent = nullptr);

  TimelineInspectorView& GetView() { return *view_; }

private:
  TimelineInspectorView* view_ = nullptr;
};
}  // namespace flow
