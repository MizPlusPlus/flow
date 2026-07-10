#include "flow_ui_import_dialog.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_settings_object.h"

#include "flow_leak_detector.h"

namespace flow
{
ImportDialog::ImportDialog(QWidget* parent /*= nullptr*/)
  : QDialog(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  int row = 0;

  Time::Format time_format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    time_format = settings->GetTimeFormat();

  grid->addWidget(new QLabel(tr("Path"), this), row, 0);
  path_ = new QLineEdit(this);
  path_->setReadOnly(true);
  grid->addWidget(path_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Time Offset"), this), row, 0);
  offset_ = new QLineEdit(this);
  offset_->setText(Time().ToString(time_format));
  grid->addWidget(offset_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Bookmarks"), this), row, 0);
  bookmarks_ = new QComboBox(this);
  bookmarks_->addItem(tr("None"), static_cast<int>(Importer::BookmarkOption::kNone));
  bookmarks_->addItem(tr("Bookmark"), static_cast<int>(Importer::BookmarkOption::kBookmark));
  bookmarks_->addItem(tr("Stop"), static_cast<int>(Importer::BookmarkOption::kStop));
  grid->addWidget(bookmarks_, row, 1);
  ++row;

  grid->addWidget(new QLabel(tr("Separate Tracks"), this), row, 0);
  tracks_ = new QCheckBox(this);
  grid->addWidget(tracks_, row, 1);
  ++row;

  QHBoxLayout* buttons = new QHBoxLayout();
  grid->addLayout(buttons, row, 0, 1, 2);

  QPushButton* button = new QPushButton(tr("Import"), this);
  connect(button, &QPushButton::clicked, this, &ImportDialog::accept);
  buttons->addWidget(button);

  button = new QPushButton(tr("Cancel"), this);
  connect(button, &QPushButton::clicked, this, &ImportDialog::reject);
  buttons->addWidget(button);
}

void ImportDialog::Init(ImportExportType type, const QString& path)
{
  type_ = type;
  setWindowTitle(QStringLiteral("%1 %2").arg(tr("Import")).arg(GetImportExportTypeName(type_, TextFormat::kTranslated)));
  path_->setText(NativePath(path));
}

QSize ImportDialog::sizeHint() const
{
  QSize sh = QDialog::sizeHint();
  sh.setWidth(qMax(400, sh.width()));
  return sh;
}

Importer::Options ImportDialog::GetOptions() const
{
  Importer::Options options;
  options.type = type_;
  options.offset = Time::StringToTime(offset_->text());
  options.boomarks = static_cast<Importer::BookmarkOption>(bookmarks_->currentData().toInt());
  options.separate_tracks = tracks_->isChecked();
  return options;
}
}  // namespace flow
