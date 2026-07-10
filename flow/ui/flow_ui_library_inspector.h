#pragma once
#include "flow_ui_inspector_view.h"

namespace flow
{
class LibraryInspector : public InspectorView
{
  Q_OBJECT

public:
  LibraryInspector(QWidget* parent = nullptr);

  QSize sizeHint() const override { return QSize(200, 400); }

public Q_SLOTS:
  void onInspectorDataChanged(const InspectorData& inspector_data);

private Q_SLOTS:
  void onNameEditingFinished();
  void onValueEditingFinished();
  void onOscEditingFinished();
  void onDurationEditingFinished();

private:
  QLabel* name_label_ = nullptr;
  QLineEdit* name_edit_ = nullptr;
  QLabel* value_label_ = nullptr;
  QLineEdit* value_edit_ = nullptr;
  QLabel* osc_label_ = nullptr;
  QLineEdit* osc_edit_ = nullptr;
  QLabel* duration_label_ = nullptr;
  QLineEdit* duration_edit_ = nullptr;
};
}  // namespace flow
