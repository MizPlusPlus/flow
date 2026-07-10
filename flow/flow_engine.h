#pragma once
#include "flow_database.h"
#include "flow_database_sync.h"
#include "flow_engine_object.h"
#include "flow_settings_object.h"
#include "flow_sequence_object.h"
#include "flow_track_object.h"
#include "etc_qt_qml.h"

class QUdpSocket;

namespace flow
{
class RuntimeObject;
class EventObject;
class Animation;
class Keyframe;
class TcpClient;
class UdpSender;
class AudioPlayer;

class Engine : public QThread, private DatabaseCallbacks, public DatabaseSyncCallbacks
{
  Q_OBJECT

public:
  Engine();
  ~Engine() override;

  void GetEngineData(EngineData& engine_data, EndpointData& endpoint_data, EngineDataList& matrix_engines);

  static void SetScriptGlobals(const Time& global_playhead, const Time& playhead, const Keyframe& keyframe, const Keyframe& next_keyframe, float percent, const QVector3D& values, int components,
                               const QString& osc, QJSEngine& js);

private Q_SLOTS:
  void onUdpSentData(size_t index);
  void onTcpStateChanged(size_t index, QTcpSocket::SocketState state);
  void onTcpSentData(size_t index);
  void onAudioLoaded();
  void onAudioFinished();

protected:
  void run() override;

private:
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
  void DatabaseSyncCallback_Op(const DatabaseOp& op) override;

  struct Sync
  {
    QMutex mutex;
    DatabaseOpList ops;
    EngineData engine_data;
    EndpointData endpoint_data;
    EngineDataList matrix_engines;
  };

  struct EndpointSync
  {
    QMutex mutex;
    EndpointData endpoint_data;
  };

  struct MatrixEngine
  {
    bool active = false;
    Time playhead;
  };

  typedef std::vector<std::shared_ptr<UdpSender>> UdpSenderList;
  typedef std::vector<std::shared_ptr<TcpClient>> TcpClientList;
  typedef std::unordered_map<QUuid, MatrixEngine, QUuidHasher> MatrixEngineList;

  bool run_ = true;
  Database db_;
  Sync sync_;
  EndpointSync endpoint_sync_;
  QElapsedTimer timer_;
  Time playhead_;
  MatrixEngineList matrix_engines_;
  UdpSenderList udp_senders_;
  TcpClientList tcp_clients_;
  QElapsedTimer tcp_keep_alive_;
  std::unique_ptr<AudioPlayer> audio_;
  QJSEngine js_;
  unsigned long sleep_ = 10;

  void Flush(DatabaseOpList& reusable_ops);
  void Tick();
  void TickMainEngine(int64_t elapsed, bool mute_network);
  void TickMatrixEngines(int64_t elapsed, bool mute_network);
  void TickEngine(EngineObject& engine, Time& playhead, int64_t elapsed, bool mute_network);
  void TickTcpKeepAlive(const SettingsObject& settings);
  void TriggerBookmarks(const Time& old_playhead, Time& new_playhead, EngineObject& engine, const SequenceObject& seq);
  void TriggerSeq(const Time& old_playhead, const Time& new_playhead, const SequenceObject& seq, double time_scale, SeqPtrList& visited);
  void TriggerEvents(const Time& global_playhead, const Time& old_playhead, const Time& new_playhead, const TrackObject::Event& track_event, double time_scale, SeqPtrList& visited);
  void TriggerKeyframe(const Time& global_playhead, const Time& playhead, const EventObject& event, const Animation& animation, const Keyframe& keyframe, const Keyframe* next_keyframe, float percent);
  char* CreateOSCPacket(const QVector3D& values, int components, QString& osc, size_t& size);
  char* CreateOSCPacketFromScript(const Time& global_playhead, const Time& playhead, const Keyframe& keyframe, const Keyframe& next_keyframe, float percent, const QVector3D& values, int components,
                                  QString& osc, size_t& size);
  void RefreshSettings();
  void RefreshAudio();
};
}  // namespace flow
