#include "flow_ui_matrix_view.h"
#include "flow_ui_matrix_config_dialog.h"
#include "flow_lib.h"
#include "flow_engine_object.h"
#include "flow_settings_object.h"
#include "flow_sequence_object.h"

#include "flow_leak_detector.h"

namespace flow
{
bool MatrixWidget::State::operator==(const State& other) const
{
  return active == other.active && paused == other.paused && loop == other.loop && finished == other.finished && qFuzzyCompare(percent, other.percent) && qFuzzyCompare(fps, other.fps) &&
         color == other.color && time_str == other.time_str;
}

MatrixWidget::MatrixWidget(size_t index, QWidget* parent /*= nullptr*/)
  : IconButton(IconType::kInvalid, parent)
  , index_(index)
{
  setFocusPolicy(Qt::NoFocus);
  setCursor(Qt::PointingHandCursor);
  setContextMenuPolicy(Qt::CustomContextMenu);
  connect(this, &MatrixWidget::customContextMenuRequested, this, &MatrixWidget::onCustomContextMenuRequested);
}

void MatrixWidget::SetState(const State& state)
{
  if (state_ == state)
    return;

  state_ = state;
  update();
}

void MatrixWidget::mousePressEvent(QMouseEvent* event)
{
  IconButton::mousePressEvent(event);
  HandleMouseEvent(event);
}

void MatrixWidget::mouseReleaseEvent(QMouseEvent* event)
{
  IconButton::mouseReleaseEvent(event);
  HandleMouseEvent(event);
}

void MatrixWidget::HandleMouseEvent(QMouseEvent* event)
{
  if (!state_.active || event->button() != Qt::LeftButton)
    return;

  std::shared_ptr<const EngineObject> engine = FLOWDB.FindMatrixEngine(id_);
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());

  PlaybackAction action = engine->GetPlayback().ActionForButton(event->type() == QEvent::MouseButtonPress, QtModifiersToFlow(event->modifiers()));
  if (action == PlaybackAction::kPlayPause)
    action = (state_.paused ? PlaybackAction::kPlay : PlaybackAction::kPause);

  switch (action)
  {
    case PlaybackAction::kPlay:
    {
      EngineObject::WritePaused(false, cmd.json());
      if (engine->GetPlayback().behaviors.test(static_cast<size_t>(PlaybackBehavior::kPlayFromStart)))
        EngineObject::WritePlayhead(Time(0), cmd.json());
    }
    break;

    case PlaybackAction::kPause:
    {
      EngineObject::WritePaused(true, cmd.json());
      if (engine->GetPlayback().behaviors.test(static_cast<size_t>(PlaybackBehavior::kPauseAtEnd)))
      {
        std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSequence(engine->GetSequence());
        if (seq)
          EngineObject::WritePlayhead(seq->GetDuration(), cmd.json());
      }
      else if (engine->GetPlayback().behaviors.test(static_cast<size_t>(PlaybackBehavior::kPauseAtStart)))
        EngineObject::WritePlayhead(Time(0), cmd.json());
    }
    break;

    case PlaybackAction::kSeekStart:
    {
      EngineObject::WritePlayhead(Time(0), cmd.json());
    }
    break;

    case PlaybackAction::kSeekEnd:
    {
      std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSequence(engine->GetSequence());
      if (!seq)
        return;

      EngineObject::WritePlayhead(seq->GetDuration(), cmd.json());
    }
    break;

    default: return;
  }

  FLOWDB.Submit(cmd);
}

void MatrixWidget::onCustomContextMenuRequested(const QPoint& pos)
{
  QMenu* menu = new QMenu(this);
  menu->setAttribute(Qt::WA_DeleteOnClose);
  menu->addAction(tr("&Configure..."), this, &MatrixWidget::onConfigure);
  menu->popup(mapToGlobal(pos));
}

void MatrixWidget::onConfigure()
{
  emit configure(index_);
}

