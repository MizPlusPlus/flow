#pragma once
#include "flow_object.h"
#include "flow_time.h"
#include "flow_endpoint.h"
#include "flow_utils.h"

#include <optional>
#include <unordered_map>
#include <array>
#include <bitset>

namespace flow
{
struct EngineData
{
  Time playhead;
  bool paused = true;
  bool finished = true;  // playhead at end of sequence, and did not loop (may be paused or unpaused)
  BusyStatus status = BusyStatus::kNone;

  bool operator==(const EngineData& other) const { return playhead == other.playhead && paused == other.paused && finished == other.finished && status == other.status; }
  bool operator!=(const EngineData& other) const { return !operator==(other); }
};

typedef std::unordered_map<QUuid, EngineData, QUuidHasher> EngineDataList;

struct EndpointData
{
  EndpointStatusList udp;
  EndpointStatusList tcp;

  bool operator==(const EndpointData& other) const { return udp == other.udp && tcp == other.tcp; }
  bool operator!=(const EndpointData& other) const { return !operator==(other); }

  void Update(EndpointData& other)
  {
    UpdateEndpointStatusLists(other.udp, udp);
    UpdateEndpointStatusLists(other.tcp, tcp);
  }
};

struct ButtonAction
{
  PlaybackAction press = PlaybackAction::kInvalid;
  PlaybackAction release = PlaybackAction::kInvalid;

  bool operator==(const ButtonAction& other) const { return press == other.press && release == other.release; }
  bool operator!=(const ButtonAction& other) const { return !operator==(other); }
};

struct Playback
{
  Playback();

  std::array<ButtonAction, static_cast<size_t>(ModifierKey::kCount)> actions;
  std::bitset<static_cast<size_t>(PlaybackBehavior::kCount)> behaviors;

  bool operator==(const Playback& other) const { return actions == other.actions && behaviors == other.behaviors; }
  bool operator!=(const Playback& other) const { return !operator==(other); }

  PlaybackAction ActionForButton(bool press, ModifierKey modifier) const;
  void ToJson(Json& json) const;
  void FromJson(const Json& json);
};

class EngineObject : public Object
{
public:
  EngineObject(ObjectType type);
  Object& operator=(const Object& other) override;
  EngineObject& operator=(const EngineObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const EngineObject& obj) const;

  QColor DefaultColor() const override { return Qt::transparent; }

  const EngineData& GetData() const { return data_; }
  void SetData(const EngineData& data) { data_ = data; }

  const EndpointData& GetEndpointData() const { return endpoint_data_; }
  void SetEndpointData(const EndpointData& endpoint_data) { endpoint_data_ = endpoint_data; }

  const Time& GetPlayhead() const { return data_.playhead; }
  void SetPlayhead(const Time& playhead) { data_.playhead = playhead; }
  static void WritePlayhead(const Time& playhead, Json& json);

  bool GetPaused() const { return data_.paused; }
  void SetPaused(bool paused) { data_.paused = paused; }
  static void WritePaused(bool paused, Json& json);

  bool GetLoop() const { return loop_; }
  void SetLoop(bool loop) { loop_ = loop; }
  static void WriteLoop(bool loop, Json& json);

  bool GetFinished() const { return data_.finished; }
  void SetFinished(bool finished) { data_.finished = finished; }
  static void WriteFinished(bool finished, Json& json);

  float GetFPS() const { return fps_; }
  float GetTimeScaleForFPS() const { return fps_ / 30.0f; }
  void SetFPS(float fps) { fps_ = fps; }
  static void WriteFPS(float fps, Json& json);

  BusyStatus GetStatus() const { return data_.status; }
  void SetStatus(BusyStatus status) { data_.status = status; }
  static void WriteStatus(BusyStatus status, Json& json);

  const QUuid& GetSequence() const { return sequence_; }
  void SetSequence(const QUuid& sequence) { sequence_ = sequence; }
  static void WriteSequence(const QUuid& id, Json& json);

  const Playback& GetPlayback() const { return playback_; }
  void SetPlayback(const Playback& playback) { playback_ = playback; }
  static void WritePlayback(const Playback& playbak, Json& json);

  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override { FromJsonPrivate(json, /*engine_db*/ false, delta); }
  void EngineFromJson(const Json& json, Json* delta = nullptr) { FromJsonPrivate(json, /*engine_db*/ true, delta); }

private:
  bool loop_ = true;
  float fps_ = 30;
  QUuid sequence_;
  Playback playback_;

  EngineData data_;
  EndpointData endpoint_data_;

  void FromJsonPrivate(const Json& json, bool engine_db, Json* delta = nullptr);
  static void ReadPlayback(const Json& json, Playback& playback, Json* delta = nullptr);
};
}  // namespace flow
