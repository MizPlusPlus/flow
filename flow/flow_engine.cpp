#include "flow_engine.h"
#include "flow_lib.h"
#include "flow_runtime_object.h"
#include "flow_event_object.h"
#include "flow_animation.h"
#include "flow_keyframe.h"
#include "flow_target_object.h"
#include "flow_udp.h"
#include "flow_tcp_client.h"
#include "flow_log.h"
#include "flow_audio_object.h"
#include "flow_audio.h"
#include "etc_compiler.h"
#include "etc_qt_network.h"
#include "OSCParser.h"

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("Engine")

namespace flow
{
Engine::Engine()
  : db_(/*engine*/ true)
{
  db_.Init();
}

Engine::~Engine()
{
  run_ = false;
  wait();
}

void Engine::GetEngineData(EngineData& engine_data, EndpointData& endpoint_data, EngineDataList& matrix_engines)
{
  QMutexLocker locker(&sync_.mutex);
  engine_data = sync_.engine_data;
  endpoint_data.Update(sync_.endpoint_data);
  matrix_engines = sync_.matrix_engines;
}

void Engine::run()
{
  DatabaseOpList reusable_ops;
  Time playhead;

  audio_ = std::make_unique<AudioPlayer>();
  connect(audio_.get(), &AudioPlayer::loaded, this, &Engine::onAudioLoaded, Qt::DirectConnection);
  connect(audio_.get(), &AudioPlayer::finished, this, &Engine::onAudioFinished, Qt::DirectConnection);

  timer_.start();

  db_.Subscribe(static_cast<DatabaseCallbacks*>(this), ObjectType::kAudio);
  db_.Subscribe(static_cast<DatabaseCallbacks*>(this), ObjectType::kEngine);
  db_.Subscribe(static_cast<DatabaseCallbacks*>(this), ObjectType::kSettings);

  RefreshSettings();

  for (;;)
  {
    Flush(reusable_ops);

    Tick();

    if (!run_)
      break;

    eventDispatcher()->processEvents(QEventLoop::ExcludeUserInputEvents | QEventLoop::ExcludeSocketNotifiers);

    msleep(sleep_);
  }

  db_.Unsubscribe(static_cast<DatabaseCallbacks*>(this));

  audio_->Stop();

  for (;;)
  {
    eventDispatcher()->processEvents(QEventLoop::ExcludeUserInputEvents | QEventLoop::ExcludeSocketNotifiers);
    if (audio_->wait(1))
      break;

    msleep(1);
  }

  audio_.reset();
}

void Engine::Tick()
{
  int64_t elapsed = timer_.restart();

  std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
  if (settings)
  {
    TickMainEngine(elapsed, settings->GetMuteNetwork());
    TickMatrixEngines(elapsed, settings->GetMuteNetwork());
    TickTcpKeepAlive(*settings);
  }

  QMutexLocker endpoint_sync_locker(&endpoint_sync_.mutex);
  sync_.endpoint_data.Update(endpoint_sync_.endpoint_data);
}

void Engine::TickMainEngine(int64_t elapsed, bool mute_network)
{
  std::shared_ptr<EngineObject> engine = std::const_pointer_cast<EngineObject>(db_.FindEngine());
  if (engine)
    TickEngine(*engine, playhead_, elapsed, mute_network);
}

void Engine::TickMatrixEngines(int64_t elapsed, bool mute_network)
{
  for (MatrixEngineList::iterator i = matrix_engines_.begin(); i != matrix_engines_.end(); ++i)
    i->second.active = false;

  std::shared_ptr<const Database::ObjectDictionary> engines = db_.FindMatrixEngines();
  if (engines)
  {
    for (Database::ObjectDictionary::const_iterator i = engines->begin(); i != engines->end(); ++i)
    {
      EngineObject& engine = *std::static_pointer_cast<EngineObject>(std::const_pointer_cast<Object>(i->second));
      MatrixEngine& matrix_engine = matrix_engines_.insert(std::make_pair(engine.GetId(), MatrixEngine())).first->second;
      matrix_engine.active = true;
      TickEngine(engine, matrix_engine.playhead, elapsed, mute_network);
    }
  }

  // remove inactive matrix engines
  QMutexLocker sync_locker(&sync_.mutex);
  for (MatrixEngineList::iterator i = matrix_engines_.begin(); i != matrix_engines_.end();)
  {
    if (!i->second.active)
    {
      sync_.matrix_engines.erase(i->first);
      matrix_engines_.erase(i++);
    }
    else
      ++i;
  }
}

void Engine::TickEngine(EngineObject& engine, Time& playhead, int64_t elapsed, bool mute_network)
{
  bool is_main = (engine.GetType() == ObjectType::kEngine);

  std::shared_ptr<const SequenceObject> seq = (is_main ? db_.FindSelectedSequence() : db_.FindSequence(engine.GetSequence()));
  if (!seq)
    return;

  if (engine.GetPaused())
    elapsed = 0;

  float fps = std::max(std::numeric_limits<float>::min(), engine.GetFPS());
  float speed = fps / 30;
  Time new_playhead = engine.GetPlayhead() + Time(std::round(elapsed * speed));
  SeqPtrList visited;

  if (playhead != new_playhead)
  {
    bool finished = false;
    bool refresh_audio = false;
    bool was_paused = engine.GetPaused();  // engine may pause on a stop bookmark

    // past end of sequence?
    if (new_playhead > seq->GetDuration())
    {
      Time looped_playhead;
      if (seq->GetDuration().GetMs() > 0)
        looped_playhead = Time(fmod(new_playhead.GetMs(), seq->GetDuration().GetMs()));

      new_playhead = seq->GetDuration();

      TriggerBookmarks(playhead, new_playhead, engine, *seq);
      if (!engine.GetPaused() && engine.GetLoop())
      {
        if (!mute_network)
          TriggerSeq(playhead, new_playhead, *seq, /*time_scale*/ 1.0, visited);
        visited.clear();
        playhead = Time(0);
        new_playhead = looped_playhead;
        refresh_audio = true;
      }
      else
        finished = true;
    }

    if (!refresh_audio)
    {
      std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
      if (settings)
      {
        if (playhead < settings->GetAudioTime() && new_playhead >= settings->GetAudioTime())
          refresh_audio = true;
      }
    }

    TriggerBookmarks(playhead, new_playhead, engine, *seq);
    if (!mute_network)
      TriggerSeq(playhead, new_playhead, *seq, /*time_scale*/ 1.0, visited);
    engine.SetPlayhead(new_playhead);
    playhead = new_playhead;

    if (engine.GetFinished() != finished)
    {
      engine.SetFinished(finished);
      refresh_audio = true;
    }

    if (is_main && (refresh_audio || was_paused != engine.GetPaused()))
      RefreshAudio();
  }

  QMutexLocker sync_locker(&sync_.mutex);
  if (is_main)
    sync_.engine_data = engine.GetData();
  else
    sync_.matrix_engines[engine.GetId()] = engine.GetData();
}

void Engine::TickTcpKeepAlive(const SettingsObject& settings)
{
  if (tcp_clients_.empty() || settings.GetMuteNetwork() || !settings.GetTcpKeepAlive() || settings.GetTcpKeepAliveOsc().isEmpty())
  {
    tcp_keep_alive_.invalidate();
    return;
  }

  if (!tcp_keep_alive_.isValid())
  {
    tcp_keep_alive_.start();
    return;
  }

  if ((tcp_keep_alive_.elapsed() / 1000) < settings.GetTcpKeepAliveSeconds())
    return;

  size_t size = 0;
  char* data = OSCPacketWriter::CreateForString(settings.GetTcpKeepAliveOsc().toUtf8().constData(), size);
  if (data)
  {
    if (size != 0)
    {
      for (std::shared_ptr<TcpClient>& client : tcp_clients_)
        client->write(settings.GetTcpKeepAliveOsc(), data, size);
    }

    delete[] data;
  }

  tcp_keep_alive_.start();
}

void Engine::TriggerBookmarks(const Time& old_playhead, Time& new_playhead, EngineObject& engine, const SequenceObject& seq)
{
  if (old_playhead != new_playhead && seq.ShouldPause(old_playhead, new_playhead))
    engine.SetPaused(true);
}

void Engine::TriggerSeq(const Time& old_playhead, const Time& new_playhead, const SequenceObject& seq, double time_scale, SeqPtrList& visited)
{
  if (old_playhead == new_playhead)
    return;  // playhead did not change

  if (udp_senders_.empty() && tcp_clients_.empty())
    return;  // no endpoints to send to

  if (visited.find(&seq) != visited.end())
    return;  // prevent circular sequence nesting

  visited.insert(&seq);

  const ObjectKeyList::Values& tracks = seq.GetTracks().values();
  for (ObjectKeyList::Values::const_iterator track_iter = tracks.begin(); track_iter != tracks.end(); ++track_iter)
  {
    std::shared_ptr<const TrackObject> track = db_.FindTrack(track_iter->GetId());
    if (!track)
      continue;

    const TrackObject::EventList& events = track->GetEventList();
    if (events.empty())
      continue;

    if (new_playhead > old_playhead)
    {
      // forward playback
      TrackObject::EventList::const_iterator event_iter = events.upper_bound(old_playhead);
      if (event_iter != events.end())
      {
        if (event_iter != events.begin())
          --event_iter;

        for (;;)
        {
          Time event_start = event_iter->first;
          if (new_playhead < event_start)
            break;  // done, all remaining events occur in the future

          Time event_end = event_start + event_iter->second.duration;
          if (old_playhead < event_end)
            TriggerEvents(new_playhead, old_playhead - event_start, new_playhead - event_start, event_iter->second, time_scale, visited);

          if (++event_iter == events.end())
            break;  // finished processing all events for this track
        }
      }
      else
      {
        TrackObject::EventList::const_reverse_iterator event_riter = events.rbegin();
        Time event_start = event_riter->first;
        if (new_playhead >= event_start)
        {
          Time event_end = event_start + event_riter->second.duration;
          if (old_playhead < event_end)
            TriggerEvents(new_playhead, old_playhead - event_start, new_playhead - event_start, event_riter->second, time_scale, visited);
        }
      }
    }
    else
    {
      // reverse playback
      TrackObject::EventList::const_iterator event_iter = events.lower_bound(old_playhead);
      if (event_iter != events.end())
      {
        if (event_iter != events.begin())
          --event_iter;

        for (;;)
        {
          Time event_start = event_iter->first;
          Time event_end = event_start + event_iter->second.duration;
          if (new_playhead > event_end)
            break;  // done, all remaining events occur in the past

          if (old_playhead > event_start)
            TriggerEvents(new_playhead, old_playhead - event_start, new_playhead - event_start, event_iter->second, time_scale, visited);

          if (event_iter == events.begin())
            break;  // finished processing all events for this track

          --event_iter;
        }
      }
      else
      {
        TrackObject::EventList::const_reverse_iterator event_riter = events.rbegin();
        if (event_riter != events.rend())
        {
          for (;;)
          {
            Time event_start = event_riter->first;
            Time event_end = event_start + event_riter->second.duration;
            if (new_playhead > event_end)
              break;  // done, all remaining events occur in the past

            if (old_playhead > event_start)
              TriggerEvents(new_playhead, old_playhead - event_start, new_playhead - event_start, event_riter->second, time_scale, visited);

            if (++event_riter == events.rend())
              break;  // finished processing all events for this track
          }
        }
      }
    }
  }
}

void Engine::TriggerEvents(const Time& global_playhead, const Time& old_playhead, const Time& new_playhead, const TrackObject::Event& track_event, double time_scale, SeqPtrList& visited)
{
  std::shared_ptr<const EventObject> event = db_.FindEvent(track_event.id);
  if (!event)
    return;

  // handle nested sequences
  if (event->GetTarget().GetType() == ObjectType::kSequence)
  {
    double duration = track_event.duration.GetMs();
    if (duration > 0)
    {
      std::shared_ptr<const SequenceObject> seq = db_.FindSequence(event->GetTarget().GetId());
      if (seq)
      {
        if (track_event.repeat)
        {
          if (seq->GetDuration().GetMs() > 0)
          {
            time_scale *= track_event.fps / 30;

            Time seq_old_playhead = old_playhead * time_scale;
            seq_old_playhead.SetMs(fmod(seq_old_playhead.GetMs(), seq->GetDuration().GetMs()));

            Time seq_new_playhead = new_playhead * time_scale;
            seq_new_playhead.SetMs(fmod(seq_new_playhead.GetMs(), seq->GetDuration().GetMs()));

            TriggerSeq(std::max(Time(0), seq_old_playhead), seq_new_playhead, *seq, time_scale, visited);
          }
        }
        else
        {
          time_scale *= seq->GetDuration().GetMs() / duration;
          TriggerSeq(std::max(Time(0), old_playhead * time_scale), new_playhead * time_scale, *seq, time_scale, visited);
        }
      }
    }

    return;
  }

  const EventObject::AnimationList& animations = event->GetAnimations();
  for (EventObject::AnimationList::const_iterator anim_iter = animations.begin(); anim_iter != animations.end(); ++anim_iter)
  {
    const Animation& animation = *anim_iter;
    const Animation::KeyframeList& keyframes = animation.GetKeyframes();

    if (keyframes.empty())
      continue;

    Animation::KeyframeList::const_iterator keyframe_iter = keyframes.upper_bound(new_playhead);
    if (keyframe_iter != keyframes.end())
    {
      if (keyframe_iter == keyframes.begin())
      {
        const Time& keyframe_time = keyframe_iter->first;
        const Keyframe& keyframe = keyframe_iter->second;
        if (old_playhead < keyframe_time && new_playhead >= keyframe_time)
          TriggerKeyframe(global_playhead, new_playhead, *event, animation, keyframe, /*next_keyframe*/ nullptr, /*percent*/ 0);
        continue;
      }

      const Time& keyframe_end = keyframe_iter->first;
      const Keyframe& next_keyframe = keyframe_iter->second;

      --keyframe_iter;

      const Time& keyframe_start = keyframe_iter->first;
      const Keyframe& keyframe = keyframe_iter->second;
      if (keyframe.GetType() == ValueType::kTrigger)
      {
        if (old_playhead < keyframe_start && new_playhead >= keyframe_start)
          TriggerKeyframe(global_playhead, new_playhead, *event, animation, keyframe, /*next_keyframe*/ nullptr, /*percent*/ 0);
        continue;
      }

      float percent = 1;
      Time duration = keyframe_end - keyframe_start;
      if (duration.GetMs() > 0)
        percent = static_cast<float>((new_playhead.GetMs() - keyframe_start.GetMs()) / duration.GetMs());

      TriggerKeyframe(global_playhead, new_playhead, *event, animation, keyframe, &next_keyframe, percent);
    }
    else
    {
      Animation::KeyframeList::const_reverse_iterator keyframe_riter = keyframes.rbegin();
      const Time& keyframe_time = keyframe_riter->first;
      if (old_playhead < keyframe_time && new_playhead >= keyframe_time)
      {
        const Keyframe* keyframe = &(keyframe_riter->second);

        ++keyframe_riter;

        if (keyframe->GetType() == ValueType::kTrigger || keyframe_riter == keyframes.rend())
          TriggerKeyframe(global_playhead, new_playhead, *event, animation, *keyframe, /*next_keyframe*/ nullptr, /*percent*/ 0);
        else
          TriggerKeyframe(global_playhead, new_playhead, *event, animation, keyframe_riter->second, keyframe, /*percent*/ 1);
      }
    }
  }
}

void Engine::TriggerKeyframe(const Time& global_playhead, const Time& playhead, const EventObject& event, const Animation& animation, const Keyframe& keyframe, const Keyframe* next_keyframe,
                             float percent)
{
  QString osc;

  std::shared_ptr<const TargetObject> target = db_.FindTarget(event.GetTarget());
  if (target)
  {
    osc = target->GetOsc();

    QString number = target->GetNumber().ToString();
    if (!number.isEmpty())
    {
      if (!osc.endsWith(QLatin1Char('/')))
        osc += QLatin1Char('/');

      osc += number;
    }
  }

  if (!animation.GetOsc().isEmpty())
  {
    if (!osc.endsWith(QLatin1Char('/')) && !animation.GetOsc().startsWith(QLatin1Char('/')))
      osc += QLatin1Char('/');

    osc += animation.GetOsc();
  }

  if (!keyframe.GetOsc().isEmpty())
  {
    if (!osc.endsWith(QLatin1Char('/')) && !keyframe.GetOsc().startsWith(QLatin1Char('/')))
      osc += QLatin1Char('/');

    osc += keyframe.GetOsc();
  }

  if (!osc.startsWith(QLatin1Char('/')))
    osc.prepend(QLatin1Char('/'));

  int components = 0;
  QVector3D values = keyframe.Lerp(next_keyframe, percent, &components);

  size_t size = 0u;
  char* data = nullptr;

  if (next_keyframe && next_keyframe->GetType() == ValueType::kScript)
    data = CreateOSCPacketFromScript(global_playhead, playhead, keyframe, *next_keyframe, percent, values, components, osc, size);

  if (!data)
    data = CreateOSCPacket(values, components, osc, size);

  if (data)
  {
    if (size != 0)
    {
      for (std::shared_ptr<UdpSender>& sender : udp_senders_)
        sender->write(osc, data, size);

      for (std::shared_ptr<TcpClient>& client : tcp_clients_)
        client->write(osc, data, size);
    }
    else
      FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("Unable to create valid OSC packet"));

    delete[] data;
  }
  else
    FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("Unable to create OSC packet"));
}

