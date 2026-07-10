#include "flow_ui_playback_view.h"
#include "flow_ui_icon_button.h"
#include "flow_lib.h"
#include "flow_engine_object.h"
#include "flow_sequence_object.h"
#include "flow_settings_object.h"
#include "flow_selection_object.h"
#include "flow_audio_object.h"

#include "flow_leak_detector.h"

namespace flow
{
PlaybackView::PlaybackView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  int row = 0;
  seqs_ = new QComboBox(this);
  seqs_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  connect(seqs_, qOverload<int>(&QComboBox::currentIndexChanged), this, &PlaybackView::onSeqsCurrentIndexChanged);
  grid->addWidget(seqs_, row, 0);
  ++row;

  time_ = new QLabel(this);
  time_->setObjectName(QLatin1String("time"));
  time_->setAlignment(Qt::AlignCenter);
  QFont fnt = QFontDatabase::systemFont(QFontDatabase::FixedFont);
  time_->setFont(fnt);
  grid->addWidget(time_, row, 0);
  ++row;

  ltc_ = new QLabel(this);
  ltc_->setObjectName(QLatin1String("ltc"));
  ltc_->setToolTip(tr("Audio Timecode"));
  ltc_->setAlignment(Qt::AlignCenter);
  grid->addWidget(ltc_, row, 0);
  ++row;

  QHBoxLayout* button_layout = new QHBoxLayout();
  grid->addLayout(button_layout, row, 0);
  button_layout->setContentsMargins(0, 0, 0, 0);
  button_layout->setSpacing(0);
  button_layout->addStretch(std::numeric_limits<int>::max());

