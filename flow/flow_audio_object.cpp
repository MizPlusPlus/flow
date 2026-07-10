#include "flow_audio_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
AudioObject::AudioObject()
  : Object(ObjectType::kAudio)
{
  id_ = QUuid();
}

Object& AudioObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kAudio))
    (*this) = static_cast<const AudioObject&>(other);

  return (*this);
}

AudioObject& AudioObject::operator=(const AudioObject& other)
{
  Object::operator=(other);
  file_data_ = other.file_data_;
  duration_ = other.duration_;
  clip_ = other.clip_;
  ltc_channel_ = other.ltc_channel_;
  ltc_ = other.ltc_;
  return (*this);
}

bool AudioObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kAudio))
    return false;

  return ((*this) == static_cast<const AudioObject&>(other));
}

bool AudioObject::operator==(const AudioObject& other) const
{
  return (Object::operator==(other) && duration_ == other.duration_ && clip_ == other.clip_ && ltc_channel_ == other.ltc_channel_ && ltc_ == other.ltc_ && file_data_ == other.file_data_);
}

void AudioObject::WriteFileData(const QByteArray& file_data, Json& json)
{
  json.WriteByteArray(QLatin1String("file_data"), file_data);
}

void AudioObject::WriteDuration(const Time& duration, Json& json)
{
  json.WriteTime(QLatin1String("duration"), duration);
}

void AudioObject::WriteClip(const AudioClip& clip, Json& json)
{
  json.WriteAudioClip(QLatin1String("clip"), clip);
}

void AudioObject::WriteLTCChannel(int32_t channel, Json& json)
{
  json.WriteInt32(QLatin1String("ltc_channel"), channel);
}

void AudioObject::WriteLTC(const TimeList& ltc, Json& json)
{
  json.WriteTimeList(QLatin1String("ltc"), ltc);
}

void AudioObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteFileData(file_data_, json);
  WriteDuration(duration_, json);
  WriteClip(clip_, json);
  WriteLTCChannel(ltc_channel_, json);
  WriteLTC(ltc_, json);
}

void AudioObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadByteArray(QLatin1String("file_data"), file_data_, delta);
  json.ReadTime(QLatin1String("duration"), duration_, delta);
  json.ReadAudioClip(QLatin1String("clip"), clip_, delta);
  json.ReadInt32(QLatin1String("ltc_channel"), ltc_channel_, delta);
  json.ReadTimeList(QLatin1String("ltc"), ltc_, delta);
}

bool AudioObject::Load(const QString& path)
{
  file_data_.clear();

  QFile file(path);
  if (file.open(QFile::ReadOnly))
    file_data_ = file.readAll();

  SetName(path);
  return !file_data_.isEmpty();
}
}  // namespace flow
