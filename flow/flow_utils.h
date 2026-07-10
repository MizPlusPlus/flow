#pragma once
#include "flow_globals.h"
#include "flow_time.h"
#include "etc_qt_core.h"
#include "etc_qt_gui.h"
#include "etc_qt_network.h"

#include <unordered_set>
#include <optional>
#include <bitset>

class QListWidget;

namespace flow
{
class Object;
class ObjectKeyList;
class SettingsObject;
class AudioObject;

inline void hash_combine(std::size_t& /*seed*/) {}

template <typename T, typename... Rest>
inline void hash_combine(std::size_t& seed, const T& v, Rest... rest)
{
  std::hash<T> hasher;
  seed ^= hasher(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
  hash_combine(seed, rest...);
}

struct QUuidHasher
{
  std::size_t operator()(const QUuid& uid) const { return static_cast<std::size_t>(qHash(uid)); }
};

struct EnumHasher
{
  template <typename T>
  std::size_t operator()(T t) const
  {
    return static_cast<std::size_t>(t);
  }
};

typedef std::unordered_set<QUuid, QUuidHasher> IdSet;
typedef std::bitset<static_cast<size_t>(ObjectType::kCount)> ObjectDirtyFlags;

QString GetObjectTypeName(ObjectType type, TextFormat format = TextFormat::kDefault);
QString GetTimeFormatName(Time::Format time_format, TextFormat format = TextFormat::kDefault);
QString GetCurveTypeName(CurveType type, TextFormat format = TextFormat::kDefault);
QString GetPropTypeName(PropType type, TextFormat format = TextFormat::kDefault);
QString GetValueTypeName(ValueType type, TextFormat format = TextFormat::kDefault);
QString GetImportExportTypeName(ImportExportType type, TextFormat format = TextFormat::kDefault);
QString GetImportExportTypeFileExt(ImportExportType type);
QString GetBusyStatusName(BusyStatus status, bool engine, TextFormat format = TextFormat::kDefault);
QString GetSocketStateName(QAbstractSocket::SocketState state, TextFormat format = TextFormat::kDefault);
QString GetPlaybackActionName(PlaybackAction action, TextFormat format = TextFormat::kDefault);
QString GetPlaybackBehaviorName(PlaybackBehavior behavior, TextFormat format = TextFormat::kDefault);
QString GetModifierKeyName(ModifierKey modifier, TextFormat format = TextFormat::kDefault);
bool IsStockObject(ObjectType type);
bool IsUndoableObject(ObjectType type);
bool IsTargetObject(ObjectType type);
bool IsEngineObject(ObjectType type);
QIcon CreateIconForObject(const QSize& size, double devicePixelRatio, std::shared_ptr<const Object> obj);
int NumDigits(int64_t n);
void SetFullFilePermissions(const QString& path);
bool RemoveFile(const QString& path);
bool RenameFile(const QString& old_path, const QString& new_path);
float GetCurveValue(CurveType type, float percent);
int GetValueComponents(ValueType type);
void PlaybackSeekStart();
void PlaybackSeekPrev();
void PlaybackPause(bool pause);
void PlaybackTogglePause();
void PlaybackSeekNext();
void PlaybackSeekEnd();
void PlaybackLoop(bool loop);
void PlaybackStep(bool forward, bool single_frame = true);
void PlaybackSeek(const Time& t);
void MuteAudio(bool on);
void MuteNetwork(bool on);
void SetSelectedSequence(const QUuid& id);
bool ImportAudio(const QString& path, QWidget* parent);
QString NativePath(const QString& path);
double Snap(const double& value, const double& snap);
double SnapNext(const double& value, const double& snap);
double SnapPrev(const double& value, const double& snap);
Time Snap(const Time& t, const Time& snap);
Time SnapNext(const Time& t, const Time& snap);
Time SnapPrev(const Time& t, const Time& snap);
std::optional<Time> GetLTC(const Time& t);
std::optional<Time> GetLTC(const SettingsObject& settings, const AudioObject& audio, const Time& t);
ModifierKey QtModifiersToFlow(Qt::KeyboardModifiers modifiers);
void SetObjectDirtyFlags(const ObjectKeyList& keys, ObjectDirtyFlags& dirty);
}  // namespace flow
