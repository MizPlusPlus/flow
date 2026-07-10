#include "flow_ui_timeline_inspector_view.h"
#include "flow_ui_script_editor.h"
#include "flow_utils.h"
#include "flow_lib.h"

#include <optional>

#include "flow_leak_detector.h"

namespace flow
{
TimelineInspectorView::TimelineInspectorView(QWidget* parent /*= nullptr*/)
  : InspectorView(parent)
{
  main_layout_->setSpacing(4);

  status_ = new QLabel(this);
  status_->setAlignment(Qt::AlignCenter);
  main_layout_->addWidget(status_);

  int row = 0;

  name_label_ = new QLabel(tr("Selection"), base_);
  grid_->addWidget(name_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  name_edit_ = new QLabel(base_);
  grid_->addWidget(name_edit_, row, 1, 1, 4);
  ++row;

  time_label_ = new QLabel(GetPropTypeName(PropType::kTime, TextFormat::kTranslated), base_);
  grid_->addWidget(time_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  time_edit_ = new QLineEdit(base_);
  connect(time_edit_, &QLineEdit::editingFinished, this, &TimelineInspectorView::onTimeEditingFinished);
  grid_->addWidget(time_edit_, row, 1, 1, 4);
  ++row;

  duration_label_ = new QLabel(GetPropTypeName(PropType::kDuration, TextFormat::kTranslated), base_);
  grid_->addWidget(duration_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  duration_edit_ = new QLineEdit(base_);
  connect(duration_edit_, &QLineEdit::editingFinished, this, &TimelineInspectorView::onDurationEditingFinished);
  grid_->addWidget(duration_edit_, row, 1, 1, 4);
  ++row;

  repeat_label_ = new QLabel(GetPropTypeName(PropType::kRepeat, TextFormat::kTranslated), base_);
  grid_->addWidget(repeat_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  QHBoxLayout* repeat_layout = new QHBoxLayout();
  grid_->addLayout(repeat_layout, row, 1, 1, 4);
  repeat_checkbox_ = new QCheckBox(base_);
  connect(repeat_checkbox_, &QCheckBox::toggled, this, &TimelineInspectorView::onRepeatToggled);
  repeat_layout->addWidget(repeat_checkbox_);
  repeat_fps_label_ = new QLabel(GetPropTypeName(PropType::kFPS, TextFormat::kTranslated), base_);
  repeat_layout->addWidget(repeat_fps_label_);
  repeat_fps_edit_ = new QLineEdit(base_);
  repeat_fps_edit_->setValidator(new QDoubleValidator(0.01, 999.99, /*decimals*/ 2, repeat_fps_edit_));
  repeat_fps_edit_->setMaximumWidth(50);
  repeat_fps_edit_->setAlignment(Qt::AlignCenter);
  connect(repeat_fps_edit_, &QLineEdit::editingFinished, this, &TimelineInspectorView::onRepeatFPSEditingFinished);
  repeat_layout->addWidget(repeat_fps_edit_);
  repeat_layout->addStretch(std::numeric_limits<int>::max());
  ++row;

  type_label_ = new QLabel(GetPropTypeName(PropType::kValueType, TextFormat::kTranslated), base_);
  grid_->addWidget(type_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  type_fade_ = new QPushButton(GetValueTypeName(ValueType::kFade, TextFormat::kTranslated), base_);
  type_fade_->setCursor(Qt::PointingHandCursor);
  connect(type_fade_, &QPushButton::clicked, this, &TimelineInspectorView::onTypeFadeClicked);
  grid_->addWidget(type_fade_, row, 1);

  type_trigger_ = new QPushButton(GetValueTypeName(ValueType::kTrigger, TextFormat::kTranslated), base_);
  type_trigger_->setCursor(Qt::PointingHandCursor);
  connect(type_trigger_, &QPushButton::clicked, this, &TimelineInspectorView::onTypeTriggerClicked);
  grid_->addWidget(type_trigger_, row, 2);

  type_color_ = new QPushButton(GetValueTypeName(ValueType::kColor, TextFormat::kTranslated), base_);
  type_color_->setCursor(Qt::PointingHandCursor);
  connect(type_color_, &QPushButton::clicked, this, &TimelineInspectorView::onTypeColorClicked);
  grid_->addWidget(type_color_, row, 3);

  type_script_ = new QPushButton(GetValueTypeName(ValueType::kScript, TextFormat::kTranslated), base_);
  type_script_->setCursor(Qt::PointingHandCursor);
  connect(type_script_, &QPushButton::clicked, this, &TimelineInspectorView::onTypeScriptClicked);
  grid_->addWidget(type_script_, row, 4);
  ++row;

  color_label_ = new QLabel(GetValueTypeName(ValueType::kColor, TextFormat::kTranslated), base_);
  grid_->addWidget(color_label_, row, 0);
  color_swatch_ = new QPushButton(base_);
  color_swatch_->setCursor(Qt::PointingHandCursor);
  int fixed = color_swatch_->sizeHint().height();
  color_swatch_->setFixedSize(fixed, fixed);
  connect(color_swatch_, &QPushButton::clicked, this, &TimelineInspectorView::onColorSwatchClicked);
  grid_->addWidget(color_swatch_, row, 1, 1, 4);
  ++row;

  script_label_ = new QLabel(GetPropTypeName(PropType::kScript, TextFormat::kTranslated), base_);
  grid_->addWidget(script_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  script_editor_ = new ScriptEditor(base_);
  connect(script_editor_, &ScriptEditor::changed, this, &TimelineInspectorView::onScriptChanged);
  grid_->addWidget(script_editor_, row, 1, 1, 4);
  ++row;

  osc_label_ = new QLabel(GetPropTypeName(PropType::kOsc, TextFormat::kTranslated), base_);
  grid_->addWidget(osc_label_, row, 0);
  osc_edit_ = new QLineEdit(base_);
  connect(osc_edit_, &QLineEdit::editingFinished, this, &TimelineInspectorView::onOscEditingFinished);
  grid_->addWidget(osc_edit_, row, 1, 1, 4);
  ++row;

  value_label_ = new QLabel(GetPropTypeName(PropType::kValue, TextFormat::kTranslated), base_);
  grid_->addWidget(value_label_, row, 0);

  for (int i = 0; i < 3; ++i)
  {
    value_edit_[i] = new QLineEdit(base_);
    connect(value_edit_[i], &QLineEdit::editingFinished, this, &TimelineInspectorView::onValueEditingFinished);
    grid_->addWidget(value_edit_[i], row, 1, 1, 4);
    ++row;
  }

  curve_label_ = new QLabel(GetPropTypeName(PropType::kCurve, TextFormat::kTranslated), base_);
  grid_->addWidget(curve_label_, row, 0, Qt::AlignLeft | Qt::AlignTop);
  curve_edit_ = new QComboBox(base_);
  curve_edit_->setIconSize(QSize(48, 48));
  IconKey key(IconType::kCurve, curve_edit_->iconSize(), devicePixelRatioF());
  for (int type = 0; type < static_cast<int>(CurveType::kCount); ++type)
  {
    key.custom = type;
    curve_edit_->addItem(QPixmap::fromImage(FLOWICONS.Get(key)), GetCurveTypeName(static_cast<CurveType>(type), TextFormat::kTranslated), type);
  }
  connect(curve_edit_, qOverload<int>(&QComboBox::currentIndexChanged), this, &TimelineInspectorView::onCurveCurrentIndexChanged);
  grid_->addWidget(curve_edit_, row, 1, 1, 4);

  onInspectorDataChanged(InspectorData());
}

void SetWidgetSelected(QWidget* w, bool enabled, bool selected, bool conflict)
{
  w->setEnabled(enabled);

  if (enabled && selected)
  {
    if (conflict)
      w->setStyleSheet(QLatin1String("QPushButton {background-color: #fc4241;}"));
    else
      w->setStyleSheet(QLatin1String("QPushButton {background-color: #163b60;}"));
  }
  else
    w->setStyleSheet(QString());
}

void TimelineInspectorView::onInspectorDataChanged(const InspectorData& inspector_data)
{
  // name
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

  // time
  bool b = time_edit_->blockSignals(true);
  item_iter = inspector_data.items.find(PropType::kTime);
  if (item_iter != inspector_data.items.end())
  {
    time_edit_->setText(item_iter->second.value.toString());
    SetWidgetState(time_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(time_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    time_edit_->clear();
    SetWidgetState(time_label_, /*enabled*/ false);
    SetWidgetState(time_edit_, /*enabled*/ false);
  }
  time_edit_->blockSignals(b);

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

  // repeat
  b = repeat_checkbox_->blockSignals(true);
  bool b2 = repeat_fps_edit_->blockSignals(true);
  item_iter = inspector_data.items.find(PropType::kRepeat);
  if (item_iter != inspector_data.items.end())
  {
    repeat_checkbox_->setChecked(item_iter->second.value.toBool());
    SetWidgetState(repeat_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(repeat_checkbox_, /*enabled*/ true, item_iter->second.conflict);

    InspectorItemList::const_iterator item_iter2 = inspector_data.items.find(PropType::kFPS);
    if (item_iter2 != inspector_data.items.end())
    {
      repeat_fps_edit_->setText(item_iter2->second.value.toString());
      SetWidgetState(repeat_fps_label_, /*enabled*/ true, item_iter2->second.conflict);
      SetWidgetState(repeat_fps_edit_, /*enabled*/ true, item_iter2->second.conflict);
    }
    else
    {
      repeat_fps_edit_->clear();
      SetWidgetState(repeat_fps_label_, /*enabled*/ false);
      SetWidgetState(repeat_fps_edit_, /*enabled*/ false);
    }
  }
  else
  {
    repeat_checkbox_->setChecked(false);
    repeat_fps_edit_->clear();
    SetWidgetState(repeat_label_, /*enabled*/ false);
    SetWidgetState(repeat_checkbox_, /*enabled*/ false);
    SetWidgetState(repeat_fps_label_, /*enabled*/ false);
    SetWidgetState(repeat_fps_edit_, /*enabled*/ false);
  }
  repeat_fps_edit_->blockSignals(b2);
  repeat_checkbox_->blockSignals(b);

  // type
  ValueType type = ValueType::kFade;
  item_iter = inspector_data.items.find(PropType::kValueType);
  if (item_iter != inspector_data.items.end())
  {
    SetWidgetState(type_label_, /*enabled*/ true, item_iter->second.conflict);

    type = static_cast<ValueType>(item_iter->second.value.toInt());
    SetWidgetSelected(type_fade_, /*enabled*/ true, type == ValueType::kFade, item_iter->second.conflict);
    SetWidgetSelected(type_trigger_, /*enabled*/ true, type == ValueType::kTrigger, item_iter->second.conflict);
    SetWidgetSelected(type_color_, /*enabled*/ true, type == ValueType::kColor, item_iter->second.conflict);
    SetWidgetSelected(type_script_, /*enabled*/ true, type == ValueType::kScript, item_iter->second.conflict);
  }
  else
  {
    SetWidgetState(type_label_, /*enabled*/ false);
    SetWidgetSelected(type_fade_, /*enabled*/ false, /*selected*/ false, /*conflict*/ false);
    SetWidgetSelected(type_trigger_, /*enabled*/ false, /*selected*/ false, /*conflict*/ false);
    SetWidgetSelected(type_color_, /*enabled*/ false, /*selected*/ false, /*conflict*/ false);
    SetWidgetSelected(type_script_, /*enabled*/ false, /*selected*/ false, /*conflict*/ false);
  }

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
    osc_edit_->setText(QString());
    SetWidgetState(osc_label_, /*enabled*/ false);
    SetWidgetState(osc_edit_, /*enabled*/ false);
  }
  osc_edit_->blockSignals(b);

  // value
  std::optional<QVector3D> v;
  item_iter = inspector_data.items.find(PropType::kValue);
  if (item_iter != inspector_data.items.end())
    v = item_iter->second.value.value<QVector3D>();

  if (type == ValueType::kColor)
  {
    color_ = QColor(0, 0, 0);
    if (v.has_value())
      color_ = QColor::fromRgbF(v.value()[0], v.value()[1], v.value()[2]);
    color_swatch_->setStyleSheet(QStringLiteral("QPushButton {background-color: %1; border: 0.9px solid #3e3e42;}").arg(color_.name()));
    color_label_->show();
    color_swatch_->show();
  }
  else
  {
    color_label_->hide();
    color_swatch_->hide();
  }

  if (type == ValueType::kScript)
  {
    item_iter = inspector_data.items.find(PropType::kScript);
    if (item_iter == inspector_data.items.end())
      script_editor_->SetText(QString());
    else
      script_editor_->SetText(item_iter->second.value.toString());
    script_label_->show();
    script_editor_->show();
  }
  else
  {
    script_label_->hide();
    script_editor_->hide();
  }

  int components = GetValueComponents(type);
  for (int i = 0; i < 3; ++i)
  {
    if (i > 0 && i >= components)
    {
      value_edit_[i]->hide();
      continue;
    }

    b = value_edit_[i]->blockSignals(true);
    if (i < components && v.has_value())
    {
      value_edit_[i]->setText(QString::number(v.value()[i]));
      SetWidgetState(value_label_, /*enabled*/ true, item_iter->second.conflict);
      SetWidgetState(value_edit_[i], /*enabled*/ true, item_iter->second.conflict);
    }
    else
    {
      value_edit_[i]->clear();
      SetWidgetState(value_label_, /*enabled*/ false);
      SetWidgetState(value_edit_[i], /*enabled*/ false);
    }
    value_edit_[i]->show();
    value_edit_[i]->blockSignals(b);
  }

  // curve
  b = curve_edit_->blockSignals(true);
  item_iter = ((components > 0) ? inspector_data.items.find(PropType::kCurve) : inspector_data.items.end());
  if (item_iter != inspector_data.items.end())
  {
    curve_edit_->setCurrentIndex(qMax(0, curve_edit_->findData(item_iter->second.value)));
    SetWidgetState(curve_label_, /*enabled*/ true, item_iter->second.conflict);
    SetWidgetState(curve_edit_, /*enabled*/ true, item_iter->second.conflict);
  }
  else
  {
    curve_edit_->setCurrentIndex(0);
    SetWidgetState(curve_label_, /*enabled*/ false);
    SetWidgetState(curve_edit_, /*enabled*/ false);
  }
  curve_edit_->blockSignals(b);

  // status
  status_->setText(tr("%1 Selected").arg(inspector_data.count));
}

void TimelineInspectorView::onTimeEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kTime, time_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onDurationEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kDuration, duration_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onRepeatToggled(bool checked)
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kRepeat, checked);
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onRepeatFPSEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kFPS, repeat_fps_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onTypeFadeClicked(bool /*checked*/)
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kValueType, static_cast<int>(ValueType::kFade));
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onTypeTriggerClicked(bool /*checked*/)
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kValueType, static_cast<int>(ValueType::kTrigger));
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onTypeColorClicked(bool /*checked*/)
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kValueType, static_cast<int>(ValueType::kColor));
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onTypeScriptClicked(bool /*checked*/)
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kValueType, static_cast<int>(ValueType::kScript));
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onColorSwatchClicked(bool /*checked*/)
{
  QColorDialog dialog(color_, this);
  dialog.setOption(QColorDialog::DontUseNativeDialog);
  connect(&dialog, &QColorDialog::currentColorChanged, this, &TimelineInspectorView::onColorChanged);
  dialog.exec();
}

void TimelineInspectorView::onColorChanged(const QColor& color)
{
  QVector3D value(static_cast<float>(color.redF()), static_cast<float>(color.greenF()), static_cast<float>(color.blueF()));

  InspectorData inspector_data;
  inspector_data.Add(PropType::kValue, value);
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onScriptChanged()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kScript, script_editor_->GetText());
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onOscEditingFinished()
{
  InspectorData inspector_data;
  inspector_data.Add(PropType::kOsc, osc_edit_->text());
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onValueEditingFinished()
{
  QVector3D value;
  for (int i = 0; i < 3; ++i)
  {
    if (!value_edit_[i]->isHidden())
      value[i] = value_edit_[i]->text().toFloat();
  }

  InspectorData inspector_data;
  inspector_data.Add(PropType::kValue, value);
  emit inspectorDataEdited(inspector_data);
}

void TimelineInspectorView::onCurveCurrentIndexChanged(int index)
{
  if (index < 0 || index >= curve_edit_->count())
    return;

  InspectorData inspector_data;
  inspector_data.Add(PropType::kCurve, curve_edit_->itemData(index).toInt());
  emit inspectorDataEdited(inspector_data);
}
}  // namespace flow
