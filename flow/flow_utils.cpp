#include "flow_utils.h"
#include "flow_object.h"
#include "flow_database.h"
#include "flow_lib.h"
#include "flow_engine_object.h"
#include "flow_sequence_object.h"
#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_selection_object.h"
#include "flow_settings_object.h"
#include "flow_audio_object.h"
#include "flow_ui_audio_import_dialog.h"
#include "etc_qt_widgets.h"
#include "etc_compiler.h"

#include <optional>

#include "flow_leak_detector.h"

namespace flow
{
QString Translate(TextFormat text_format, const char* translate_context, const QString& text)
{
  switch (text_format)
  {
    case TextFormat::kTranslated:
    case TextFormat::kTranslatedShort: return QCoreApplication::translate(translate_context, text.toLatin1());
    default: break;
  }

  return text;
}

QString GetObjectTypeName(ObjectType type, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ObjectType::kSelection: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Selection")); break;
    case ObjectType::kSequence: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Sequence")); break;
    case ObjectType::kTrack: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Track")); break;
    case ObjectType::kEvent: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Event")); break;
    case ObjectType::kChannelTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Channel")); break;
    case ObjectType::kGroupTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Group")); break;
    case ObjectType::kSubTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Sub")); break;
    case ObjectType::kMacroTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Macro")); break;
    case ObjectType::kCueTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Cue")); break;
    case ObjectType::kCustomTarget: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Custom")); break;
    case ObjectType::kSettings: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Settings")); break;
    case ObjectType::kRuntime: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Runtime")); break;
    case ObjectType::kEngine: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Engine")); break;
    case ObjectType::kAudio: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Audio")); break;
    case ObjectType::kMatrixEngine: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Matrix")); break;
    case ObjectType::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("ObjectType", "Invalid")); break;
    case ObjectType::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("ObjectType", "Unknown(%1)")).arg(static_cast<int>(type)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "ObjectType", name);
}

QString GetTimeFormatName(Time::Format time_format, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (time_format)
  {
    case Time::Format::kHybrid: name = QLatin1String(QT_TRANSLATE_NOOP("TimeFormat", "Time + Frame")); break;
    case Time::Format::kTime: name = QLatin1String(QT_TRANSLATE_NOOP("TimeFormat", "Time")); break;
    case Time::Format::kFrames: name = QLatin1String(QT_TRANSLATE_NOOP("TimeFormat", "Frame")); break;
    case Time::Format::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("TimeFormat", "Invalid")); break;
    case Time::Format::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("TimeFormat", "Unknown(%1)")).arg(static_cast<int>(time_format)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "TimeFormat", name);
}

QString GetCurveTypeName(CurveType type, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case CurveType::kLinear: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Linear")); break;
    case CurveType::kEaseIn: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Ease In")); break;
    case CurveType::kEaseOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Ease Out")); break;
    case CurveType::kEaseInOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Ease In/Out")); break;
    case CurveType::kElasticIn: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Elastic In")); break;
    case CurveType::kElasticOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Elastic Out")); break;
    case CurveType::kElasticInOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Elastic In/Out")); break;
    case CurveType::kBackIn: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Back In")); break;
    case CurveType::kBackOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Back Out")); break;
    case CurveType::kBackInOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Back In/Out")); break;
    case CurveType::kBounceIn: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Bounce In")); break;
    case CurveType::kBounceOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Bounce Out")); break;
    case CurveType::kBounceInOut: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Bounce In/Out")); break;
    case CurveType::kSnap: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Snap")); break;
    case CurveType::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("CurveType", "Invalid")); break;
    case CurveType::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("CurveType", "Unknown(%1)")).arg(static_cast<int>(type)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "CurveType", name);
}

QString GetPropTypeName(PropType type, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case PropType::kName: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Name")); break;
    case PropType::kValueType: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Type")); break;
    case PropType::kValue: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Value")); break;
    case PropType::kCurve: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Curve")); break;
    case PropType::kOsc: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "OSC")); break;
    case PropType::kDuration: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Duration")); break;
    case PropType::kScript: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Script")); break;
    case PropType::kTime: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Time")); break;
    case PropType::kRepeat: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Repeat")); break;
    case PropType::kFPS: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "FPS")); break;
    case PropType::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("PropType", "Invalid")); break;
    case PropType::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("PropType", "Unknown(%1)")).arg(static_cast<int>(type)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "PropType", name);
}

