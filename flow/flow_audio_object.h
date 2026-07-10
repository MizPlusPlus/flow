#pragma once
#include "flow_object.h"
#include "flow_audio_clip.h"
#include "flow_time.h"

namespace flow
{
class AudioObject : public Object
{
public:
  AudioObject();
  Object& operator=(const Object& other) override;
  AudioObject& operator=(const AudioObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const AudioObject& obj) const;

  const QByteArray& GetFileData() const { return file_data_; }
  void SetFileData(const QByteArray& file_data) { file_data_ = file_data; }
  static void WriteFileData(const QByteArray& file_data, Json& json);

  const Time& GetDuration() const { return duration_; }
  void SetDuration(const Time& duration) { duration_ = duration; }
  static void WriteDuration(const Time& duration, Json& json);

  const AudioClip& GetClip() const { return clip_; }
  void SetClip(const AudioClip& clip) { clip_ = clip; }
  static void WriteClip(const AudioClip& clip, Json& json);

  int32_t GetLTCChannel() const { return ltc_channel_; }
  void SetLTCChannel(int32_t channel) { ltc_channel_ = channel; }
  static void WriteLTCChannel(int32_t channel, Json& json);

  const TimeList& GetLTC() const { return ltc_; }
  void SetLTC(const TimeList& ltc) { ltc_ = ltc; }
  static void WriteLTC(const TimeList& ltc, Json& json);

  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  // convenience
  bool Load(const QString& path);

private:
  QByteArray file_data_;
  Time duration_;
  AudioClip clip_;
  int32_t ltc_channel_ = -1;
  TimeList ltc_;
};
}  // namespace flow