char* Engine::CreateOSCPacket(const QVector3D& values, int components, QString& osc, size_t& size)
{
  OSCPacketWriter packet(osc.toUtf8().constData());

  for (int i = 0; i < components; ++i)
  {
    packet.AddFloat32(values[i]);
    if (i == 0)
      osc += QStringLiteral("=%1").arg(values[i]);
    else
      osc += QStringLiteral(",%1").arg(values[i]);
  }

  return packet.Create(size);
}

void Engine::SetScriptGlobals(const Time& global_playhead, const Time& playhead, const Keyframe& keyframe, const Keyframe& next_keyframe, float percent, const QVector3D& values, int components,
                              const QString& osc, QJSEngine& js)
{
  QJSValue a = js.newArray(3);
  QJSValue b = js.newArray(3);
  QJSValue ab = js.newArray(3);
  for (int i = 0; i < components; ++i)
  {
    a.setProperty(static_cast<quint32>(i), keyframe.GetValue3()[i]);
    b.setProperty(static_cast<quint32>(i), next_keyframe.GetValue3()[i]);
    ab.setProperty(static_cast<quint32>(i), values[i]);
  }

  js.globalObject().setProperty(QLatin1String("OSC"), osc);
  js.globalObject().setProperty(QLatin1String("A"), a);
  js.globalObject().setProperty(QLatin1String("B"), b);
  js.globalObject().setProperty(QLatin1String("Percent"), percent);
  js.globalObject().setProperty(QLatin1String("AB"), ab);
  js.globalObject().setProperty(QLatin1String("GlobalSeconds"), global_playhead.GetSeconds());
  js.globalObject().setProperty(QLatin1String("LocalSeconds"), playhead.GetSeconds());
  js.globalObject().setProperty(QLatin1String("GlobalFrame"), static_cast<double>(global_playhead.GetFrames()));
  js.globalObject().setProperty(QLatin1String("LocalFrame"), static_cast<double>(playhead.GetFrames()));
}

