#include "flow_engine_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
Playback::Playback()
{
  actions[static_cast<size_t>(ModifierKey::kNone)].press = PlaybackAction::kPlayPause;
  actions[static_cast<size_t>(ModifierKey::kShift)].press = PlaybackAction::kSeekStart;
  actions[static_cast<size_t>(ModifierKey::kControl)].press = PlaybackAction::kPlay;
  actions[static_cast<size_t>(ModifierKey::kAlt)].press = PlaybackAction::kPause;
}

PlaybackAction Playback::ActionForButton(bool press, ModifierKey modifier) const
{
  if (static_cast<size_t>(modifier) < actions.size())
    return (press ? actions[static_cast<size_t>(modifier)].press : actions[static_cast<size_t>(modifier)].release);

  return PlaybackAction::kInvalid;
}

void Playback::ToJson(Json& json) const
{
  QJsonArray actions_array;
  for (size_t i = 0; i < actions.size(); ++i)
  {
    Json json_button;
    json_button.WriteEnum(QLatin1String("press"), actions[i].press);
    json_button.WriteEnum(QLatin1String("release"), actions[i].release);
    actions_array << json_button.objConst();
  }

  json.WriteValue(QLatin1String("actions"), actions_array);

  QJsonArray behaviors_array;
  for (size_t i = 0; i < behaviors.size(); ++i)
  {
    if (behaviors.test(i))
      behaviors_array << static_cast<int>(i);
  }

  json.WriteValue(QLatin1String("behaviors"), behaviors_array);
}

void Playback::FromJson(const Json& json)
{
  QJsonValue actions_array_value;
  if (json.ReadValue(QLatin1String("actions"), actions_array_value))
  {
    QJsonArray actions_array = actions_array_value.toArray();
    int count = qMin(static_cast<int>(qMax(0, actions_array.size())), static_cast<int>(actions.size()));
    for (int i = 0; i < count; ++i)
    {
      Json json_button(actions_array[i].toObject());
      json_button.ReadEnum(QLatin1String("press"), PlaybackAction::kCount, PlaybackAction::kInvalid, actions[static_cast<size_t>(i)].press);
      json_button.ReadEnum(QLatin1String("release"), PlaybackAction::kCount, PlaybackAction::kInvalid, actions[static_cast<size_t>(i)].release);
    }
  }

  QJsonValue behaviors_array_value;
  if (json.ReadValue(QLatin1String("behaviors"), behaviors_array_value))
  {
    behaviors.reset();

    QJsonArray behaviors_array = behaviors_array_value.toArray();
    for (int i = 0; i < behaviors_array.size(); ++i)
    {
      int behavior = behaviors_array[i].toInt();
      if (behavior >= 0 && static_cast<size_t>(behavior) < behaviors.size())
        behaviors.set(static_cast<size_t>(behavior));
    }
  }
}

EngineObject::EngineObject(ObjectType type)
  : Object(type)
{
  id_ = QUuid();
}

Object& EngineObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == type_))
    (*this) = static_cast<const EngineObject&>(other);

  return (*this);
}

EngineObject& EngineObject::operator=(const EngineObject& other)
{
  Object::operator=(other);
  loop_ = other.loop_;
  fps_ = other.fps_;
  sequence_ = other.sequence_;
  playback_ = other.playback_;
  data_ = other.data_;
  endpoint_data_ = other.endpoint_data_;
  return (*this);
}

bool EngineObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == type_))
    return false;

  return ((*this) == static_cast<const EngineObject&>(other));
}

bool EngineObject::operator==(const EngineObject& other) const
{
  return (Object::operator==(other) && loop_ == other.loop_ && qFuzzyCompare(fps_, other.fps_) && sequence_ == other.sequence_ && playback_ == other.playback_ && data_ == other.data_ &&
          endpoint_data_ == other.endpoint_data_);
}

void EngineObject::WritePlayhead(const Time& playhead, Json& json)
{
  json.WriteTime(QLatin1String("playhead"), playhead);
}

void EngineObject::WritePaused(bool paused, Json& json)
{
  json.WriteBool(QLatin1String("paused"), paused);
}

void EngineObject::WriteLoop(bool loop, Json& json)
{
  json.WriteBool(QLatin1String("loop"), loop);
}

void EngineObject::WriteFinished(bool finished, Json& json)
{
  json.WriteBool(QLatin1String("finished"), finished);
}

void EngineObject::WriteFPS(float fps, Json& json)
{
  json.WriteFloat(QLatin1String("fps"), fps);
}

void EngineObject::WriteStatus(BusyStatus status, Json& json)
{
  json.WriteEnum(QLatin1String("status"), status);
}

void EngineObject::WriteSequence(const QUuid& sequence, Json& json)
{
  json.WriteId(QLatin1String("sequence"), sequence);
}

void EngineObject::WritePlayback(const Playback& playback, Json& json)
{
  Json json_playback;
  playback.ToJson(json_playback);
  json.WriteJson(QLatin1String("playback"), json_playback);
}

void EngineObject::ReadPlayback(const Json& json, Playback& playback, Json* delta /*= nullptr*/)
{
  Json json_playback;
  if (!json.ReadJson(QLatin1String("playback"), json_playback))
    return;

  Playback new_playback;
  new_playback.FromJson(json_playback);
  if (new_playback == playback)
    return;

  if (delta)
    WritePlayback(playback, *delta);

  playback = new_playback;
}

void EngineObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteLoop(loop_, json);
  WriteFPS(fps_, json);
  WriteSequence(sequence_, json);
  WritePlayback(playback_, json);

  WritePlayhead(data_.playhead, json);
  WritePaused(data_.paused, json);
  WriteFinished(data_.finished, json);
  WriteStatus(data_.status, json);
}

void EngineObject::FromJsonPrivate(const Json& json, bool engine_db, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadBool(QLatin1String("loop"), loop_, delta);
  json.ReadFloat(QLatin1String("fps"), fps_, delta);
  json.ReadId(QLatin1String("sequence"), sequence_, delta);
  ReadPlayback(json, playback_, delta);

  if (!engine_db)
    return;

  json.ReadTime(QLatin1String("playhead"), data_.playhead, delta);
  json.ReadBool(QLatin1String("paused"), data_.paused, delta);
  json.ReadBool(QLatin1String("finished"), data_.finished, delta);
  json.ReadEnum(QLatin1String("status"), BusyStatus::kCount, BusyStatus::kInvalid, data_.status, delta);
}
}  // namespace flow
