#pragma once
#include "flow_ui_inspector_view.h"

namespace flow
{
class ScriptEditor;

class TimelineInspectorView : public InspectorView
{
  Q_OBJECT

public:
  TimelineInspectorView(QWidget* parent = nullptr);

  QSize sizeHint() const override { return QSize(400, 1080); }

public Q_SLOTS:
  void onInspectorDataChanged(const InspectorData& inspector_data);

private Q_SLOTS:
  void onTimeEditingFinished();
  void onDurationEditingFinished();
  void onRepeatToggled(bool checked);
  void onRepeatFPSEditingFinished();
  void onTypeFadeClicked(bool checked);
  void onTypeTriggerClicked(bool checked);
  void onTypeColorClicked(bool checked);
  void onTypeScriptClicked(bool checked);
  void onColorSwatchClicked(bool checked);
  void onColorChanged(const QColor& color);
  void onScriptChanged();
  void onOscEditingFinished();
  void onValueEditingFinished();
  void onCurveCurrentIndexChanged(int index);

private:
  QLabel* name_label_ = nullptr;
  QLabel* name_edit_ = nullptr;
  QLabel* time_label_ = nullptr;
  QLineEdit* time_edit_ = nullptr;
  QLabel* duration_label_ = nullptr;
  QLineEdit* duration_edit_ = nullptr;
  QLabel* repeat_label_ = nullptr;
  QCheckBox* repeat_checkbox_ = nullptr;
  QLabel* repeat_fps_label_ = nullptr;
  QLineEdit* repeat_fps_edit_ = nullptr;
  QLabel* type_label_ = nullptr;
  QPushButton* type_fade_ = nullptr;
  QPushButton* type_trigger_ = nullptr;
  QPushButton* type_color_ = nullptr;
  QPushButton* type_script_ = nullptr;
  QLabel* color_label_ = nullptr;
  QPushButton* color_swatch_ = nullptr;
  QColor color_;
  QLabel* script_label_ = nullptr;
  ScriptEditor* script_editor_ = nullptr;
  QLabel* osc_label_ = nullptr;
  QLineEdit* osc_edit_ = nullptr;
  QLabel* value_label_ = nullptr;
  QLineEdit* value_edit_[3];
  QLabel* curve_label_ = nullptr;
  QComboBox* curve_edit_ = nullptr;
  QLabel* status_ = nullptr;
};
}  // namespace flow
