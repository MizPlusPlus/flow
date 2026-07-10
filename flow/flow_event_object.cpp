#include "flow_event_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
EventObject::EventObject()
  : Object(ObjectType::kEvent)
{
}

Object& EventObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kEvent))
    (*this) = static_cast<const EventObject&>(other);

  return (*this);
}

EventObject& EventObject::operator=(const EventObject& other)
{
  Object::operator=(other);
  target_ = other.target_;
  animations_ = other.animations_;
  return (*this);
}

bool EventObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kEvent))
    return false;

  return ((*this) == static_cast<const EventObject&>(other));
}

bool EventObject::operator==(const EventObject& other) const
{
  return (Object::operator==(other) && target_ == other.target_ && animations_ == other.animations_);
}

void EventObject::WriteTarget(const ObjectKey& target, Json& json)
{
  json.WriteObjectKey(QLatin1String("target"), target);
}

void EventObject::WriteAnimations(const AnimationList& animations, Json& json)
{
  QJsonArray json_array;
  for (AnimationList::const_iterator i = animations.begin(); i != animations.end(); ++i)
  {
    Json json_animation;
    i->ToJson(json_animation);
    json_array << json_animation.objConst();
  }

  json.WriteValue(QLatin1String("animations"), json_array);
}

void EventObject::ReadAnimations(const Json& json, AnimationList& animations, Json* delta /*= nullptr*/)
{
  QJsonValue json_array_value;
  if (!json.ReadValue(QLatin1String("animations"), json_array_value))
    return;

  AnimationList new_animations;
  QJsonArray json_array = json_array_value.toArray();
  new_animations.resize(static_cast<size_t>(qMax(0, json_array.size())));
  for (int i = 0; i < json_array.size(); ++i)
    new_animations[i].FromJson(json_array[i].toObject());

  if (animations == new_animations)
    return;

  if (delta)
    WriteAnimations(animations, *delta);

  animations = new_animations;
}

void EventObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteTarget(target_, json);
  WriteAnimations(animations_, json);
}

void EventObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadObjectKey(QLatin1String("target"), target_, delta);
  ReadAnimations(json, animations_, delta);
}

Animation* EventObject::FindAnimation(const QUuid& id, AnimationList& animations)
{
  // NOTE: maybe replace linear search with lookup table
  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
  {
    if (i->GetId() == id)
      return &(*i);
  }

  return nullptr;
}

Animation* EventObject::FindAnimationForOsc(const QString& osc, AnimationList& animations)
{
  // NOTE: maybe replace linear search with lookup table
  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
  {
    if (i->GetOsc() == osc)
      return &(*i);
  }

  return nullptr;
}

bool EventObject::RemoveAnimation(const QUuid& id, AnimationList& animations)
{
  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
  {
    if (i->GetId() == id)
    {
      animations.erase(i);
      return true;
    }
  }

  return false;
}

bool EventObject::RemoveAnimationByOsc(const QString& osc, AnimationList& animations)
{
  size_t old_size = animations.size();

  for (AnimationList::iterator i = animations.begin(); i != animations.end();)
  {
    if (i->GetOsc() == osc)
      i = animations.erase(i);
    else
      ++i;
  }

  return (animations.size() != old_size);
}

bool EventObject::RenameAnimationOsc(const QString& old_osc, const QString& new_osc, AnimationList& animations)
{
  if (old_osc == new_osc)
    return false;

  bool changed = false;

  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
  {
    if (i->GetOsc() != old_osc)
      continue;

    i->SetOsc(new_osc);
    changed = true;
  }

  return changed;
}

bool EventObject::RemoveKeyframe(const QUuid& animation_id, const QUuid& keyframe_id, AnimationList& animations)
{
  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
  {
    if (i->GetId() == animation_id)
    {
      Animation::KeyframeList keyframes = i->GetKeyframes();
      if (Animation::RemoveKeyframe(keyframe_id, keyframes))
      {
        i->SetKeyframes(keyframes);
        return true;
      }

      break;
    }
  }

  return false;
}

void EventObject::MoveAnimations(const Time& delta, AnimationList& animations)
{
  if (delta == Time(0))
    return;

  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
    i->MoveKeyframes(delta);
}

std::optional<TimeRange> EventObject::GetTimeRange(const AnimationList& animations)
{
  std::optional<TimeRange> range;

  for (AnimationList::const_iterator i = animations.begin(); i != animations.end(); ++i)
  {
    std::optional<TimeRange> animation_range = i->GetTimeRange();
    if (!animation_range.has_value())
      continue;

    if (range.has_value())
    {
      range.value().begin = std::min(range.value().begin, animation_range->begin);
      range.value().end = std::max(range.value().end, animation_range->end);
    }
    else
      range = animation_range.value();
  }

  return range;
}

void EventObject::ScaleAnimations(float percent, AnimationList& animations)
{
  if (percent < 0)
    return;

  for (AnimationList::iterator i = animations.begin(); i != animations.end(); ++i)
    i->ScaleKeyframes(percent);
}

void EventObject::MakeUnique()
{
  id_ = QUuid::createUuid();

  for (AnimationList::iterator i = animations_.begin(); i != animations_.end(); ++i)
    i->MakeUnique();
}

void EventTemplate::ToJson(Json& json) const
{
  Json json_event;
  event.ToJson(json_event);
  json.WriteJson(QLatin1String("event"), json_event);
  json.WriteTime(QLatin1String("duration"), duration);
}

void EventTemplate::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Json json_event;
  if (json.ReadJson(QLatin1String("event"), json_event))
  {
    EventObject new_event;
    new_event.FromJson(json_event);
    if (event != new_event)
    {
      if (delta)
      {
        json_event = Json();
        event.ToJson(json_event);
        delta->WriteJson(QLatin1String("event"), json_event);
      }

      event = new_event;
    }
  }

  json.ReadTime(QLatin1String("duration"), duration, delta);
}

const EventTemplate* EventTemplateList::Find(ObjectType type) const
{
  TemplateList::const_iterator i = templates_.find(type);
  if (i == templates_.end())
    return nullptr;

  return &(i->second);
}

bool EventTemplateList::Add(const EventTemplate& event_template, TemplateList& templates)
{
  if (!IsTargetObject(event_template.event.GetTarget().GetType()))
    return false;

  templates[event_template.event.GetTarget().GetType()] = event_template;
  return true;
}

bool EventTemplateList::Remove(ObjectType type)
{
  TemplateList::iterator i = templates_.find(type);
  if (i == templates_.end())
    return false;

  templates_.erase(i);
  return true;
}
void EventTemplateList::ToJson(Json& json) const
{
  QJsonArray json_array;
  for (TemplateList::const_iterator i = templates_.begin(); i != templates_.end(); ++i)
  {
    Json json_template;
    i->second.ToJson(json_template);
    json_array << json_template.objConst();
  }

  json.WriteValue(QLatin1String("list"), json_array);
}

void EventTemplateList::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  QJsonValue json_value;
  if (!json.ReadValue(QLatin1String("list"), json_value))
    return;

  TemplateList new_templates;
  QJsonArray json_array = json_value.toArray();
  for (qsizetype i = 0; i < json_array.size(); ++i)
  {
    EventTemplate event_template;
    event_template.FromJson(json_array[i].toObject());
    Add(event_template, new_templates);
  }

  if (templates_ == new_templates)
    return;

  if (delta)
    ToJson(*delta);

  templates_ = new_templates;
}
}  // namespace flow
