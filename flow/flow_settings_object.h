#pragma once
#include "flow_object.h"
#include "flow_endpoint.h"
#include "flow_event_object.h"
#include "flow_time.h"

namespace flow
{
class SettingsObject : public Object
{
public:
  SettingsObject();
  Object& operator=(const Object& other) override;
  SettingsObject& operator=(const SettingsObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const SettingsObject& obj) const;

  Time::Format GetTimeFormat() const { return time_format_; }
  void SetTimeFormat(Time::Format time_format) { time_format_ = time_format; }
  static void WriteTimeFormat(Time::Format time_format, Json& json);

  const double& GetTimelineScale() const { return timeline_scale_; }
  void SetTimelineScale(const double& timeline_scale);
  static void WriteTimelineScale(const double& timeline_scale, Json& json);

  const EndpointList& GetUdpEndpoints() const { return udp_endpoints_; }
  void SetUdpEndpoints(const EndpointList& endpoints) { udp_endpoints_ = endpoints; }
  static void WriteUdpEndpoints(const EndpointList& endpoints, Json& json);
  static bool ReadUdpEndpoints(const Json& json, EndpointList& endpoints);

  const EndpointList& GetTcpEndpoints() const { return tcp_endpoints_; }
  void SetTcpEndpoints(const EndpointList& endpoints) { tcp_endpoints_ = endpoints; }
  static void WriteTcpEndpoints(const EndpointList& endpoints, Json& json);
  static bool ReadTcpEndpoints(const Json& json, EndpointList& endpoints);

  bool GetLogDebug() const { return log_debug_; }
  void SetLogDebug(bool log_debug) { log_debug_ = log_debug; }
  static void WriteLogDebug(bool log_debug, Json& json);

  const QString& GetAudioDevice() const { return audio_device_; }
  void SetAudioDevice(const QString& audio_device) { audio_device_ = audio_device; }
  static void WriteAudioDevice(const QString& audio_device, Json& json);

  bool GetMuteAudio() const { return mute_audio_; }
  void SetMuteAudio(bool b) { mute_audio_ = b; }
  static void WriteMuteAudio(bool mute_audio, Json& json);

  bool GetMuteNetwork() const { return mute_network_; }
  void SetMuteNetwork(bool b) { mute_network_ = b; }
  static void WriteMuteNetwork(bool mute_network, Json& json);

  const Time& GetAudioTime() const { return audio_time_; }
  void SetAudioTime(const Time& audio_time) { audio_time_ = audio_time; }
  static void WriteAudioTime(const Time& audio_time, Json& json);

  bool GetTcpKeepAlive() const { return tcp_keep_alive_; }
  void SetTcpKeepAlive(bool b) { tcp_keep_alive_ = b; }
  static void WriteTcpKeepAlive(bool tcp_keep_alive, Json& json);

  const QString& GetTcpKeepAliveOsc() const { return tcp_keep_alive_osc_; }
  void SetTcpKeepAliveOsc(const QString& osc) { tcp_keep_alive_osc_ = osc; }
  static void WriteTcpKeepAliveOsc(const QString& tcp_keep_alive_osc, Json& json);

  int32_t GetTcpKeepAliveSeconds() const { return tcp_keep_alive_secs_; }
  void SetTcpKeepAliveSeconds(int32_t secs) { tcp_keep_alive_secs_ = secs; }
  static void WriteTcpKeepAliveSeconds(int32_t tcp_keep_alive_secs, Json& json);

  float GetFPS() const { return fps_; }
  void SetFPS(float fps) { fps_ = fps; }
  static void WriteFPS(float fps, Json& json);

  const Time& GetSnap() const { return snap_; }
  void SetSnap(const Time& snap) { snap_ = snap; }
  static void WriteSnap(const Time& snap, Json& json);

  bool GetSnapOn() const { return snap_on_; }
  void SetSnapOn(bool on) { snap_on_ = on; }
  static void WriteSnapOn(bool on, Json& json);

  const EventTemplateList& GetTemplates() const { return templates_; }
  void SetTemplates(const EventTemplateList& templates) { templates_ = templates; }
  static void WriteTemplates(const EventTemplateList& templates, Json& json);
  static bool ReadTemplates(const Json& json, EventTemplateList& templates);

  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  void ToDefaults(QSettings& defaults) const override;
  void FromDefaults(QSettings& defaults) override;

  static double ClampTimelineScale(const double& timeline_scale);

private:
  Time::Format time_format_ = Time::Format::kDefault;
  double timeline_scale_ = 1.0;
  EndpointList udp_endpoints_;
  EndpointList tcp_endpoints_;
  bool tcp_keep_alive_ = false;
  QString tcp_keep_alive_osc_ = QLatin1String("/keepalive");
  int32_t tcp_keep_alive_secs_ = 60;
  bool log_debug_ = false;
  QString audio_device_;
  bool mute_audio_ = false;
  bool mute_network_ = false;
  Time audio_time_;
  float fps_ = 30;
  Time snap_ = Time::ForFrames(1);
  bool snap_on_ = true;
  EventTemplateList templates_;

  static void WriteEndpoints(const QString& name, const EndpointList& endpoints, Json& json);
  static bool ReadEndpoints(const QString& name, const Json& json, EndpointList& endpoints);
};
}  // namespace flow