QString GetValueTypeName(ValueType type, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ValueType::kFade: name = QLatin1String(QT_TRANSLATE_NOOP("ValueType", "Fade")); break;
    case ValueType::kColor: name = QLatin1String(QT_TRANSLATE_NOOP("ValueType", "Color")); break;
    case ValueType::kTrigger: name = QLatin1String(QT_TRANSLATE_NOOP("ValueType", "Trigger")); break;
    case ValueType::kScript: name = QLatin1String(QT_TRANSLATE_NOOP("ValueType", "Script")); break;
    case ValueType::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("ValueType", "Invalid")); break;
    case ValueType::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("ValueType", "Unknown(%1)")).arg(static_cast<int>(type)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "ValueType", name);
}

QString GetImportExportTypeName(ImportExportType type, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ImportExportType::kEosShowControl: name = QLatin1String(QT_TRANSLATE_NOOP("ImportExportType", "Eos Show Control")); break;
    case ImportExportType::kEosEffect: name = QLatin1String(QT_TRANSLATE_NOOP("ImportExportType", "Eos Effect")); break;
    case ImportExportType::kEosCueList: name = QLatin1String(QT_TRANSLATE_NOOP("ImportExportType", "Eos Cue List")); break;
    case ImportExportType::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("ImportExportType", "Invalid")); break;
    case ImportExportType::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("ImportExportType", "Unknown(%1)")).arg(static_cast<int>(type)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "ImportExportType", name);
}

QString GetImportExportTypeFileExt(ImportExportType type)
{
  QString ext;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ImportExportType::kEosShowControl:
    case ImportExportType::kEosCueList: return QLatin1String("csv");

    case ImportExportType::kEosEffect: return QLatin1String("asc");

    case ImportExportType::kInvalid:
    case ImportExportType::kCount: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return QLatin1String("txt");
}

QString GetBusyStatusName(BusyStatus status, bool engine, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (status)
  {
    case BusyStatus::kNone: name = QLatin1String(QT_TRANSLATE_NOOP("BusyStatus", "None")); break;
    case BusyStatus::kLoadingAudio: name = engine ? QLatin1String(QT_TRANSLATE_NOOP("BusyStatus", "Buffering Audio")) : QLatin1String(QT_TRANSLATE_NOOP("BusyStatus", "Rendering Audio")); break;
    case BusyStatus::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("BusyStatus", "Invalid")); break;
    case BusyStatus::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("BusyStatus", "Unknown(%1)")).arg(static_cast<int>(status)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "BusyStatus", name);
}

QString GetSocketStateName(QAbstractSocket::SocketState state, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (state)
  {
    case QAbstractSocket::UnconnectedState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Unconnected")); break;
    case QAbstractSocket::HostLookupState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Host Lookup")); break;
    case QAbstractSocket::ConnectingState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Connecting")); break;
    case QAbstractSocket::ConnectedState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Connected")); break;
    case QAbstractSocket::BoundState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Bound")); break;
    case QAbstractSocket::ListeningState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Listening")); break;
    case QAbstractSocket::ClosingState: name = QLatin1String(QT_TRANSLATE_NOOP("SocketState", "Closing")); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "SocketState", name);
}

QString GetPlaybackActionName(PlaybackAction action, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (action)
  {
    case PlaybackAction::kPlayPause: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "Play/Pause")); break;
    case PlaybackAction::kPlay: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "Play")); break;
    case PlaybackAction::kPause: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "Pause")); break;
    case PlaybackAction::kSeekStart: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "To Start")); break;
    case PlaybackAction::kSeekEnd: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "To End")); break;
    case PlaybackAction::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackAction", "Invalid")); break;
    case PlaybackAction::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("PlaybackAction", "Unknown(%1)")).arg(static_cast<int>(action)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "PlaybackAction", name);
}

