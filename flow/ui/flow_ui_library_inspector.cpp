#include "flow_ui_library_inspector.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
LibraryInspector::LibraryInspector(QWidget* parent /*= nullptr*/)
  : InspectorView(parent)
{
  int row = 0;
  name_label_ = new QLabel(GetPropTypeName(PropType::kName, TextFormat::kTranslated), base_);
  grid_->addWidget(name_label_, row, 0);
  name_edit_ = new QLineEdit(base_);
  connect(name_edit_, &QLineEdit::editingFinished, this, &LibraryInspector::onNameEditingFinished);
  grid_->addWidget(name_edit_, row, 1);
  ++row;

  value_label_ = new QLabel(GetPropTypeName(PropType::kValue, TextFormat::kTranslated), base_);
  grid_->addWidget(value_label_, row, 0);
  value_edit_ = new QLineEdit(base_);
  connect(value_edit_, &QLineEdit::editingFinished, this, &LibraryInspector::onValueEditingFinished);
  grid_->addWidget(value_edit_, row, 1);
  ++row;

  osc_label_ = new QLabel(GetPropTypeName(PropType::kOsc, TextFormat::kTranslated), base_);
  grid_->addWidget(osc_label_, row, 0);
  osc_edit_ = new QLineEdit(base_);
  connect(osc_edit_, &QLineEdit::editingFinished, this, &LibraryInspector::onOscEditingFinished);
  grid_->addWidget(osc_edit_, row, 1);
  ++row;

  duration_label_ = new QLabel(GetPropTypeName(PropType::kDuration, TextFormat::kTranslated), base_);
  grid_->addWidget(duration_label_, row, 0);
  duration_edit_ = new QLineEdit(base_);
  connect(duration_edit_, &QLineEdit::editingFinished, this, &LibraryInspector::onDurationEditingFinished);
  grid_->addWidget(duration_edit_, row, 1);

  onInspectorDataChanged(InspectorData());
}

void LibraryInspector::onInspectorDataChanged(const InspectorData& inspector_data)
{
  // name
  bool b = name_edit_->blockSignals(true);
  InspectorItemList::const_iterator item_iter = inspector_data.items.find(PropType::kName);
  if (item_iter != inspector_data.items.end())
  {
    name_edit_->setText(item_iter->second.value.toString());
    SetWidgetState(name_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(name_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    name_edit_->clear();
    SetWidgetState(name_label_, /*enabled*/ false);
    SetWidgetState(name_edit_, /*enabled*/ false);
  }
  name_edit_->blockSignals(b);

  // value
  b = value_edit_->blockSignals(true);
  item_iter = inspector_data.items.find(PropType::kValue);
  if (item_iter != inspector_data.items.end())
  {
    value_edit_->setText(item_iter->second.value.toString());
    SetWidgetState(value_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(value_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    value_edit_->clear();
    SetWidgetState(value_label_, /*enabled*/ false);
    SetWidgetState(value_edit_, /*enabled*/ false);
  }
  value_edit_->blockSignals(b);

  // osc
  b = osc_edit_->blockSignals(true);
  item_iter = inspector_data.items.find(PropType::kOsc);
  if (item_iter != inspector_data.items.end())
  {
    osc_edit_->setText(item_iter->second.value.toString());
    SetWidgetState(osc_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(osc_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    osc_edit_->clear();
    SetWidgetState(osc_label_, /*enabled*/ false);
    SetWidgetState(osc_edit_, /*enabled*/ false);
  }
  osc_edit_->blockSignals(b);

  // duration
  b = duration_edit_->blockSignals(true);
  item_iter = inspector_data.items.find(PropType::kDuration);
  if (item_iter != inspector_data.items.end())
  {
    duration_edit_->setText(item_iter->second.value.toString());
    SetWidgetState(duration_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(duration_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    duration_edit_->clear();
    SetWidgetState(duration_label_, /*enabled*/ false);
    SetWidgetState(duration_edit_, /*enabled*/ false);
  }
  duration_edit_->blockSignals(b);
}

void LibraryInspector::onNameEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kName, name_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void LibraryInspector::onValueEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kValue, value_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void LibraryInspector::onOscEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kOsc, osc_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void LibraryInspector::onDurationEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kDuration, duration_edit_->text());
  emit inspectorDataEdited(inspector_data);
}
}  // namespace flow