char* Engine::CreateOSCPacketFromScript(const Time& global_playhead, const Time& playhead, const Keyframe& keyframe, const Keyframe& next_keyframe, float percent, const QVector3D& values,
                                        int components, QString& osc, size_t& size)
{
  SetScriptGlobals(global_playhead, playhead, keyframe, next_keyframe, percent, values, components, osc, js_);

  QStringList stack_trace;
  QJSValue result = js_.evaluate(next_keyframe.GetScript(), osc, /*lineNumber*/ 1, &stack_trace);
  if (!stack_trace.isEmpty())
  {
    for (QStringList::const_iterator i = stack_trace.begin(); i != stack_trace.end(); ++i)
      FLOWLOG.AddCritical(QLatin1String("Script"), *i);

    return nullptr;
  }

  if (!result.isString())
  {
    FLOWLOG.AddCritical(QLatin1String("Script"), QStringLiteral("script did not return a string: %1").arg(osc));
    return nullptr;
  }

  osc = result.toString();
  return OSCPacketWriter::CreateForString(osc.toUtf8().constData(), size);
}

void Engine::Flush(DatabaseOpList& reusable_ops)
{
  sync_.mutex.lock();
  reusable_ops.swap(sync_.ops);
  sync_.mutex.unlock();

  if (reusable_ops.empty())
    return;

  for (DatabaseOpList::const_iterator i = reusable_ops.begin(); i != reusable_ops.end(); ++i)
    db_.Submit(i->cmd);

  reusable_ops.clear();
  db_.Flush();
}

