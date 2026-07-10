#pragma once
#include "flow_object.h"
#include "flow_time.h"
#include "flow_animation.h"
#include "flow_utils.h"
#include "etc_qt_gui.h"

#include <vector>

namespace flow
{
class EventObject : public Object
{
public:
  typedef std::vector<Animation> AnimationList;

  EventObject();
  Object& operator=(const Object& other) override;
  EventObject& operator=(const EventObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const EventObject& obj) const;

  QColor DefaultColor() const override { return QColor(37, 206, 220); }
  const ObjectKey& GetTarget() const { return target_; }
  void SetTarget(const ObjectKey& target) { target_ = target; }
  static void WriteTarget(const ObjectKey& target, Json& json);
  const AnimationList& GetAnimations() const { return animations_; }
  void SetAnimations(const AnimationList& animations) { animations_ = animations; }
  static void WriteAnimations(const AnimationList& animations, Json& json);
  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  // convenience
  const Animation* FindAnimation(const QUuid& id) const { return FindAnimation(id, const_cast<EventObject*>(this)->animations_); }
  const Animation* FindAnimationForOsc(const QString& osc) const { return FindAnimationForOsc(osc, const_cast<EventObject*>(this)->animations_); }
  void MoveAnimations(const Time& delta) { MoveAnimations(delta, animations_); }
  std::optional<TimeRange> GetTimeRange() const { return GetTimeRange(animations_); }
  void MakeUnique();
  static Animation* FindAnimation(const QUuid& id, AnimationList& animations);
  static Animation* FindAnimationForOsc(const QString& osc, AnimationList& animations);
  static bool RemoveAnimation(const QUuid& id, AnimationList& animations);
  static bool RemoveAnimationByOsc(const QString& osc, AnimationList& animations);
  static bool RenameAnimationOsc(const QString& old_osc, const QString& new_osc, AnimationList& animations);
  static bool RemoveKeyframe(const QUuid& animation_id, const QUuid& keyframe_id, AnimationList& animations);
  static void MoveAnimations(const Time& delta, AnimationList& animations);
  static std::optional<TimeRange> GetTimeRange(const AnimationList& animations);
  static void ScaleAnimations(float percent, AnimationList& animations);

private:
  ObjectKey target_;
  AnimationList animations_;

  static void ReadAnimations(const Json& json, AnimationList& animations, Json* delta = nullptr);
};

struct EventTemplate
{
  EventObject event;
  Time duration = Time::ForSeconds(1);

  bool operator==(const EventTemplate& other) const { return event == other.event && duration == other.duration; }
  bool operator!=(const EventTemplate& other) const { return !operator==(other); }
  void ToJson(Json& json) const;
  void FromJson(const Json& json, Json* delta = nullptr);
};

class EventTemplateList
{
public:
  EventTemplateList() = default;

  bool operator==(const EventTemplateList& other) const { return templates_ == other.templates_; }
  bool operator!=(const EventTemplateList& other) const { return !operator==(other); }
  const EventTemplate* Find(ObjectType type) const;
  bool Add(const EventTemplate& event_template) { return Add(event_template, templates_); }
  bool Remove(ObjectType type);
  void ToJson(Json& json) const;
  void FromJson(const Json& json, Json* delta = nullptr);

private:
  typedef std::unordered_map<ObjectType, EventTemplate, EnumHasher> TemplateList;
  TemplateList templates_;

  static bool Add(const EventTemplate& event_template, TemplateList& templates);
};
}  // namespace flow
