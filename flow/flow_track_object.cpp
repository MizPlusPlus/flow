#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
TrackObject::TrackObject()
  : Object(ObjectType::kTrack)
{
}

Object& TrackObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kTrack))
    (*this) = static_cast<const TrackObject&>(other);

  return (*this);
}

TrackObject& TrackObject::operator=(const TrackObject& other)
{
  Object::operator=(other);
  expanded_ = other.expanded_;
  events_ = other.events_;
  return (*this);
}

bool TrackObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kTrack))
    return false;

  return ((*this) == static_cast<const TrackObject&>(other));
}

bool TrackObject::operator==(const TrackObject& other) const
{
  return (Object::operator==(other) && expanded_ == other.expanded_ && events_ == other.events_);
}

void TrackObject::WriteExpanded(bool expanded, Json& json)
{
  json.WriteBool(QLatin1String("expanded"), expanded);
}

void TrackObject::WriteEventList(const EventList& events, Json& json)
{
  QJsonArray json_array;
  for (EventList::const_iterator i = events.begin(); i != events.end(); ++i)
  {
    const Time& t = i->first;
    const Event& event = i->second;

    Json json_event;
    json_event.WriteTime(QLatin1String("time"), t);
    json_event.WriteId(QLatin1String("id"), event.id);
    json_event.WriteTime(QLatin1String("duration"), event.duration);
    json_event.WriteBool(QLatin1String("repeat"), event.repeat);
    json_event.WriteFloat(QLatin1String("fps"), event.fps);
    json_array << json_event.objConst();
  }

  json.WriteValue(QLatin1String("events"), json_array);
}

void TrackObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteExpanded(expanded_, json);
  WriteEventList(events_, json);
}

void TrackObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);

  json.ReadBool(QLatin1String("expanded"), expanded_, delta);

  QJsonValue json_array_value;
  if (!json.ReadValue(QLatin1String("events"), json_array_value))
    return;

  EventList events;
  QJsonArray json_array = json_array_value.toArray();
  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_event(json_array[i].toObject());

    Time t;
    if (!json_event.ReadTime(QLatin1String("time"), t))
      continue;

    Event event;
    if (!json_event.ReadId(QLatin1String("id"), event.id))
      continue;

    if (!json_event.ReadTime(QLatin1String("duration"), event.duration))
      continue;

    json_event.ReadBool(QLatin1String("repeat"), event.repeat);
    json_event.ReadFloat(QLatin1String("fps"), event.fps);

    events[t] = event;
  }

  if (events_ != events)
  {
    if (delta)
      WriteEventList(events_, *delta);

    events_.swap(events);
  }
}

const TrackObject::Event* TrackObject::GetEvent(const Time& t) const
{
  EventList::const_iterator i = events_.find(t);
  if (i == events_.end())
    return nullptr;

  return &(i->second);
}

std::optional<TrackObject::FindResult> TrackObject::FindEventContaining(const Time& t, const TrackObject::EventList& events)
{
  TrackObject::EventList::const_iterator i = events.lower_bound(t);
  if (i == events.end())
  {
    TrackObject::EventList::const_reverse_iterator ri = events.rbegin();
    if (ri != events.rend() && t >= ri->first && t <= (ri->first + ri->second.duration))
    {
      FindResult result;
      result.t = ri->first;
      result.duration = ri->second.duration;
      return result;
    }
  }
  else if (i->first == t)
  {
    FindResult result;
    result.t = i->first;
    result.duration = i->second.duration;
    return result;
  }
  else if (i != events.begin())
  {
    --i;
    if (t >= i->first && t <= (i->first + i->second.duration))
    {
      FindResult result;
      result.t = i->first;
      result.duration = i->second.duration;
      return result;
    }
  }

  return std::nullopt;
}

std::optional<TrackObject::FindResult> TrackObject::FindEvent(const QUuid& id, const EventList& events)
{
  for (EventList::const_iterator i = events.begin(); i != events.end(); ++i)
  {
    if (i->second.id == id)
    {
      FindResult result;
      result.t = i->first;
      result.duration = i->second.duration;
      return result;
    }
  }

  return std::nullopt;
}

bool TrackObject::CanInsertEvent(Time& t, Event& event, const EventList& events, bool allow_modifications /*= true*/)
{
  if (event.duration < Time(1))
    return false;

  EventList::const_iterator i = events.lower_bound(t);
  if (i == events.end())
  {
    // no events at or after t, so check the event immeidately before t
    EventList::const_reverse_iterator ri = events.rbegin();
    if (ri != events.rend())
    {
      Time min_t = ri->first + ri->second.duration;
      if (t < min_t)
      {
        if (!allow_modifications)
          return false;

        Time crop = min_t - t;
        event.duration = event.duration - crop;
        t = min_t;
      }
    }

    if (event.duration < Time(1))
      return false;

    return true;  // success
  }

  if (i->first == Time(0))
    return false;  // cannot insert event before Time 0

  Time max_t = i->first - Time(1);
  if (t > max_t)
    return false;  // cannot insert on top of exisitng event

  Time min_t = t;
  if (i != events.begin())
  {
    --i;
    min_t = i->first + i->second.duration;
  }

  if (max_t < min_t)
    return false;  // cannot insert between 2 consecutive events

  if (t < min_t)
  {
    if (!allow_modifications)
      return false;

    Time crop = min_t - t;
    event.duration = event.duration - crop;
    t = min_t;
  }

  Time max_duration = max_t - t + Time(1);
  if (event.duration > max_duration)
  {
    if (!allow_modifications)
      return false;

    event.duration = max_duration;
  }

  if (event.duration < Time(1))
    return false;

  return true;
}

