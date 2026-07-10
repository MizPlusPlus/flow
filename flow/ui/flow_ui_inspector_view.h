#pragma once
#include "flow_ui_inspector_data.h"
#include "etc_qt_widgets.h"

namespace flow
{
class InspectorView : public QWidget
{
  Q_OBJECT

public:
  InspectorView(QWidget* parent = nullptr);

  static void SetWidgetState(QWidget* w, bool enabled, bool conflict = false);

Q_SIGNALS:
  void inspectorDataEdited(const InspectorData& inspector_data);

protected:
  QGridLayout* main_layout_ = nullptr;
  QWidget* base_ = nullptr;
  QGridLayout* grid_ = nullptr;

  void paintEvent(QPaintEvent* event) override;
};
}  // namespace flow
