#include "flow_animation.h"
#include "flow_json.h"

namespace flow
{
Animation::Animation(const KeyframeList& keyframes /*= KeyframeList()*/)
  : keyframes_(keyframes)
{
}

bool Animation::operator==(const Animation& other) const
{
  return (id_ == other.id_ && osc_ == other.osc_ && keyframes_ == other.keyframes_);
}

void Animation::InsertKeyframe(const Time& t, const Keyframe& keyframe)
{
  keyframes_[t] = keyframe;
}

void Animation::ToJson(Json& json) const
{
  json.WriteId(QLatin1String("id"), id_);
  json.WriteString(QLatin1String("osc"), osc_);

  QJsonArray json_array;
  for (KeyframeList::const_iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
  {
    const Time& t = i->first;
    const Keyframe& keyframe = i->second;

    Json json_keyframe;
    json_keyframe.WriteTime(QLatin1String("time"), t);
    keyframe.ToJson(json_keyframe);
    json_array << json_keyframe.objConst();
  }

  json.WriteValue(QLatin1String("keyframes"), json_array);
}

void Animation::FromJson(const Json& json)
{
  json.ReadId(QLatin1String("id"), id_);
  json.ReadString(QLatin1String("osc"), osc_);

  QJsonValue json_array_value;
  if (!json.ReadValue(QLatin1String("keyframes"), json_array_value))
    return;

  keyframes_.clear();

  QJsonArray json_array = json_array_value.toArray();
  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_keyframe(json_array[i].toObject());

    Time t;
    if (!json_keyframe.ReadTime(QLatin1String("time"), t))
      continue;

    Keyframe keyframe;
    keyframe.FromJson(json_keyframe);
    keyframes_[t] = keyframe;
  }
}

Animation::FindResult Animation::FindKeyframe(const QUuid& id, KeyframeList& keyframes)
{
  // NOTE: maybe replace linear search with lookup table
  FindResult result;

  for (KeyframeList::iterator i = keyframes.begin(); i != keyframes.end(); ++i)
  {
    if (i->second.GetId() == id)
    {
      result.t = i->first;
      result.keyframe = &(i->second);
      break;
    }
  }

  return result;
}

bool Animation::RemoveKeyframe(const QUuid& id, KeyframeList& keyframes)
{
  for (KeyframeList::iterator i = keyframes.begin(); i != keyframes.end(); ++i)
  {
    if (i->second.GetId() == id)
    {
      keyframes.erase(i);
      return true;
    }
  }

  return false;
}

void Animation::MoveKeyframes(const Time& delta, KeyframeList& keyframes)
{
  if (delta == Time(0))
    return;

  KeyframeList temp = keyframes;
  keyframes.clear();
  for (KeyframeList::const_iterator i = temp.begin(); i != temp.end(); ++i)
    keyframes[i->first + delta] = i->second;
}

bool Animation::MoveKeyframe(const Time& old_time, const Time& new_time, KeyframeList& keyframes)
{
  if (old_time == new_time || new_time < Time(0))
    return false;  // no change, or invalid time

  KeyframeList::iterator old_iter = keyframes.find(old_time);
  if (old_iter == keyframes.end())
    return false;  // no such keyframe

  if (keyframes.find(new_time) != keyframes.end())
    return false;  // existing keyframe at this time

  keyframes[new_time] = old_iter->second;
  keyframes.erase(old_iter);
  return true;
}

std::optional<TimeRange> Animation::GetTimeRange(const KeyframeList& keyframes)
{
  if (keyframes.empty())
    return std::nullopt;

  return TimeRange(keyframes.begin()->first, keyframes.rbegin()->first);
}

void Animation::ScaleKeyframes(float percent, KeyframeList& keyframes)
{
  if (percent < 0)
    return;

  KeyframeList temp = keyframes;
  keyframes.clear();

  for (KeyframeList::const_iterator i = temp.begin(); i != temp.end(); ++i)
    keyframes[i->first * percent] = i->second;
}

void Animation::MakeUnique()
{
  id_ = QUuid::createUuid();

  for (KeyframeList::iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
    i->second.SetId(QUuid::createUuid());
}
}  // namespace flow