void MatrixWidget::paintEvent(QPaintEvent* /*event*/)
{
  QRect r = rect();
  QPainter painter(this);

  QStyleOption opt;
  opt.initFrom(this);

  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);

  QColor color = underMouse() ? QColor(22, 59, 96) : opt.palette.color(QPalette::Button).lighter();
  if (!state_.active)
    color = color.darker();

  const int kCorner = 5;
  painter.setBrush(color);
  painter.drawRoundedRect(r, kCorner, kCorner);

  if (!state_.active)
    return;

  // progress
  if (state_.percent > 0)
  {
    QRect clip = r;
    clip.setRight(qRound(clip.width() * state_.percent));
    painter.setClipRect(clip);
    color = QColor(22, 59, 96);
    if (underMouse())
      color = color.lighter();
    painter.setBrush(color);
    painter.drawRoundedRect(r, kCorner, kCorner);
    painter.setClipRect(QRect(), Qt::NoClip);
  }

  // color
  if (state_.color.isValid() && state_.color.alpha() > 0)
  {
    QRect color_rect = r;
    color_rect.setHeight(kCorner * 2);
    painter.setBrush(state_.color);
    painter.drawRoundedRect(color_rect, kCorner, kCorner);
  }

  // main text
  painter.setPen(opt.palette.color(QPalette::ButtonText));
  const int kGap = painter.fontMetrics().lineSpacing() / 4;
  QRect text_rect = r;
  text_rect.setBottom(r.center().y() - kGap);
  painter.drawText(text_rect, Qt::AlignHCenter | Qt::AlignBottom, painter.fontMetrics().elidedText(text(), Qt::ElideRight, text_rect.width()));
  text_rect = r;
  text_rect.setTop(r.center().y() + kGap);
  painter.drawText(text_rect, Qt::AlignHCenter | Qt::AlignTop, painter.fontMetrics().elidedText(state_.time_str, Qt::ElideRight, text_rect.width()));

  // fps
  painter.setPen(opt.palette.color(QPalette::ButtonText).darker());

  if ((qRound(state_.fps * 100) % 100) == 0)
    painter.drawText(r.adjusted(kCorner, kCorner, -kCorner, -kCorner), Qt::AlignLeft | Qt::AlignBottom, QString::number(static_cast<int>(state_.fps)));
  else
    painter.drawText(r.adjusted(kCorner, kCorner, -kCorner, -kCorner), Qt::AlignLeft | Qt::AlignBottom, QString::number(state_.fps, 'f', 2));

  // playback
  if (!state_.finished)
  {
    IconKey icon_key(state_.paused ? IconType::kPause : IconType::kPlay, QSize(20, 20), devicePixelRatioF());
    icon_key.custom = kCorner + 2;

    const QImage& icon = FLOWICONS.Get(icon_key);
    if (!icon.isNull())
    {
      QSize icon_size = icon.size();
      if (icon.devicePixelRatioF() > 0)
        icon_size /= icon.devicePixelRatioF();

      painter.drawImage(r.x() + qRound((r.width() - icon_size.width()) / 2.0), r.bottom() - icon_size.height(), icon);
    }
  }

  // loop
  IconKey icon_key(IconType::kLoop, QSize(20, 20), devicePixelRatioF());
  icon_key.custom = kCorner + 2;
  if (!state_.loop)
    icon_key.pen = QColor(80, 80, 80);
  const QImage& icon = FLOWICONS.Get(icon_key);
  if (!icon.isNull())
  {
    QSize icon_size = icon.size();
    if (icon.devicePixelRatioF() > 0)
      icon_size /= icon.devicePixelRatioF();

    painter.drawImage(r.right() - icon_size.width(), r.bottom() - icon_size.height(), icon);
  }
}

MatrixView::MatrixView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setFocusPolicy(Qt::StrongFocus);

  widgets_.resize(static_cast<size_t>(Constants::kTotal));
  for (size_t i = 0; i < widgets_.size(); ++i)
  {
    widgets_[i] = new MatrixWidget(i, this);
    connect(widgets_[i], &MatrixWidget::configure, this, &MatrixView::onConfigure);
  }

  FLOWDB.Subscribe(this, ObjectType::kMatrixEngine);
  FLOWDB.Subscribe(this, ObjectType::kSequence);
  FLOWDB.Subscribe(this, ObjectType::kSettings);

  Refresh();
}

MatrixView::~MatrixView()
{
  FLOWDB.Unsubscribe(this);
}

