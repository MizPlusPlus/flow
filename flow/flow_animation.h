#pragma once
#include "flow_time.h"
#include "flow_keyframe.h"

#include <optional>
#include <map>

namespace flow
{
class Json;

class Animation
{
public:
  struct FindResult
  {
    Time t;
    Keyframe* keyframe = nullptr;
  };

  struct FindResultConst
  {
    Time t;
    const Keyframe* keyframe = nullptr;

    FindResultConst() = default;

    FindResultConst(const FindResult& result)
      : t(result.t)
      , keyframe(result.keyframe)
    {
    }
  };

  typedef std::map<Time, Keyframe> KeyframeList;

  explicit Animation(const KeyframeList& keyframes = KeyframeList());
  bool operator==(const Animation& other) const;
  bool operator!=(const Animation& other) const { return !operator==(other); }

  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  const QString& GetOsc() const { return osc_; }
  void SetOsc(const QString& osc) { osc_ = osc; }
  const KeyframeList& GetKeyframes() const { return keyframes_; }
  void SetKeyframes(const KeyframeList& keyframes) { keyframes_ = keyframes; }
  void InsertKeyframe(const Time& t, const Keyframe& keyframe);
  bool MoveKeyframe(const Time& old_time, const Time& new_time) { return MoveKeyframe(old_time, new_time, keyframes_); }
  void ScaleKeyframes(float percent) { ScaleKeyframes(percent, keyframes_); }
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

  // convenience
  FindResult FindKeyframe(const QUuid& id) { return FindKeyframe(id, keyframes_); }
  FindResultConst FindKeyframeConst(const QUuid& id) const { return FindKeyframe(id, const_cast<Animation*>(this)->keyframes_); }
  void MoveKeyframes(const Time& delta) { MoveKeyframes(delta, keyframes_); }
  std::optional<TimeRange> GetTimeRange() const { return GetTimeRange(keyframes_); }
  void MakeUnique();
  static FindResult FindKeyframe(const QUuid& id, KeyframeList& keyframes);
  static bool RemoveKeyframe(const QUuid& id, KeyframeList& keyframes);
  static void MoveKeyframes(const Time& delta, KeyframeList& keyframes);
  static bool MoveKeyframe(const Time& old_time, const Time& new_time, KeyframeList& keyframes);
  static std::optional<TimeRange> GetTimeRange(const KeyframeList& keyframes);
  static void ScaleKeyframes(float percent, KeyframeList& keyframes);

private:
  QUuid id_ = QUuid::createUuid();
  QString osc_;
  KeyframeList keyframes_;
};
}  // namespace flow