  IconButton* button = new IconButton(IconType::kSeekStart, this);
  connect(button, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  button_layout->addWidget(button);

  button = new IconButton(IconType::kSeekPrev, this);
  connect(button, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  button_layout->addWidget(button);

  play_pause_ = new IconButton(IconType::kInvalid, this);
  connect(play_pause_, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  button_layout->addWidget(play_pause_);

  button = new IconButton(IconType::kSeekNext, this);
  connect(button, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  button_layout->addWidget(button);

  button = new IconButton(IconType::kSeekEnd, this);
  connect(button, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  button_layout->addWidget(button);

  button_layout->addStretch(std::numeric_limits<int>::max());
  ++row;

  QHBoxLayout* playback_layout = new QHBoxLayout();
  grid->addLayout(playback_layout, row, 0);
  playback_layout->setContentsMargins(0, 0, 0, 0);
  playback_layout->setSpacing(4);
  playback_layout->addStretch(std::numeric_limits<int>::max());

  QLabel* label = new QLabel(tr("FPS"), this);
  playback_layout->addWidget(label);

  fps_ = new QLineEdit(this);
  fps_->setValidator(new QDoubleValidator(0.01, 999.99, /*decimals*/ 2, fps_));
  fps_->setMaximumWidth(50);
  fps_->setAlignment(Qt::AlignCenter);
  playback_layout->addWidget(fps_);
  connect(fps_, &QLineEdit::editingFinished, this, &PlaybackView::onFPSEditingFinished);
  fps_->installEventFilter(this);

  loop_ = new IconButton(IconType::kLoop, this);
  connect(loop_, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  playback_layout->addWidget(loop_);

  speaker_ = new IconButton(IconType::kSpeaker, this);
  connect(speaker_, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  playback_layout->addWidget(speaker_);

  network_ = new IconButton(IconType::kNetwork, this);
  connect(network_, &IconButton::iconClicked, this, &PlaybackView::onIconClicked);
  playback_layout->addWidget(network_);

  playback_layout->addStretch(std::numeric_limits<int>::max());

  FLOWDB.Subscribe(this, ObjectType::kSequence);
  FLOWDB.Subscribe(this, ObjectType::kSelection);
  FLOWDB.Subscribe(this, ObjectType::kSettings);
  FLOWDB.Subscribe(this, ObjectType::kEngine);
  FLOWDB.Subscribe(this, ObjectType::kAudio);

  dirty_.set();
  Refresh();
}

PlaybackView::~PlaybackView()
{
  FLOWDB.Unsubscribe(this);
}

void PlaybackView ::Refresh()
{
  if (dirty_.test(static_cast<size_t>(ObjectType::kSettings)))
  {
    RefreshSeqs();
    RefreshEngine();
    RefreshSettings();
  }
  else
  {
    if (dirty_.test(static_cast<size_t>(ObjectType::kSequence)) || dirty_.test(static_cast<size_t>(ObjectType::kSelection)))
      RefreshSeqs();

    if (dirty_.test(static_cast<size_t>(ObjectType::kEngine)) || dirty_.test(static_cast<size_t>(ObjectType::kAudio)))
      RefreshEngine();
  }

  dirty_.reset();
}

void PlaybackView::RefreshSeqs()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    time_format_ = settings->GetTimeFormat();

  std::shared_ptr<const SelectionObject> sel = FLOWDB.FindSelection();

  bool b = seqs_->blockSignals(true);

  seqs_->clear();
  int selected = -1;

  std::shared_ptr<const Database::ObjectDictionary> seqs = FLOWDB.FindSequences();
  if (seqs)
  {
    for (Database::ObjectDictionary::const_iterator seq_iter = seqs->begin(); seq_iter != seqs->end(); ++seq_iter)
    {
      std::shared_ptr<const SequenceObject> seq = std::static_pointer_cast<const SequenceObject>(seq_iter->second);
      if (sel && sel->GetSequence() == seq->GetId())
        selected = seqs_->count();

      seqs_->addItem(QStringLiteral("%1 (%2)").arg(seq->GetName()).arg(seq->GetDuration().ToString(time_format_)), seq->GetId());
    }
  }

  seqs_->setCurrentIndex(selected);

  seqs_->blockSignals(b);
}

void PlaybackView::RefreshEngine()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  time_->setText(engine->GetPlayhead().ToString(time_format_));

  std::optional<Time> ltc = GetLTC(engine->GetPlayhead());
  if (ltc.has_value())
  {
    ltc_->setText(ltc.value().ToString(time_format_));
    ltc_->show();
  }
  else
    ltc_->hide();

  play_pause_->SetIcon(engine->GetPaused() ? IconType::kPlay : IconType::kPause);

  if (!fps_->hasFocus())
  {
    if ((qRound(engine->GetFPS() * 100) % 100) == 0)
      fps_->setText(QString::number(static_cast<int>(engine->GetFPS())));
    else
      fps_->setText(QString::number(engine->GetFPS(), 'f', 2));
  }

  loop_->SetIcon(IconType::kLoop, engine->GetLoop());
}

void PlaybackView::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  speaker_->SetIcon(IconType::kSpeaker, !settings->GetMuteAudio());
  network_->SetIcon(IconType::kNetwork, !settings->GetMuteNetwork());
}

void PlaybackView::onSeqsCurrentIndexChanged(int index)
{
  SetSelectedSequence(seqs_->itemData(index).toUuid());
}

void PlaybackView::onIconClicked(IconType icon, bool on)
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  switch (icon)
  {
    case IconType::kSeekStart: PlaybackSeekStart(); break;
    case IconType::kSeekPrev: PlaybackSeekPrev(); break;
    case IconType::kPlay: PlaybackPause(false); break;
    case IconType::kPause: PlaybackPause(true); break;
    case IconType::kSeekNext: PlaybackSeekNext(); break;
    case IconType::kSeekEnd: PlaybackSeekEnd(); break;
    case IconType::kLoop: PlaybackLoop(!on); break;
    case IconType::kSpeaker: MuteAudio(on); break;
    case IconType::kNetwork: MuteNetwork(on); break;
    default: break;
  }
}

void PlaybackView::onFPSEditingFinished()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WriteFPS(fps_->text().toFloat(), cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Playback FPS")));
}

bool PlaybackView::eventFilter(QObject* watched, QEvent* event)
{
  if (event->type() == QEvent::FocusOut)
    RefreshEngine();

  return QWidget::eventFilter(watched, event);
}

void PlaybackView::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}

void PlaybackView::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  SetObjectDirtyFlags(keys, dirty_);

  if (isVisible())
    Refresh();
}
}  // namespace flow
