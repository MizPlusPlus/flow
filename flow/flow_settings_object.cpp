#include "flow_settings_object.h"
#include "flow_utils.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
SettingsObject::SettingsObject()
  : Object(ObjectType::kSettings)
{
  id_ = QUuid();
  SetUdpEndpoints(EndpointsFromString(QLatin1String("127.0.0.1:9000")));
}

Object& SettingsObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kSettings))
    (*this) = static_cast<const SettingsObject&>(other);

  return (*this);
}

SettingsObject& SettingsObject::operator=(const SettingsObject& other)
{
  Object::operator=(other);
  time_format_ = other.time_format_;
  timeline_scale_ = other.timeline_scale_;
  udp_endpoints_ = other.udp_endpoints_;
  tcp_endpoints_ = other.tcp_endpoints_;
  tcp_keep_alive_ = other.tcp_keep_alive_;
  tcp_keep_alive_osc_ = other.tcp_keep_alive_osc_;
  tcp_keep_alive_secs_ = other.tcp_keep_alive_secs_;
  log_debug_ = other.log_debug_;
  audio_device_ = other.audio_device_;
  mute_audio_ = other.mute_audio_;
  mute_network_ = other.mute_network_;
  audio_time_ = other.audio_time_;
  fps_ = other.fps_;
  snap_ = other.snap_;
  snap_on_ = other.snap_on_;
  templates_ = other.templates_;
  return (*this);
}

bool SettingsObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kSettings))
    return false;

  return ((*this) == static_cast<const SettingsObject&>(other));
}

bool SettingsObject::operator==(const SettingsObject& other) const
{
  return (Object::operator==(other) && time_format_ == other.time_format_ && qFuzzyCompare(timeline_scale_, other.timeline_scale_) && log_debug_ == other.log_debug_ &&
          udp_endpoints_ == other.udp_endpoints_ && tcp_endpoints_ == other.tcp_endpoints_ && tcp_keep_alive_ == other.tcp_keep_alive_ && tcp_keep_alive_osc_ == other.tcp_keep_alive_osc_ &&
          tcp_keep_alive_secs_ == other.tcp_keep_alive_secs_ && audio_device_ == other.audio_device_ && mute_audio_ == other.mute_audio_ && mute_network_ == other.mute_network_ &&
          audio_time_ == other.audio_time_ && qFuzzyCompare(fps_, other.fps_) && snap_ == other.snap_ && snap_on_ == other.snap_on_ && templates_ == other.templates_);
}

void SettingsObject::WriteTimeFormat(Time::Format time_format, Json& json)
{
  json.WriteEnum(QLatin1String("time_format"), time_format);
}

double SettingsObject::ClampTimelineScale(const double& timeline_scale)
{
  return std::clamp(timeline_scale, 0.02, 3.0);
}

void SettingsObject::SetTimelineScale(const double& timeline_scale)
{
  timeline_scale_ = ClampTimelineScale(timeline_scale);
}

void SettingsObject::WriteTimelineScale(const double& timeline_scale, Json& json)
{
  json.WriteDouble(QLatin1String("timeline_scale"), timeline_scale);
}

void SettingsObject::WriteUdpEndpoints(const EndpointList& endpoints, Json& json)
{
  WriteEndpoints(QLatin1String("udp_endpoints"), endpoints, json);
}

bool SettingsObject::ReadUdpEndpoints(const Json& json, EndpointList& endpoints)
{
  return ReadEndpoints(QLatin1String("udp_endpoints"), json, endpoints);
}

void SettingsObject::WriteTcpEndpoints(const EndpointList& endpoints, Json& json)
{
  WriteEndpoints(QLatin1String("tcp_endpoints"), endpoints, json);
}

bool SettingsObject::ReadTcpEndpoints(const Json& json, EndpointList& endpoints)
{
  return ReadEndpoints(QLatin1String("tcp_endpoints"), json, endpoints);
}

void SettingsObject::WriteEndpoints(const QString& name, const EndpointList& endpoints, Json& json)
{
  QJsonArray json_array;
  for (EndpointList::const_iterator i = endpoints.begin(); i != endpoints.end(); ++i)
  {
    const Endpoint& endpoint = *i;
    Json json_endpoint;
    json_endpoint.WriteString(QLatin1String("addr"), endpoint.addr);
    json_endpoint.WriteUInt16(QLatin1String("port"), endpoint.port);
    json_array << json_endpoint.objConst();
  }

  json.WriteValue(name, json_array);
}

