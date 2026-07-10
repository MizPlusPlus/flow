#include "flow_ui_export_dialog.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_sequence_object.h"
#include "flow_settings_object.h"
#include "flow_audio_object.h"

#include "flow_leak_detector.h"

namespace flow
{
ExportDialog::ExportDialog(QWidget* parent /*= nullptr*/)
  : QDialog(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  int row = 0;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();

  Time::Format time_format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    time_format = settings->GetTimeFormat();

  std::shared_ptr<const AudioObject> audio = FLOWDB.FindAudio();

  grid->addWidget(new QLabel(tr("Path"), this), row, 0);
  path_ = new QLineEdit(this);
  path_->setReadOnly(true);
  grid->addWidget(path_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Name"), this), row, 0);
  name_ = new QLineEdit(this);
  if (seq)
    name_->setText(seq->GetName());
  if (name_->text().isEmpty())
    name_->setText(GetObjectTypeName(ObjectType::kSequence, TextFormat::kTranslated));
  grid->addWidget(name_, row, 1);
  ++row;

  show_control_type_label_ = new QLabel(tr("Type"), this);
  grid->addWidget(show_control_type_label_, row, 0);
  show_control_type_ = new QLineEdit(this);
  show_control_type_->setText(QLatin1String("SMPTE"));
  grid->addWidget(show_control_type_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Number"), this), row, 0);
  id_ = new QLineEdit(this);
  id_->setText(DecimalSequence(1).ToString());
  grid->addWidget(id_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Time Offset"), this), row, 0);
  offset_ = new QLineEdit(this);
  offset_->setText(Time().ToString(time_format));
  grid->addWidget(offset_, row, 1);
  ++row;

  QLabel* label = new QLabel(tr("Audio Timecode"), this);
  grid->addWidget(label, row, 0);
  ltc_ = new QCheckBox(this);
  if (audio && !audio->GetLTC().empty())
  {
    ltc_->setChecked(true);
  }
  else
  {
    label->setEnabled(false);
    ltc_->setEnabled(false);
  }
  grid->addWidget(ltc_, row, 1);
  ++row;

  QHBoxLayout* buttons = new QHBoxLayout();
  grid->addLayout(buttons, row, 0, 1, 2);

  QPushButton* button = new QPushButton(tr("Export"), this);
  connect(button, &QPushButton::clicked, this, &ExportDialog::accept);
  buttons->addWidget(button);

  button = new QPushButton(tr("Cancel"), this);
  connect(button, &QPushButton::clicked, this, &ExportDialog::reject);
  buttons->addWidget(button);
}

void ExportDialog::Init(ImportExportType type, const QString& path)
{
  type_ = type;
  setWindowTitle(QStringLiteral("%1 %2").arg(tr("Export")).arg(GetImportExportTypeName(type_, TextFormat::kTranslated)));
  path_->setText(NativePath(path));
  show_control_type_label_->setEnabled(type_ == ImportExportType::kEosShowControl);
  show_control_type_->setEnabled(type_ == ImportExportType::kEosShowControl);
}

QSize ExportDialog::sizeHint() const
{
  QSize sh = QDialog::sizeHint();
  sh.setWidth(qMax(400, sh.width()));
  return sh;
}

Exporter::Options ExportDialog::GetOptions() const
{
  Exporter::Options options;
  options.type = type_;
  options.name = name_->text();
  options.show_control_type = show_control_type_->text();
  options.id = DecimalSequence(id_->text());
  options.offset = Time::StringToTime(offset_->text());
  options.ltc = ltc_->isChecked();
  return options;
}
}  // namespace flow