void Engine::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
  if (!settings)
    return;

  sleep_ = static_cast<unsigned long>(std::max(1.0f, 1000 / settings->GetFPS()));

  const EndpointList& udp_endpoints = settings->GetUdpEndpoints();
  udp_senders_.resize(udp_endpoints.size());

  endpoint_sync_.mutex.lock();
  endpoint_sync_.endpoint_data.udp.resize(udp_senders_.size());
  endpoint_sync_.mutex.unlock();

  for (size_t i = 0; i < udp_senders_.size(); ++i)
  {
    if (udp_senders_[i] && udp_senders_[i]->GetEndpoint() == udp_endpoints[i])
      continue;  // no change

    udp_senders_[i] = std::make_shared<UdpSender>(i, udp_endpoints[i]);

    endpoint_sync_.mutex.lock();
    endpoint_sync_.endpoint_data.udp[i] = EndpointStatus();
    endpoint_sync_.mutex.unlock();

    connect(udp_senders_[i].get(), &UdpSender::sentData, this, &Engine::onUdpSentData, Qt::DirectConnection);
    udp_senders_[i]->start();
  }

  const EndpointList& tcp_endpoints = settings->GetTcpEndpoints();
  tcp_clients_.resize(tcp_endpoints.size());

  endpoint_sync_.mutex.lock();
  endpoint_sync_.endpoint_data.tcp.resize(tcp_clients_.size());
  endpoint_sync_.mutex.unlock();

  for (size_t i = 0; i < tcp_clients_.size(); ++i)
  {
    if (tcp_clients_[i] && tcp_clients_[i]->GetEndpoint() == tcp_endpoints[i])
      continue;  // no change

    tcp_clients_[i] = std::make_shared<TcpClient>(i, tcp_endpoints[i]);

    endpoint_sync_.mutex.lock();
    endpoint_sync_.endpoint_data.tcp[i] = EndpointStatus();
    endpoint_sync_.mutex.unlock();

    connect(tcp_clients_[i].get(), &TcpClient::stateChanged, this, &Engine::onTcpStateChanged, Qt::DirectConnection);
    connect(tcp_clients_[i].get(), &TcpClient::sentData, this, &Engine::onTcpSentData, Qt::DirectConnection);
    tcp_clients_[i]->start();
  }
}