bool SettingsObject::ReadEndpoints(const QString& name, const Json& json, EndpointList& endpoints)
{
  QJsonValue json_value;
  if (!json.ReadValue(name, json_value))
    return false;

  endpoints.clear();

  QJsonArray json_array = json_value.toArray();
  if (json_array.size() > 0)
    endpoints.reserve(static_cast<size_t>(json_array.size()));
  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_endpoint(json_array[i].toObject());
    Endpoint endpoint;
    json_endpoint.ReadString(QLatin1String("addr"), endpoint.addr);
    json_endpoint.ReadUInt16(QLatin1String("port"), endpoint.port);
    endpoints.push_back(endpoint);
  }

  return true;
}

void SettingsObject::WriteTcpKeepAlive(bool tcp_keep_alive, Json& json)
{
  json.WriteBool(QLatin1String("tcp_keep_alive"), tcp_keep_alive);
}

void SettingsObject::WriteTcpKeepAliveOsc(const QString& tcp_keep_alive_osc, Json& json)
{
  json.WriteString(QLatin1String("tcp_keep_alive_osc"), tcp_keep_alive_osc);
}

void SettingsObject::WriteTcpKeepAliveSeconds(int32_t tcp_keep_alive_secs, Json& json)
{
  json.WriteInt32(QLatin1String("tcp_keep_alive_secs"), tcp_keep_alive_secs);
}

void SettingsObject::WriteLogDebug(bool log_debug, Json& json)
{
  json.WriteBool(QLatin1String("log_debug"), log_debug);
}

void SettingsObject::WriteAudioDevice(const QString& audio_device, Json& json)
{
  json.WriteString(QLatin1String("audio"), audio_device);
}

void SettingsObject::WriteMuteAudio(bool mute_audio, Json& json)
{
  json.WriteBool(QLatin1String("mute_audio"), mute_audio);
}

void SettingsObject::WriteMuteNetwork(bool mute_network, Json& json)
{
  json.WriteBool(QLatin1String("mute_network"), mute_network);
}

void SettingsObject::WriteAudioTime(const Time& audio_time, Json& json)
{
  json.WriteTime(QLatin1String("audio_time"), audio_time);
}

void SettingsObject::WriteFPS(float fps, Json& json)
{
  json.WriteFloat(QLatin1String("fps"), fps);
}

void SettingsObject::WriteSnap(const Time& snap, Json& json)
{
  json.WriteTime(QLatin1String("snap"), snap);
}

void SettingsObject::WriteSnapOn(bool on, Json& json)
{
  json.WriteBool(QLatin1String("snap_on"), on);
}

void SettingsObject::WriteTemplates(const EventTemplateList& templates, Json& json)
{
  Json json_templates;
  templates.ToJson(json_templates);
  json.WriteJson(QLatin1String("templates"), json_templates);
}

bool SettingsObject::ReadTemplates(const Json& json, EventTemplateList& templates)
{
  Json json_templates;
  if (!json.ReadJson(QLatin1String("templates"), json_templates))
    return false;

  templates.FromJson(json_templates);
  return true;
}

void SettingsObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteTimeFormat(time_format_, json);
  WriteTimelineScale(timeline_scale_, json);
  WriteUdpEndpoints(udp_endpoints_, json);
  WriteTcpEndpoints(tcp_endpoints_, json);
  WriteTcpKeepAlive(tcp_keep_alive_, json);
  WriteTcpKeepAliveOsc(tcp_keep_alive_osc_, json);
  WriteTcpKeepAliveSeconds(tcp_keep_alive_secs_, json);
  WriteLogDebug(log_debug_, json);
  WriteAudioDevice(audio_device_, json);
  WriteMuteAudio(mute_audio_, json);
  WriteMuteNetwork(mute_network_, json);
  WriteAudioTime(audio_time_, json);
  WriteFPS(fps_, json);
  WriteSnap(snap_, json);
  WriteSnapOn(snap_on_, json);
  WriteTemplates(templates_, json);
}

void SettingsObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadEnum(QLatin1String("time_format"), Time::Format::kCount, Time::Format::kInvalid, time_format_, delta);
  json.ReadDouble(QLatin1String("timeline_scale"), timeline_scale_, delta);
  json.ReadBool(QLatin1String("log_debug"), log_debug_, delta);
  json.ReadString(QLatin1String("audio"), audio_device_, delta);
  json.ReadBool(QLatin1String("mute_audio"), mute_audio_, delta);
  json.ReadBool(QLatin1String("mute_network"), mute_network_, delta);
  json.ReadTime(QLatin1String("audio_time"), audio_time_, delta);
  json.ReadFloat(QLatin1String("fps"), fps_, delta);
  json.ReadTime(QLatin1String("snap"), snap_, delta);
  json.ReadBool(QLatin1String("snap_on"), snap_on_, delta);

  EndpointList endpoints;
  if (ReadUdpEndpoints(json, endpoints) && udp_endpoints_ != endpoints)
  {
    if (delta)
      WriteUdpEndpoints(udp_endpoints_, *delta);

    udp_endpoints_ = endpoints;
  }

  if (ReadTcpEndpoints(json, endpoints) && tcp_endpoints_ != endpoints)
  {
    if (delta)
      WriteTcpEndpoints(tcp_endpoints_, *delta);

    tcp_endpoints_ = endpoints;
  }

  json.ReadBool(QLatin1String("tcp_keep_alive"), tcp_keep_alive_, delta);
  json.ReadString(QLatin1String("tcp_keep_alive_osc"), tcp_keep_alive_osc_, delta);
  json.ReadInt32(QLatin1String("tcp_keep_alive_secs"), tcp_keep_alive_secs_, delta);

  EventTemplateList templates;
  if (ReadTemplates(json, templates) && templates_ != templates)
  {
    if (delta)
      WriteTemplates(templates_, *delta);

    templates_ = templates;
  }
}

void SettingsObject::ToDefaults(QSettings& defaults) const
{
  Json json_templates;
  templates_.ToJson(json_templates);
  QByteArray templates_data;
  json_templates.ToByteArray(QJsonDocument::Compact, templates_data);

  defaults.beginGroup(GetObjectTypeName(ObjectType::kSettings));
  defaults.setValue(QLatin1String("time_format"), static_cast<int>(time_format_));
  defaults.setValue(QLatin1String("timeline_scale"), timeline_scale_);
  defaults.setValue(QLatin1String("log_debug"), log_debug_);
  defaults.setValue(QLatin1String("audio"), audio_device_);
  defaults.setValue(QLatin1String("mute_audio"), mute_audio_);
  defaults.setValue(QLatin1String("mute_network"), mute_network_);
  defaults.setValue(QLatin1String("fps"), fps_);
  defaults.setValue(QLatin1String("snap"), snap_.GetMs());
  defaults.setValue(QLatin1String("snap_on"), snap_on_);
  defaults.setValue(QLatin1String("templates"), templates_data);
  defaults.endGroup();
}

void SettingsObject::FromDefaults(QSettings& defaults)
{
  defaults.beginGroup(GetObjectTypeName(ObjectType::kSettings));

  if (defaults.contains(QLatin1String("time_format")))
  {
    int time_format = defaults.value(QLatin1String("time_format")).toInt();
    SetTimeFormat(static_cast<Time::Format>(qBound(0, time_format, static_cast<int>(Time::Format::kCount) - 1)));
  }

  if (defaults.contains(QLatin1String("timeline_scale")))
    SetTimelineScale(defaults.value(QLatin1String("timeline_scale")).toDouble());

  if (defaults.contains(QLatin1String("log_debug")))
    SetLogDebug(defaults.value(QLatin1String("log_debug")).toBool());

  if (defaults.contains(QLatin1String("audio")))
    SetAudioDevice(defaults.value(QLatin1String("audio")).toString());

  if (defaults.contains(QLatin1String("mute_audio")))
    SetMuteAudio(defaults.value(QLatin1String("mute_audio")).toBool());

  if (defaults.contains(QLatin1String("mute_network")))
    SetMuteNetwork(defaults.value(QLatin1String("mute_network")).toBool());

  if (defaults.contains(QLatin1String("fps")))
    SetFPS(defaults.value(QLatin1String("fps")).toFloat());

  if (defaults.contains(QLatin1String("snap")))
    SetSnap(Time(defaults.value(QLatin1String("snap")).toDouble()));

  if (defaults.contains(QLatin1String("snap_on")))
    SetSnapOn(defaults.value(QLatin1String("snap_on")).toBool());

  if (defaults.contains(QLatin1String("templates")))
  {
    Json json_templates;
    json_templates.FromByteArray(defaults.value("templates").toByteArray());
    EventTemplateList templates;
    templates.FromJson(json_templates);
    SetTemplates(templates);
  }

  defaults.endGroup();
}
}  // namespace flow
