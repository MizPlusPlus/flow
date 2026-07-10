#include "flow_ui_timeline_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_timeline_view.h"
#include "flow_engine_object.h"
#include "flow_settings_object.h"
#include "flow_runtime_object.h"
#include "flow_lib.h"
#include "flow_ui_busy_indicator.h"

#include "flow_leak_detector.h"

namespace flow
{
TimelineEditor::TimelineEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  title_ = new Title(QString(), this);
  snap_ = new QPushButton(tr("Snap"), title_);
  snap_->setCursor(Qt::PointingHandCursor);
  snap_->setFocusPolicy(Qt::NoFocus);
  title_->titleLayout()->addWidget(snap_);
  title_->titleLayout()->addStretch(std::numeric_limits<int>::max());
  busy_ = new BusyIndicator(title_);
  int s = snap_->sizeHint().height();
  busy_->setFixedSize(s, s);
  title_->titleLayout()->addWidget(busy_);
  status_ = new QLabel(title_);
  title_->titleLayout()->addWidget(status_);
  title_->setFixedHeight(title_->sizeHint().height());
  connect(snap_, &QPushButton::clicked, this, &TimelineEditor::onSnapClicked);
  grid->addWidget(title_, 0, 0);

  view_ = new TimelineView(this);
  view_->installEventFilter(this);
  grid->addWidget(view_, 1, 0);

  title_->SetFocusWidget(view_);

  FLOWDB.Subscribe(this, ObjectType::kSettings);
  FLOWDB.Subscribe(this, ObjectType::kEngine);
  FLOWDB.Subscribe(this, ObjectType::kRuntime);
  FLOWDB.Subscribe(this, ObjectType::kSequence);
  FLOWDB.Subscribe(this, ObjectType::kSelection);

  dirty_.set();
  Refresh();
}

void TimelineEditor::onSnapClicked(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteSnapOn(!settings->GetSnapOn(), cmd.json());
  FLOWDB.Submit(cmd);
}

void TimelineEditor::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}

void TimelineEditor::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  SetObjectDirtyFlags(keys, dirty_);

  if (isVisible())
    Refresh();
}

void TimelineEditor::Refresh()
{
  if (dirty_.test(static_cast<size_t>(ObjectType::kSettings)))
    RefreshSettings();

  if (dirty_.test(static_cast<size_t>(ObjectType::kEngine)) || dirty_.test(static_cast<size_t>(ObjectType::kRuntime)))
    RefreshStatus();

  if (dirty_.test(static_cast<size_t>(ObjectType::kSequence)) || dirty_.test(static_cast<size_t>(ObjectType::kSelection)))
    RefreshSeq();

  dirty_.reset();
}

void TimelineEditor::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings && settings->GetSnapOn())
    snap_->setStyleSheet(QLatin1String("QPushButton { background-color: #2c76c0; }"));
  else
    snap_->setStyleSheet(QLatin1String("QPushButton { background-color: #1d1d1d; }"));
}

void TimelineEditor::RefreshStatus()
{
  QString text;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime && runtime->GetStatus() != BusyStatus::kNone)
    text = GetBusyStatusName(runtime->GetStatus(), /*engine*/ false, TextFormat::kTranslated);

  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (engine && engine->GetStatus() != BusyStatus::kNone)
  {
    if (!text.isEmpty())
      text += QLatin1String(" | ");
    text += GetBusyStatusName(engine->GetStatus(), /*engine*/ true, TextFormat::kTranslated);
  }

  if (text.isEmpty())
  {
    busy_->hide();
    status_->hide();
  }
  else
  {
    status_->setText(text);
    busy_->show();
    status_->show();
  }
}

void TimelineEditor::RefreshSeq()
{
  QString text;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (seq && !seq->GetName().isEmpty())
    title_->SetText(seq->GetName());
  else
    title_->SetText(tr("No Sequence"));
}
}  // namespace flow
