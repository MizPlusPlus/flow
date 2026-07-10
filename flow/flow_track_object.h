#pragma once
#include "flow_object.h"
#include "flow_utils.h"
#include "flow_time.h"

#include <optional>

namespace flow
{
class EventObject;

class TrackObject : public Object
{
public:
  struct Event
  {
    QUuid id;
    Time duration;
    bool repeat = false;
    float fps = 30.0f;

    bool operator==(const Event& other) const { return id == other.id && duration == other.duration && repeat == other.repeat && qFuzzyCompare(fps, other.fps); }
    bool operator!=(const Event& other) const { return !operator==(other); }
  };

  struct FindResult
  {
    Time t;
    Time duration;
    bool repeat = false;
    float fps = 30.0f;
  };

  typedef std::map<Time, Event> EventList;

  TrackObject();
  Object& operator=(const Object& other) override;
  TrackObject& operator=(const TrackObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const TrackObject& obj) const;

  QColor DefaultColor() const override { return QColor(37, 206, 220); }
  bool GetExpanded() const { return expanded_; }
  void SetExpanded(bool expanded) { expanded_ = expanded; }
  static void WriteExpanded(bool expanded, Json& json);
  const EventList& GetEventList() const { return events_; }
  void SetEventList(const EventList& events) { events_ = events; }
  bool CanInsertEvent(Time& t, Event& event, bool allow_modifications = true) const { return CanInsertEvent(t, event, events_, allow_modifications); }
  bool InsertEvent(Time& t, Event& event, bool allow_modifications = true) { return InsertEvent(t, event, events_, allow_modifications); }
  bool RemoveEvent(const QUuid& id) { return RemoveEvent(id, events_); }
  bool RemoveEvents(const IdSet& ids) { return RemoveEvents(ids, events_); }
  bool SetRepeat(const Time& t, bool repeat) { return SetRepeat(t, repeat, events_); }
  bool SetFPS(const Time& t, float fps) { return SetFPS(t, fps, events_); }
  static void WriteEventList(const EventList& events, Json& json);
  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  // convenience
  const Event* GetEvent(const Time& t) const;
  std::optional<FindResult> FindEventContaining(const Time& t) const { return FindEventContaining(t, events_); }
  std::optional<FindResult> FindEvent(const QUuid& id) const { return FindEvent(id, events_); }

  static std::optional<FindResult> FindEventContaining(const Time& t, const EventList& events);
  static bool CanInsertEvent(Time& t, Event& event, const EventList& events, bool allow_modifications = true);
  static bool InsertEvent(Time& t, Event& event, EventList& events, bool allow_modifications = true);
  static bool RemoveEvent(const QUuid& id, EventList& events);
  static bool RemoveEvents(const IdSet& ids, EventList& events);
  static bool MoveEvent(const Time& old_time, const Time& new_time, const Time& max_time, EventList& events, float* scaled = nullptr);
  static bool ResizeEvent(const Time& t, const Time& duration, const Time& max_time, EventList& events, float* scaled = nullptr);
  static bool FillLeft(const QUuid& id, EventList& events);
  static bool FillRight(const QUuid& id, const Time& max_time, EventList& events);
  static std::optional<FindResult> FindEvent(const QUuid& id, const EventList& events);
  static bool SetRepeat(const Time& t, bool repeat, EventList& events);
  static bool SetFPS(const Time& t, float fps, EventList& events);

private:
  bool expanded_ = false;
  EventList events_;
};
}  // namespace flow
