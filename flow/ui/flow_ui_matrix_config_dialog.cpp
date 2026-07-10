#include "flow_ui_matrix_config_dialog.h"
#include "flow_ui_icon_button.h"
#include "flow_utils.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_sequence_object.h"
#include "flow_settings_object.h"

#include "flow_leak_detector.h"

namespace flow
{
MatrixConfigDialog::MatrixConfigDialog(const Settings& settings, QWidget* parent /*= nullptr*/)
  : QDialog(parent)
{
  QGridLayout* grid = new QGridLayout(this);

  int row = 0;

  QHBoxLayout* sequence_layout = new QHBoxLayout();
  grid->addLayout(sequence_layout, row, 0);
  sequence_layout->addWidget(new QLabel(GetObjectTypeName(ObjectType::kSequence, TextFormat::kTranslated), this));
  sequence_ = new QComboBox(this);
  sequence_layout->addWidget(sequence_);
  sequence_layout->setStretchFactor(sequence_, std::numeric_limits<int>::max());
  ++row;

  QHBoxLayout* playback_layout = new QHBoxLayout();
  grid->addLayout(playback_layout, row, 0);
  playback_layout->addStretch(std::numeric_limits<int>::max());
  playback_layout->addWidget(new QLabel(tr("FPS"), this));
  fps_ = new QLineEdit(this);
  fps_->setValidator(new QDoubleValidator(0.01, 999.99, /*decimals*/ 2, fps_));
  fps_->setMaximumWidth(50);
  fps_->setAlignment(Qt::AlignCenter);
  playback_layout->addWidget(fps_);
  loop_ = new IconButton(IconType::kInvalid, this);
  playback_layout->addWidget(loop_);
  connect(loop_, &IconButton::iconClicked, this, &MatrixConfigDialog::onIconClicked);
  color_swatch_ = new QPushButton(this);
  playback_layout->addWidget(color_swatch_);
  color_swatch_->setCursor(Qt::PointingHandCursor);
  int fixed = color_swatch_->sizeHint().height();
  color_swatch_->setFixedSize(fixed, fixed);
  color_swatch_->setToolTip(tr("Color"));
  connect(color_swatch_, &QPushButton::clicked, this, &MatrixConfigDialog::onColorSwatchClicked);
  playback_layout->addStretch(std::numeric_limits<int>::max());
  ++row;

  grid->addItem(new QSpacerItem(1, 20), row, 0);
  ++row;

  QGridLayout* actions_layout = new QGridLayout();
  grid->addLayout(actions_layout, row, 0);
  const QString kQss = QStringLiteral("QLabel {border: 0.9px solid #3e3e42;}");
  int action_row = 0;
  QLabel* label = new QLabel(tr("Press"), this);
  label->setStyleSheet(kQss);
  actions_layout->addWidget(label, action_row, 1, Qt::AlignHCenter);
  label = new QLabel(tr("Release"), this);
  label->setStyleSheet(kQss);
  actions_layout->addWidget(label, action_row, 2, Qt::AlignHCenter);
  ++action_row;
  for (size_t i = 0; i < actions_.size(); ++i)
  {
    QHBoxLayout* keys_layout = new QHBoxLayout();
    actions_layout->addLayout(keys_layout, action_row, 0, Qt::AlignRight);
    ModifierKey modifier = static_cast<ModifierKey>(i);
    if (modifier != ModifierKey::kNone)
    {
      label = new QLabel(GetModifierKeyName(modifier, TextFormat::kTranslated), this);
      label->setStyleSheet(kQss);
      keys_layout->addWidget(label);
      keys_layout->addWidget(new QLabel(QLatin1String("+"), this));
    }

    label = new QLabel(tr("Click"), this);
    label->setStyleSheet(kQss);
    keys_layout->addWidget(label);

    actions_[i].press = new QComboBox(this);
    actions_layout->addWidget(actions_[i].press, action_row, 1);

    actions_[i].release = new QComboBox(this);
    actions_layout->addWidget(actions_[i].release, action_row, 2);
    ++action_row;
  }
  actions_layout->setColumnStretch(1, std::numeric_limits<int>::max());
  actions_layout->setColumnStretch(2, std::numeric_limits<int>::max());
  ++row;

  grid->addItem(new QSpacerItem(1, 20), row, 0);
  ++row;

  QGridLayout* behaviors_layout = new QGridLayout();
  grid->addLayout(behaviors_layout, row, 0);
  for (size_t i = 0; i < behaviors_.size(); ++i)
  {
    behaviors_layout->addWidget(new QLabel(GetPlaybackBehaviorName(static_cast<PlaybackBehavior>(i), TextFormat::kTranslated), this), static_cast<int>(i), 0, Qt::AlignRight);
    behaviors_[i] = new QCheckBox(this);
    behaviors_layout->addWidget(behaviors_[i], static_cast<int>(i), 1);
  }
  ++row;

  grid->addItem(new QSpacerItem(1, 20), row, 0);
  ++row;

  QHBoxLayout* button_layout = new QHBoxLayout();
  grid->addLayout(button_layout, row, 0);
  QPushButton* button = new QPushButton(tr("OK"), this);
  connect(button, &QPushButton::clicked, this, &MatrixConfigDialog::accept);
  button_layout->addWidget(button);
  button = new QPushButton(tr("Cancel"), this);
  connect(button, &QPushButton::clicked, this, &MatrixConfigDialog::reject);
  button_layout->addWidget(button);

  Populate(settings);
}

void MatrixConfigDialog::Populate(const Settings& settings)
{
  sequence_->addItem(tr("None"));

  Time::Format format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> flow_settings = FLOWDB.FindSettings();
  if (flow_settings)
    format = flow_settings->GetTimeFormat();

  Database::SortedObjectList sorted;
  Database::SortObjectList(FLOWDB.FindSequences(), sorted);
  for (Database::SortedObjectList::const_iterator i = sorted.begin(); i != sorted.end(); ++i)
  {
    std::shared_ptr<const SequenceObject> seq = std::static_pointer_cast<const SequenceObject>(i->second);
    sequence_->addItem(QStringLiteral("%1 (%2)").arg(seq->GetName()).arg(seq->GetDuration().ToString(format)), seq->GetId());
    if (settings.sequence.has_value() && seq->GetId() == settings.sequence.value())
      sequence_->setCurrentIndex(sequence_->count() - 1);
  }

  if ((qRound(settings.fps * 100) % 100) == 0)
    fps_->setText(QString::number(static_cast<int>(settings.fps)));
  else
    fps_->setText(QString::number(settings.fps, 'f', 2));

  loop_->SetIcon(IconType::kLoop, settings.loop);

  onColorChanged(settings.color);

  for (size_t modifier = 0; modifier < actions_.size(); ++modifier)
  {
    actions_[modifier].press->addItem(tr("Nothing"), static_cast<int>(PlaybackAction::kInvalid));
    actions_[modifier].release->addItem(tr("Nothing"), static_cast<int>(PlaybackAction::kInvalid));

    for (int action = 0; action < static_cast<int>(PlaybackAction::kCount); ++action)
    {
      QString name = GetPlaybackActionName(static_cast<PlaybackAction>(action), TextFormat::kTranslated);

      actions_[modifier].press->addItem(name, action);
      if (settings.playback.actions[modifier].press == static_cast<PlaybackAction>(action))
        actions_[modifier].press->setCurrentIndex(actions_[modifier].press->count() - 1);

      actions_[modifier].release->addItem(name, action);
      if (settings.playback.actions[modifier].release == static_cast<PlaybackAction>(action))
        actions_[modifier].release->setCurrentIndex(actions_[modifier].release->count() - 1);
    }
  }

  for (size_t i = 0; i < behaviors_.size(); ++i)
    behaviors_[i]->setChecked(settings.playback.behaviors.test(i));
}

MatrixConfigDialog::Settings MatrixConfigDialog::GetSettings() const
{
  Settings settings;

  QVariant v = sequence_->currentData();
  if (v.isValid())
    settings.sequence = v.toUuid();

  settings.loop = loop_->GetOn();
  settings.fps = fps_->text().toFloat();
  settings.color = color_;

  for (size_t i = 0; i < actions_.size(); ++i)
  {
    settings.playback.actions[i].press = static_cast<PlaybackAction>(actions_[i].press->currentData().toInt());
    settings.playback.actions[i].release = static_cast<PlaybackAction>(actions_[i].release->currentData().toInt());
  }

  for (size_t i = 0; i < behaviors_.size(); ++i)
    settings.playback.behaviors.set(i, behaviors_[i]->isChecked());

  return settings;
}

void MatrixConfigDialog::onIconClicked(IconType icon, bool on)
{
  loop_->SetIcon(icon, !on);
}

void MatrixConfigDialog::onColorSwatchClicked(bool /*checked*/)
{
  QColorDialog dialog(color_, this);
  dialog.setOption(QColorDialog::ShowAlphaChannel);
  dialog.setOption(QColorDialog::DontUseNativeDialog);
  connect(&dialog, &QColorDialog::currentColorChanged, this, &MatrixConfigDialog::onColorChanged);
  dialog.exec();
}

void MatrixConfigDialog::onColorChanged(const QColor& color)
{
  color_ = color;
  color_swatch_->setStyleSheet(QStringLiteral("QPushButton {background-color: %1; border: 0.9px solid #3e3e42;}").arg(color_.name(QColor::HexArgb)));
}
}  // namespace flow