void Engine::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  // check audio device changed
  bool audio_device_changed = false;
  bool settings_changed = keys.ContainsType(ObjectType::kSettings);

  if (settings_changed)
    RefreshSettings();

  if (!audio_)
    return;

  if (settings_changed)
  {
    std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
    if (settings)
    {
      if (audio_->GetDeviceName() != settings->GetAudioDevice())
        audio_device_changed = true;
    }
  }

  if (audio_device_changed || keys.ContainsType(ObjectType::kAudio))
  {
    std::shared_ptr<const AudioObject> audio = db_.FindAudio();
    if (audio && !audio->GetFileData().isEmpty())
    {
      QString audio_device;
      std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
      if (settings)
        audio_device = settings->GetAudioDevice();

      std::shared_ptr<EngineObject> engine = std::const_pointer_cast<EngineObject>(db_.FindEngine());
      if (engine)
        engine->SetStatus(BusyStatus::kLoadingAudio);

      audio_->Load(audio->GetFileData(), audio->GetClip(), audio->GetLTCChannel(), audio_device);
    }
    else
      audio_->Stop();

    RefreshAudio();
  }
  else if (settings_changed || keys.ContainsType(ObjectType::kEngine))
    RefreshAudio();
}

void Engine::RefreshAudio()
{
  if (!audio_)
    return;

  if (!audio_->GetLoaded())
    return;

  std::shared_ptr<const EngineObject> engine = db_.FindEngine();
  if (!engine)
    return;

  std::shared_ptr<const SettingsObject> settings = db_.FindSettings();
  if (!settings)
    return;

  if (engine->GetPaused() || engine->GetFinished() || settings->GetMuteAudio())
  {
    audio_->Pause();
  }
  else
  {
    double seconds = (engine->GetPlayhead() - settings->GetAudioTime()).GetSeconds();
    if (seconds < 0)
    {
      audio_->Pause();
    }
    else
    {
      double playback_scale = engine->GetTimeScaleForFPS();
      if (playback_scale > 0)
        seconds /= playback_scale;
      audio_->Seek(seconds);
      audio_->Play();
    }
  }
}