QString GetPlaybackBehaviorName(PlaybackBehavior behavior, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (behavior)
  {
    case PlaybackBehavior::kPlayFromStart: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackBehavior", "Always Play From Start")); break;
    case PlaybackBehavior::kPauseAtStart: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackBehavior", "Always Pause At Start")); break;
    case PlaybackBehavior::kPauseAtEnd: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackBehavior", "Always Pause At End")); break;
    case PlaybackBehavior::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("PlaybackBehavior", "Invalid")); break;
    case PlaybackBehavior::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("PlaybackBehavior", "Unknown(%1)")).arg(static_cast<int>(behavior)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return Translate(format, "PlaybackBehavior", name);
}

QString GetModifierKeyName(ModifierKey modifier, TextFormat format /*= TextFormat::kDefault*/)
{
  QString name;

  QKeySequence::SequenceFormat fmt = QKeySequence::PortableText;
  if (format == TextFormat::kTranslated)
    fmt = QKeySequence::NativeText;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (modifier)
  {
    case ModifierKey::kNone: name = QLatin1String(QT_TRANSLATE_NOOP("ModifierKey", "None")); break;
    case ModifierKey::kShift: name = QKeySequence(Qt::ShiftModifier).toString(fmt); break;
    case ModifierKey::kControl: name = QKeySequence(Qt::ControlModifier).toString(fmt); break;
    case ModifierKey::kAlt: name = QKeySequence(Qt::AltModifier).toString(fmt); break;
    case ModifierKey::kInvalid: name = QLatin1String(QT_TRANSLATE_NOOP("ModifierKey", "Invalid")); break;
    case ModifierKey::kCount: name = QStringLiteral(QT_TRANSLATE_NOOP("ModifierKey", "Unknown(%1)")).arg(static_cast<int>(modifier)); break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  if (name.endsWith(QLatin1Char('+')))
    name.chop(1);

  return name;
}

bool IsStockObject(ObjectType type)
{
  switch (type)
  {
    case ObjectType::kSelection:
    case ObjectType::kSettings:
    case ObjectType::kRuntime:
    case ObjectType::kEngine: return true;

    default: break;
  }

  return false;
}

bool IsUndoableObject(ObjectType type)
{
  switch (type)
  {
    case ObjectType::kRuntime:
    case ObjectType::kInvalid: return false;

    default: break;
  }

  return true;
}

bool IsTargetObject(ObjectType type)
{
  switch (type)
  {
    case ObjectType::kChannelTarget:
    case ObjectType::kGroupTarget:
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget:
    case ObjectType::kCustomTarget: return true;

    default: break;
  }

  return false;
}

bool IsEngineObject(ObjectType type)
{
  switch (type)
  {
    case ObjectType::kEngine:
    case ObjectType::kMatrixEngine: return true;

    default: break;
  }

  return false;
}

QIcon CreateIconForObject(const QSize& size, double devicePixelRatio, std::shared_ptr<const Object> obj)
{
  if (devicePixelRatio <= 0)
    devicePixelRatio = 1;

  QSize pixmapSize = size * devicePixelRatio;
  if (pixmapSize.isEmpty())
    return QIcon();

  QPixmap pixmap(pixmapSize);
  pixmap.fill(Qt::transparent);

  QPainter painter;
  if (!painter.begin(&pixmap))
    return QIcon();

  const double kMargin = qRound(2 * devicePixelRatio);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(obj ? obj->GetColor() : Qt::black);
  painter.drawRoundedRect(QRectF(0, 0, pixmapSize.width(), pixmapSize.height()).adjusted(kMargin, kMargin, -kMargin, -kMargin), 3, 3);
  painter.end();

  pixmap.setDevicePixelRatio(devicePixelRatio);

  return QIcon(pixmap);
}

int NumDigits(int64_t n)
{
  int count = 1;
  if (n < 0)
    n = -n;

  for (;;)
  {
    n /= 10;
    if (n == 0)
      break;

    count++;
  }

  return count;
}

void SetFullFilePermissions(const QString& path)
{
  QFile::setPermissions(path, QFile::WriteOwner);
  QFile::setPermissions(path, QFile::WriteUser);
  QFile::setPermissions(path, QFile::WriteGroup);
}

bool RemoveFile(const QString& path)
{
  if (!QFile::exists(path))
    return true;

  if (QFile::remove(path))
    return true;

  SetFullFilePermissions(path);
  return QFile::remove(path);
}

bool PathsMatch(const QString& old_path, const QString& new_path)
{
  QFileInfo old(old_path);
  if (!old.exists())
    return false;

  return old == QFileInfo(new_path);
}

bool RenameFile(const QString& old_path, const QString& new_path)
{
  if (PathsMatch(old_path, new_path))
    return true;

  RemoveFile(new_path);

  if (QFile::rename(old_path, new_path))
    return true;

  SetFullFilePermissions(old_path);
  return QFile::rename(old_path, new_path);
}

float GetCurveValue(CurveType type, float percent)
{
  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case CurveType::kLinear:
    case CurveType::kInvalid:
    case CurveType::kCount: break;

    case CurveType::kEaseIn: return static_cast<float>(QEasingCurve(QEasingCurve::InCubic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kEaseOut: return static_cast<float>(QEasingCurve(QEasingCurve::OutCubic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kEaseInOut: return static_cast<float>(QEasingCurve(QEasingCurve::OutInCubic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kElasticIn: return static_cast<float>(QEasingCurve(QEasingCurve::InElastic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kElasticOut: return static_cast<float>(QEasingCurve(QEasingCurve::OutElastic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kElasticInOut: return static_cast<float>(QEasingCurve(QEasingCurve::InOutElastic).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBackIn: return static_cast<float>(QEasingCurve(QEasingCurve::InBack).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBackOut: return static_cast<float>(QEasingCurve(QEasingCurve::OutBack).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBackInOut: return static_cast<float>(QEasingCurve(QEasingCurve::InOutBack).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBounceIn: return static_cast<float>(QEasingCurve(QEasingCurve::InBounce).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBounceOut: return static_cast<float>(QEasingCurve(QEasingCurve::OutBounce).valueForProgress(static_cast<float>(percent)));
    case CurveType::kBounceInOut: return static_cast<float>(QEasingCurve(QEasingCurve::InOutBounce).valueForProgress(static_cast<float>(percent)));
    case CurveType::kSnap: return ((percent >= 1 || qFuzzyCompare(percent, 1.0f)) ? 1.0f : 0);
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return percent;
}

int GetValueComponents(ValueType type)
{
  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ValueType::kFade: return 1;

    case ValueType::kColor:
    case ValueType::kScript: return 3;

    case ValueType::kTrigger:
    case ValueType::kCount:
    case ValueType::kInvalid: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return 0;
}

void PlaybackSeekStart()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(Time(0), cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackSeekPrev()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(seq->GetPrevTime(engine->GetPlayhead()), cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackPause(bool pause)
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePaused(pause, cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackTogglePause()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePaused(!engine->GetPaused(), cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackSeekNext()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(seq->GetNextTime(engine->GetPlayhead()), cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackSeekEnd()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(seq->GetDuration(), cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackLoop(bool loop)
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WriteLoop(loop, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, qApp->tr("Playback Loop")));
}

void PlaybackStep(bool forward, bool single_frame /*= true*/)
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Time delta = Time::ForSeconds(1);
  if (single_frame)
  {
    std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
    if (settings)
      delta = settings->GetSnap();
  }

  if (!forward)
    delta = Time(-delta.GetMs());

  Time playhead = std::clamp(engine->GetPlayhead() + delta, Time(0), seq->GetDuration());
  if (playhead == engine->GetPlayhead())
    return;  // no change

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(playhead, cmd.json());
  FLOWDB.Submit(cmd);
}

void PlaybackSeek(const Time& t)
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(qBound(Time(0), t, seq->GetDuration()), cmd.json());
  FLOWDB.Submit(cmd);
}

void MuteAudio(bool on)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteMuteAudio(on, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, qApp->tr("Mute Audio")));
}

void MuteNetwork(bool on)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteMuteNetwork(on, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, qApp->tr("Mute Network")));
}

void SetSelectedSequence(const QUuid& id)
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSequence(id);
  if (!seq)
    return;  // no such sequence

  std::shared_ptr<const SelectionObject> sel = FLOWDB.FindSelection();
  if (!sel)
    return;  // no selection

  Cmd cmd(sel->GetKey());
  SelectionObject::WriteSequence(id, cmd.json());
  CmdGroup group(cmd);
  group.SetText(qApp->tr("Select Sequence %1").arg(seq->GetName()));
  FLOWDB.Submit(group);
}

bool ImportAudio(const QString& path, QWidget* parent)
{
  AudioObject audio;
  if (!audio.Load(path))
  {
    QMessageBox::critical(parent, QString(), qApp->tr("Unable to import audio %1").arg(NativePath(path)));
    return false;
  }

  AudioImportDialog dialog(parent);
  dialog.Load(audio.GetFileData());
  if (dialog.exec() != AudioImportDialog::Accepted)
    return false;

  audio.SetDuration(Time::ForSeconds(dialog.GetSeconds()));
  audio.SetClip(dialog.GetClip());
  audio.SetLTCChannel(dialog.GetLTCChannel());
  audio.SetLTC(dialog.GetLTC());
  FLOWDB.Submit(CmdGroup(Cmd(audio), qApp->tr("Import audio")));
  return true;
}

QString NativePath(const QString& path)
{
  QString native = path;

#if defined(Q_OS_WIN)
  native.replace(QLatin1Char('/'), QLatin1Char('\\'));
#else
  native.replace(QLatin1Char('\\'), QLatin1Char('/'));
#endif

  return native;
}

double Snap(const double& value, const double& snap)
{
  if (snap == 0)
    return value;

  return std::round(value / snap) * snap;
}

double SnapNext(const double& value, const double& snap)
{
  double s = Snap(value, snap);
  if (s > value)
    return s;
  return s + snap;
}

double SnapPrev(const double& value, const double& snap)
{
  double s = Snap(value, snap);
  if (s < value)
    return s;
  return s - snap;
}

Time Snap(const Time& t, const Time& snap)
{
  return Time::Rounded(Snap(t.GetMs(), snap.GetMs()));
}

Time SnapNext(const Time& t, const Time& snap)
{
  return Time::Rounded(SnapNext(t.GetMs(), snap.GetMs()));
}

Time SnapPrev(const Time& t, const Time& snap)
{
  return Time::Rounded(SnapPrev(t.GetMs(), snap.GetMs()));
}

std::optional<Time> GetLTC(const Time& t)
{
  std::shared_ptr<const AudioObject> audio = FLOWDB.FindAudio();
  if (!audio || audio->GetLTC().empty())
    return std::nullopt;

  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return std::nullopt;

  return GetLTC(*settings, *audio, t);
}

std::optional<Time> GetLTC(const SettingsObject& settings, const AudioObject& audio, const Time& t)
{
  if (audio.GetLTC().empty())
    return std::nullopt;

  double audio_start = settings.GetAudioTime().GetMs();
  double audio_end = audio.GetDuration().GetMs();
  double duration = audio_end - audio_start;
  if (duration <= 0)
    return std::nullopt;

  double percent = (t.GetMs() - audio_start) / static_cast<double>(duration);
  return TimeAtPercent(audio.GetLTC(), percent);
}

ModifierKey QtModifiersToFlow(Qt::KeyboardModifiers modifiers)
{
  if (modifiers.testFlag(Qt::ShiftModifier))
    return ModifierKey::kShift;

  if (modifiers.testFlag(Qt::ControlModifier))
    return ModifierKey::kControl;

  if (modifiers.testFlag(Qt::AltModifier))
    return ModifierKey::kAlt;

  return ModifierKey::kNone;
}

void SetObjectDirtyFlags(const ObjectKeyList& keys, ObjectDirtyFlags& dirty)
{
  for (ObjectKeyList::TypeLookup::const_iterator i = keys.typeLookup().begin(); i != keys.typeLookup().end(); ++i)
    dirty.set(static_cast<size_t>(i->first));
}
}  // namespace flow