void MatrixView::Refresh()
{
  Time::Format format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    format = settings->GetTimeFormat();

  Database::SortedObjectList sorted;
  Database::SortObjectList(FLOWDB.FindMatrixEngines(), sorted);

  for (size_t index = 0; index < widgets_.size(); ++index)
  {
    QString text;
    MatrixWidget::State state;

    Database::SortedObjectList::const_iterator engine_iter = sorted.find(index);
    if (engine_iter != sorted.end())
    {
      std::shared_ptr<const EngineObject> engine = std::static_pointer_cast<const EngineObject>(engine_iter->second);

      state.active = true;
      state.paused = engine->GetPaused();
      state.loop = engine->GetLoop();
      state.finished = engine->GetFinished();
      state.fps = engine->GetFPS();
      state.color = engine->GetColor();

      std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSequence(engine->GetSequence());
      if (seq)
      {
        if (seq->GetDuration().GetMs() > 0)
          state.percent = static_cast<float>(engine->GetPlayhead().GetMs() / seq->GetDuration().GetMs());

        text = seq->GetDescription();
        state.time_str = QStringLiteral("%1/%2").arg(engine->GetPlayhead().ToString(format)).arg(seq->GetDuration().ToString(format));
      }
      else
        state.time_str = engine->GetPlayhead().ToString(format);

      widgets_[index]->SetId(engine->GetId());
    }

    widgets_[index]->SetState(state);
    widgets_[index]->setText(text);
  }
}

void MatrixView::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}

void MatrixView::resizeEvent(QResizeEvent* /*event*/)
{
  const int kMargin = 16;

  // size to width
  int button_size = (width() - (static_cast<int>(Constants::kCols) + 1) * kMargin) / static_cast<int>(Constants::kCols);
  int total_size = (static_cast<int>(Constants::kRows) + 1) * kMargin + static_cast<int>(Constants::kRows) * button_size;
  if (total_size > height())
  {
    // does not fit, size to height
    button_size = (height() - (static_cast<int>(Constants::kRows) + 1) * kMargin) / static_cast<int>(Constants::kRows);
    total_size = (static_cast<int>(Constants::kCols) + 1) * kMargin + static_cast<int>(Constants::kCols) * button_size;
  }

  if (button_size < 1)
  {
    for (size_t i = 0; i < widgets_.size(); ++i)
      widgets_[i]->hide();

    return;
  }

  QPoint pos(qRound((width() - total_size) / 2.0) + kMargin, qRound((height() - total_size) / 2.0) + kMargin);
  int x = pos.x();
  int col = 0;
  for (size_t i = 0; i < widgets_.size(); ++i)
  {
    widgets_[i]->setGeometry(pos.x(), pos.y(), button_size, button_size);
    widgets_[i]->show();

    if (++col >= static_cast<int>(Constants::kCols))
    {
      col = 0;
      pos.rx() = x;
      pos.ry() += button_size + kMargin;
    }
    else
      pos.rx() += button_size + kMargin;
  }
}

void InitSettingsFromEngine(const EngineObject& engine, MatrixConfigDialog::Settings& settings)
{
  settings.sequence = engine.GetSequence();
  settings.loop = engine.GetLoop();
  settings.fps = engine.GetFPS();
  settings.color = engine.GetColor();
  settings.playback = engine.GetPlayback();
}

void MatrixView::onConfigure(size_t index)
{
  MatrixConfigDialog::Settings settings;

  Database::SortedObjectList sorted;
  Database::SortObjectList(FLOWDB.FindMatrixEngines(), sorted);

  std::shared_ptr<const EngineObject> engine;
  Database::SortedObjectList::const_iterator i = sorted.find(index);
  if (i != sorted.end())
  {
    engine = std::static_pointer_cast<const EngineObject>(i->second);
    InitSettingsFromEngine(*engine, settings);
  }
  else
  {
    EngineObject default_engine(ObjectType::kMatrixEngine);
    default_engine.SetDefaults();
    InitSettingsFromEngine(default_engine, settings);
    settings.sequence.reset();
  }

  MatrixConfigDialog dialog(settings, this);
  if (dialog.exec() != MatrixConfigDialog::Accepted)
    return;

  settings = dialog.GetSettings();
  if (settings.sequence.has_value())
  {
    // add/update
    EngineObject new_engine(ObjectType::kMatrixEngine);
    if (engine)
    {
      new_engine = *engine;
    }
    else
    {
      new_engine.SetId(QUuid::createUuid());
      new_engine.SetDefaults();
    }

    new_engine.SetIndex(index);
    new_engine.SetSequence(settings.sequence.value());
    new_engine.SetLoop(settings.loop);
    new_engine.SetFPS(settings.fps);
    new_engine.SetColor(settings.color);
    new_engine.SetPlayback(settings.playback);
    FLOWDB.Submit(CmdGroup(Cmd(new_engine), tr("Edit Matrix Sequence")));
  }
  else if (engine)
    FLOWDB.Submit(CmdGroup(Cmd(engine->GetKey()), tr("Delete Matrix Sequence")));  // remove matrix engine
}

void MatrixView::DatabaseCallback_Changed(const ObjectKeyList& /*keys*/)
{
  if (isVisible())
    Refresh();
}
}  // namespace flow
