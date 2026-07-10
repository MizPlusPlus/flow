#include "flow_ui_log_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_log_view.h"
#include "flow_ui_endpoint_view.h"
#include "flow_lib.h"
#include "flow_settings_object.h"

#include "flow_leak_detector.h"

namespace flow
{
LogEditor::LogEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);

  Title* title = new Title(tr("Log"), this);
  debug_ = new QPushButton(tr("Debug"), title);
  debug_->setCursor(Qt::PointingHandCursor);
  debug_->setFocusPolicy(Qt::NoFocus);
  title->titleLayout()->addWidget(debug_);
  title->setFixedHeight(title->sizeHint().height());
  connect(debug_, &QPushButton::clicked, this, &LogEditor::onDebugClicked);
  grid->addWidget(title, 0, 0);

  QSplitter* splitter = new QSplitter(this);
  grid->addWidget(splitter, 1, 0);

  view_ = new LogView(this);
  splitter->addWidget(view_);

  splitter->addWidget(new EndpointView(this));

  title->SetFocusWidget(&view_->GetListWidget());

  FLOWDB.Subscribe(this, ObjectType::kSettings);

  RefreshSettings();
}

LogEditor::~LogEditor()
{
  FLOWDB.Unsubscribe(this);
}

void LogEditor::onDebugClicked(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteLogDebug(!settings->GetLogDebug(), cmd.json());
  FLOWDB.Submit(cmd);
}

void LogEditor::DatabaseCallback_Changed(const ObjectKeyList& /*keys*/)
{
  if (isVisible())
    RefreshSettings();
}

void LogEditor::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings && settings->GetLogDebug())
    debug_->setStyleSheet(QStringLiteral("QPushButton { color: #ffffff; background-color: %1; }").arg(Log::TypeToColor(QtDebugMsg).name()));
  else
    debug_->setStyleSheet(QLatin1String("QPushButton { background-color: #1d1d1d; }"));
}

void LogEditor::showEvent(QShowEvent* /*event*/)
{
  RefreshSettings();
}
}  // namespace flow