bool TrackObject::InsertEvent(Time& t, Event& event, EventList& events, bool allow_modifications /*= true*/)
{
  if (!CanInsertEvent(t, event, events, allow_modifications))
    return false;

  events[t] = event;
  return true;
}

bool TrackObject::RemoveEvent(const QUuid& id, EventList& events)
{
  size_t old_size = events.size();

  for (EventList::const_iterator i = events.begin(); i != events.end();)
  {
    if (i->second.id == id)
      events.erase(i++);
    else
      ++i;
  }

  return (events.size() != old_size);
}

bool TrackObject::RemoveEvents(const IdSet& ids, EventList& events)
{
  size_t old_size = events.size();

  for (IdSet::const_iterator i = ids.begin(); i != ids.end(); ++i)
    RemoveEvent(*i, events);

  return (events.size() != old_size);
}

bool TrackObject::MoveEvent(const Time& old_time, const Time& new_time, const Time& max_time, EventList& events, float* scaled /*= nullptr*/)
{
  if (old_time == new_time || new_time < Time(0))
    return false;  // no change or invalid time

  EventList::iterator old_iter = events.find(old_time);
  if (old_iter == events.end())
    return false;  // no such event

  std::optional<FindResult> result = FindEventContaining(new_time, events);
  if (result.has_value() && result.value().t != old_time)
  {
    Time end_time = result.value().t + result.value().duration;
    if (new_time < end_time)
      return false;
  }

  Time max_duration;
  EventList::iterator next_iter = events.lower_bound(new_time);
  if (next_iter == old_iter)
    ++next_iter;
  if (next_iter != events.end())
  {
    if (next_iter->first == new_time)
      return false;  // existing event at this time

    max_duration = next_iter->first - new_time;
  }
  else
    max_duration = max_time - new_time;

  Time new_duration = std::min(max_duration, old_iter->second.duration);
  if (new_duration <= Time(0))
    return false;  // no room

  if (scaled)
  {
    if (old_iter->second.duration.GetMs() == 0)
      *scaled = 1.0f;
    else
      *scaled = static_cast<float>(new_duration.GetMs() / old_iter->second.duration.GetMs());
  }

  old_iter->second.duration = new_duration;
  events[new_time] = old_iter->second;
  events.erase(old_iter);
  return true;
}

bool TrackObject::ResizeEvent(const Time& t, const Time& duration, const Time& max_time, EventList& events, float* scaled /*= nullptr*/)
{
  if (duration <= Time(0))
    return false;  // invalid duration

  EventList::iterator iter = events.find(t);
  if (iter == events.end())
    return false;  // no such event

  Time max_duration;
  EventList::iterator next_iter = iter;
  if (++next_iter != events.end())
  {
    max_duration = next_iter->first - t;
  }
  else
    max_duration = max_time - t;

  Time new_duration = std::min(max_duration, duration);
  if (new_duration <= Time(0))
    return false;  // no room

  if (scaled)
  {
    if (iter->second.duration.GetMs() == 0)
      *scaled = 1.0f;
    else
      *scaled = static_cast<float>(new_duration.GetMs() / iter->second.duration.GetMs());
  }

  iter->second.duration = new_duration;
  return true;
}

bool TrackObject::FillLeft(const QUuid& id, EventList& events)
{
  EventList::iterator event_iter = events.begin();
  for (; event_iter != events.end(); ++event_iter)
  {
    if (event_iter->second.id == id)
      break;
  }

  if (event_iter == events.end())
    return false;  // no such event

  Time start_time;
  if (event_iter != events.begin())
  {
    EventList::iterator prev_iter = event_iter;
    --prev_iter;
    start_time = prev_iter->first + prev_iter->second.duration;
  }

  if (start_time >= event_iter->first)
    return false;  // no room

  event_iter->second.duration += (event_iter->first - start_time);
  events[start_time] = event_iter->second;
  events.erase(event_iter);
  return true;
}

bool TrackObject::FillRight(const QUuid& id, const Time& max_time, EventList& events)
{
  EventList::iterator event_iter = events.begin();
  for (; event_iter != events.end(); ++event_iter)
  {
    if (event_iter->second.id == id)
      break;
  }

  if (event_iter == events.end())
    return false;  // no such event

  Time start_time = event_iter->first;
  Time duration;
  EventList::iterator i = events.upper_bound(start_time);
  if (i == events.end())
    duration = max_time - start_time;
  else
    duration = std::min(max_time, i->first - Time(1)) - start_time;

  if (event_iter->second.duration == duration)
    return false;  // no change

  if (duration < Time(1))
    return false;  // no room

  event_iter->second.duration = duration;
  return true;
}

bool TrackObject::SetRepeat(const Time& t, bool repeat, EventList& events)
{
  EventList::iterator iter = events.find(t);
  if (iter == events.end())
    return false;  // no such event

  iter->second.repeat = repeat;
  return true;
}

bool TrackObject::SetFPS(const Time& t, float fps, EventList& events)
{
  EventList::iterator iter = events.find(t);
  if (iter == events.end())
    return false;  // no such event

  iter->second.fps = fps;
  return true;
}
}  // namespace flow