void Engine::DatabaseSyncCallback_Op(const DatabaseOp& op)
{
  QMutexLocker locker(&sync_.mutex);
  sync_.ops.emplace_back(op);
}

void Engine::onUdpSentData(size_t index)
{
  // NOTE: arrives from udp worker thread
  QMutexLocker locker(&endpoint_sync_.mutex);
  if (index < endpoint_sync_.endpoint_data.udp.size())
    endpoint_sync_.endpoint_data.udp[index].activity = true;
}

void Engine::onTcpStateChanged(size_t index, QTcpSocket::SocketState state)
{
  // NOTE: arrives from tcp worker thread
  QMutexLocker locker(&endpoint_sync_.mutex);
  if (index < endpoint_sync_.endpoint_data.tcp.size())
    endpoint_sync_.endpoint_data.tcp[index].state = state;
}

void Engine::onTcpSentData(size_t index)
{
  // NOTE: arrives from tcp worker thread
  QMutexLocker locker(&endpoint_sync_.mutex);
  if (index < endpoint_sync_.endpoint_data.tcp.size())
    endpoint_sync_.endpoint_data.tcp[index].activity = true;
}

void Engine::onAudioLoaded()
{
  std::shared_ptr<EngineObject> engine = std::const_pointer_cast<EngineObject>(db_.FindEngine());
  if (engine)
    engine->SetStatus(BusyStatus::kNone);

  RefreshAudio();
}

void Engine::onAudioFinished()
{
  std::shared_ptr<EngineObject> engine = std::const_pointer_cast<EngineObject>(db_.FindEngine());
  if (engine)
    engine->SetStatus(BusyStatus::kNone);
}
}  // namespace flow
