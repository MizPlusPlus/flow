#include "flow_export.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_target_object.h"
#include "flow_audio_object.h"
#include "flow_animation.h"
#include "flow_keyframe.h"
#include "flow_eos_fix_lib.h"

#include "flow_leak_detector.h"

namespace flow
{
QString Sanitize(const QString& str)
{
  QString sanitized = str;
  sanitized.remove(QLatin1Char(','));
  return sanitized;
}

std::size_t Exporter::EffectStepKeyHasher::operator()(const EffectStepKey& key) const
{
  size_t result = 0;
  TimeHasher th;
  hash_combine(result, th(key.duration), qHash(key.start_value), qHash(key.end_value));
  return result;
}

bool Exporter::Export(const QString& path, const Options& options, QString& error)
{
  RemoveFile(path);

  QFile file(path);
  QTextStream stream(&file);
  if (!file.open(QFile::WriteOnly | QFile::Truncate | QFile::Text))
  {
    error = file.errorString();
    return false;
  }

  stream.setEncoding(QStringConverter::Utf8);

  QString id_str = Sanitize(options.id.ToString());

  switch (options.type)
  {
    case ImportExportType::kEosShowControl:
    {
      stream << QLatin1String("START_SHOWCONTROL\nTARGET_TYPE,TARGET_TYPE_AS_TEXT,TARGET_LIST_NUMBER,TARGET_ID,PART_NUMBER,LABEL,TIME_ADDRESS,DATE,TRIGGER,ACTION\n");
      stream << QStringLiteral("28,Event,%1,0,2,%2,,,Source 1,%3\n").arg(id_str).arg(Sanitize(options.name)).arg(Sanitize(options.show_control_type));
    }
    break;

    case ImportExportType::kEosEffect:
    {
      stream << QLatin1String("Ident 3:0\n");
      stream << QLatin1String("Manufacturer ETC\n");
      stream << QLatin1String("Console Eos\n");
      stream << QLatin1String("$$Format 3.20\n");
      stream << QLatin1String("\n");
      stream << QStringLiteral("$Effect %1\n").arg(options.id.ToString());
      stream << QStringLiteral("   Text %2\n").arg(options.name);
      stream << QLatin1String("   $$Type 5 ! StepBased\n");
      stream << QLatin1String("   $$Entry 1 ! Fade by Size\n");
      stream << QLatin1String("   $$Cascade \n");
      stream << QLatin1String(" \n");
    }
    break;

    case ImportExportType::kEosCueList:
    {
      stream << QLatin1String(
          "START_LEVELS\nTARGET_TYPE,TARGET_TYPE_AS_TEXT,TARGET_LIST_NUMBER,TARGET_ID,TARGET_PART_NUMBER,CHANNEL,PARAMETER_TYPE,PARAMETER_TYPE_AS_TEXT,LEVEL,LEVEL_REFERENCE_TYPE,LEVEL_REFERENCE_TYPE_"
          "AS_TEXT,LEVEL_REFERENCE_LIST_NUMBER,LEVEL_REFERENCE_ID,FADE_TIME,DELAY_TIME,MARK_CUE,TRACK_TYPE,EFFECT\n");
    }
    break;

    default: break;
  }

  std::shared_ptr<const AudioObject> audio;
  std::shared_ptr<const SettingsObject> settings;
  if (options.ltc)
  {
    audio = FLOWDB.FindAudio();
    if (audio && !audio->GetLTC().empty())
      settings = FLOWDB.FindSettings();
  }

  ExportTimeList time_list;
  SeqPtrList visited;
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  AddExportSeq(settings, audio, seq, options, time_list, Time(0), /*time_scale*/ 1.0, visited);

  int count = 0;
  EosFixLib eos_fix_lib;
  Time global_duration;
  QString param;
  std::optional<uint32_t> param_code;

  CueList cues;
  if (options.type == ImportExportType::kEosCueList)
    cues.reserve(time_list.size());

  for (ExportTimeList::const_iterator time_iter = time_list.begin(); time_iter != time_list.end(); ++time_iter)
  {
    const Time& t = time_iter->first;
    const ExportEventList& event_list = time_iter->second;

    std::optional<Time> next_t;
    ExportTimeList::const_iterator next_time_iter = time_iter;
    if (++next_time_iter != time_list.end())
      next_t = next_time_iter->first;

    EffectStepList effect_steps;
    EffectStepLookup effect_step_lookup;

    CuePartList snap_cue_parts;
    CuePartList cue_parts;

    for (ExportEventList::const_iterator event_iter = event_list.begin(); event_iter != event_list.end(); ++event_iter)
    {
      const ExportEvent& event = *event_iter;

      bool param_required = false;
      switch (options.type)
      {
        case ImportExportType::kEosEffect:
        case ImportExportType::kEosCueList: param_required = true; break;

        default: break;
      }

      if (param_required)
      {
        eos_fix_lib.Load();

        QStringList osc = event.osc.split(QLatin1Char('/'), Qt::SkipEmptyParts);
        qsizetype osc_index = osc.indexOf(QLatin1String("param"), Qt::CaseInsensitive);
        if (osc_index >= 0 && (osc_index + 1) < osc.size())
          param = osc[osc_index + 1];
        else
          param = event.osc;

        param_code = eos_fix_lib.Find(param);
        if (!param_code.has_value())
          continue;
      }

      switch (options.type)
      {
        case ImportExportType::kEosShowControl:
        {
          ++count;
          QString action = Sanitize(QStringLiteral("%1  %2 ").arg(GetObjectTypeName(event.type)).arg(event.number.ToString()));
          stream << QStringLiteral("28,Event,%1,%2,2,%3,%4,,,%5\n").arg(id_str).arg(count).arg(Sanitize(event.name)).arg(EosTimecodeStr(t)).arg(action);
        }
        break;

        case ImportExportType::kEosEffect:
        {
          Time step_time;

          ExportEventList::const_iterator next_event_iter = event_iter;
          bool last_event = (++next_event_iter == event_list.end());
          if (last_event)
          {
            step_time = event.duration;
            if (next_t.has_value())
              step_time = next_t.value() - t;
          }

          // global start padding
          if (count == 0 && t > Time(0))
          {
            ++count;
            stream << QStringLiteral("   $$Step   %1 %2 0 0 0 0 0\n").arg(count).arg(EosTimeStr(t));
            stream << QLatin1String("   $$ChanList      \n");
            stream << QLatin1String("   $$ParamList  \n");
            stream << QLatin1String(" \n");
          }

          EffectStepKey key;
          key.duration = event.duration;
          key.start_value = event.value[0];
          key.end_value = event.next_value.has_value() ? event.next_value.value()[0] : event.value[0];

          EffectStep step;
          step.key = key;
          step.chans.insert(event.number);
          step.params.insert(param_code.value());

          EffectStepLookup::iterator lookup_iter = effect_step_lookup.find(key);
          if (lookup_iter == effect_step_lookup.end())
          {
            effect_step_lookup[key] = effect_steps.size();
            effect_steps.push_back(step);
          }
          else
          {
            effect_steps[lookup_iter->second].chans.insert(step.chans.begin(), step.chans.end());
            effect_steps[lookup_iter->second].params.insert(step.params.begin(), step.params.end());
          }

          if (last_event)
          {
            size_t last_step = effect_steps.size() - 1;
            for (size_t step_index = 0; step_index <= last_step; ++step_index)
            {
              const EffectStep& es = effect_steps[step_index];
              Time follow;
              if (step_index == last_step)
                follow = step_time;

              ++count;
              stream << QStringLiteral("   $$Step   %1 %2 0 0 %3 %4 %5\n").arg(count).arg(EosTimeStr(follow)).arg(EosTimeStr(es.key.duration)).arg(es.key.start_value).arg(es.key.end_value);

              stream << QLatin1String("   $$ChanList");
              for (EffectStepChanList::const_iterator chan_iter = es.chans.begin(); chan_iter != es.chans.end(); ++chan_iter)
                stream << QStringLiteral(" %1").arg(chan_iter->ToString(), 5, QLatin1Char(' '));
              stream << QLatin1String("\n");

              stream << QLatin1String("   $$ParamList");
              for (EffectStepParamList::const_iterator param_iter = es.params.begin(); param_iter != es.params.end(); ++param_iter)
                stream << QStringLiteral(" %1").arg(*param_iter);
              stream << QLatin1String("\n");
            }
          }

          global_duration = std::max(t + event.duration, global_duration);
        }
        break;

        case ImportExportType::kEosCueList:
        {
          CueLevel level;
          level.number = event.number;
          level.param_code = param_code.value();
          level.param = param;

          if (event.first_keyframe)
          {
            level.value = event.value;
            snap_cue_parts.insert(std::make_pair(Time(0), CueLevelList())).first->second.push_back(level);
          }

          if (event.next_value.has_value())
          {
            level.value = event.next_value.value();
            cue_parts.insert(std::make_pair(event.duration, CueLevelList())).first->second.push_back(level);
          }
        }
        break;

        default: break;
      }
    }

    ExportCue(id_str, t, t, snap_cue_parts, stream, cues, count);
    ExportCue(id_str, t, next_t, cue_parts, stream, cues, count);
  }

  // global end padding
  if (options.type == ImportExportType::kEosEffect && seq && global_duration < seq->GetDuration())
  {
    Time padding = seq->GetDuration() - global_duration;
    ++count;
    stream << QStringLiteral("   $$Step   %1 %2 0 0 0 0 0\n").arg(count).arg(EosTimeStr(padding));
    stream << QLatin1String("   $$ChanList      \n");
    stream << QLatin1String("   $$ParamList  \n");
    stream << QLatin1String(" \n");
  }

  switch (options.type)
  {
    case ImportExportType::kEosShowControl: stream << QLatin1String("END_SHOWCONTROL\n"); break;
    case ImportExportType::kEosEffect: stream << QLatin1String("EndData\n"); break;

    case ImportExportType::kEosCueList:
    {
      stream << QLatin1String("END_LEVELS\n");

      stream << QLatin1String(
          "START_TARGETS\nTARGET_TYPE,TARGET_TYPE_AS_TEXT,TARGET_LIST_NUMBER,TARGET_ID,TARGET_DCID,PART_NUMBER,LABEL,TIME_DATA,UP_DELAY,DOWN_TIME,DOWN_DELAY,FOCUS_TIME,FOCUS_DELAY,COLOR_TIME,COLOR_"
          "DELAY,BEAM_TIME,BEAM_DELAY,DURATION,MARK,BLOCK,ASSERT,ALL_FADE,PREHEAT,FOLLOW,LINK,LOOP,CURVE,RATE,EXTERNAL_LINKS,EFFECTS,MODE,CUE_NOTES,SCENE_TEXT,SCENE_END\n");

      stream << QStringLiteral("15,Cue_List,,%1,,,%2,,,,,,,,,,,,,,,,,,,,,,,,,,,\n").arg(id_str).arg(Sanitize(options.name));

      for (CueList::const_iterator cue_iter = cues.begin(); cue_iter != cues.end(); ++cue_iter)
      {
        const Cue& cue = *cue_iter;

        QString advance;
        switch (cue.advance_type)
        {
          case AdvanceType::kFollow: advance = QLatin1String("F") + EosTimeStr(cue.advance_time); break;
          case AdvanceType::kHang: advance = QLatin1String("H") + EosTimeStr(cue.advance_time); break;
          default: break;
        }

        QString part_str;
        if (cue.number.GetList().size() > 1)
          part_str = QString::number(cue.number.Get(1).value());

        stream << QStringLiteral("1,Cue,%1,%2,,%3,,%4,,,,,,,,,,%4,,,,,,%5,,,,,,,,,,\n").arg(id_str).arg(cue.number.Get(0).ToString()).arg(part_str).arg(EosTimeStr(cue.duration)).arg(advance);
      }

      stream << QLatin1String("END_TARGETS\n");
    }
    break;

    default: break;
  }

  return true;
}

void Exporter::ExportCue(const QString& id_str, const Time& t, const std::optional<Time>& next_t, const CuePartList& cue_parts, QTextStream& stream, CueList& cues, int& count)
{
  if (cue_parts.empty())
    return;

  Cue cue;

  // global initial delay cue
  if (cues.empty() && t > Time(0))
  {
    Cue delay_cue;
    delay_cue.number = DecimalSequence(++count);
    delay_cue.duration = t;
    delay_cue.advance_type = AdvanceType::kHang;
    cues.push_back(delay_cue);
  }

  cue.number = DecimalSequence(++count);
  cue.duration = cue_parts.rbegin()->first;

  // does another cue start before this one completes?
  if (next_t.has_value())
  {
    Time follow = next_t.value() - t;
    if (follow < cue.duration)
    {
      cue.advance_type = AdvanceType::kFollow;
      cue.advance_time = follow;
    }
    else
    {
      cue.advance_type = AdvanceType::kHang;
      cue.advance_time = follow - cue.duration;
    }
  }
  else
    cue.advance_type = AdvanceType::kNone;

  cues.push_back(cue);

  if (cue_parts.size() > 1)
    cue.number.Set(1, 1);  // part number

  cue.advance_type = AdvanceType::kNone;
  cue.advance_time = Time(0);

  // cue levels
  for (CuePartList::const_iterator part_iter = cue_parts.begin(); part_iter != cue_parts.end(); ++part_iter)
  {
    const CueLevelList& levels = part_iter->second;

    // cue part
    QString part_str;
    if (cue.number.GetList().size() > 1)
    {
      cue.duration = part_iter->first;
      cues.push_back(cue);

      int64_t part = cue.number.Get(1).value();
      part_str = QString::number(part);
      cue.number.Set(1, part + 1);  // increment part number
    }

    for (CueLevelList::const_iterator level_iter = levels.begin(); level_iter != levels.end(); ++level_iter)
    {
      const CueLevel& level = *level_iter;

      stream << QStringLiteral("1,Cue,%1,%2,%3,%4,%5,%6,%7,,,,,,,,,\n")
                    .arg(id_str)
                    .arg(cue.number.Get(0).value())
                    .arg(part_str)
                    .arg(level.number.ToString())
                    .arg(level.param_code)
                    .arg(level.param)
                    .arg(level.value[0]);
    }
  }
}

QString Exporter::EosTimecodeStr(const Time& t)
{
  int64_t hours = static_cast<int64_t>(t.GetMs() / 3600000);
  int64_t mins = static_cast<int64_t>((t.GetMs() - hours * 3600000) / 60000);
  int64_t secs = static_cast<int64_t>((t.GetMs() - hours * 3600000 - mins * 60000) / 1000);
  int64_t frames = qRound64(Time(t.GetMs() - hours * 3600000 - mins * 60000 - secs * 1000).GetFrames());
  return QStringLiteral("%1:%2:%3:%4").arg(hours, 2, 10, QLatin1Char('0')).arg(mins, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0')).arg(frames, 2, 10, QLatin1Char('0'));
}

QString Exporter::EosTimeStr(const Time& t)
{
  if (qFuzzyIsNull(fmod(t.GetMs(), 1000.0)))
    return QString::number(t.GetMs() / 1000);

  return QStringLiteral("%1").arg(t.GetMs() / 1000, 0, 'f', 2);
}

void Exporter::AddExportSeq(const std::shared_ptr<const SettingsObject>& settings, const std::shared_ptr<const AudioObject>& audio, const std::shared_ptr<const SequenceObject>& seq,
                            const Options& options, ExportTimeList& time_list, const Time& global_time, double time_scale, SeqPtrList& visited)
{
  if (!seq)
    return;

  if (visited.find(seq.get()) != visited.end())
    return;  // prevent circular sequence nesting

  visited.insert(seq.get());

  const ObjectKeyList::Values& tracks = seq->GetTracks().values();
  for (ObjectKeyList::Values::const_iterator track_iter = tracks.begin(); track_iter != tracks.end(); ++track_iter)
  {
    std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(track_iter->GetId());
    if (!track)
      continue;

    const TrackObject::EventList& events = track->GetEventList();
    for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
    {
      const Time& event_time = event_iter->first;
      const TrackObject::Event& track_event = event_iter->second;

      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(track_event.id);
      if (!event)
        continue;

      // handle nested sequences
      ObjectType target_type = event->GetTarget().GetType();
      if (target_type == ObjectType::kSequence)
      {
        double duration = seq->GetDuration().GetMs();
        if (duration > 0)
        {
          double seq_time_scale = track_event.duration.GetMs() / duration;
          AddExportSeq(settings, audio, FLOWDB.FindSequence(event->GetTarget().GetId()), options, time_list, global_time + event_time * time_scale, time_scale * seq_time_scale, visited);
        }

        continue;  // finished processing this nested sequence event
      }

      if (target_type != ObjectType::kChannelTarget && (options.type == ImportExportType::kEosEffect || options.type == ImportExportType::kEosCueList))
        continue;  // Eos effects & cue lists only handle channel targets

      const EventObject::AnimationList& anims = event->GetAnimations();
      for (EventObject::AnimationList::const_iterator anim_iter = anims.begin(); anim_iter != anims.end(); ++anim_iter)
      {
        const Animation& anim = *anim_iter;

        const Animation::KeyframeList& keyframes = anim.GetKeyframes();
        for (Animation::KeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
        {
          const Time& keyframe_time = keyframe_iter->first;
          const Keyframe& keyframe = keyframe_iter->second;

          Time t = global_time + (event_time + keyframe_time) * time_scale;

          if (options.ltc && settings && audio)
          {
            std::optional<Time> ltc = GetLTC(*settings, *audio, t);
            if (ltc.has_value())
              t = ltc.value();
          }

          t += options.offset;

          Time next_keyframe_time;
          const Keyframe* next_keyframe = nullptr;
          bool first_keyframe = (keyframe_iter == keyframes.begin());
          bool last_keyframe = true;
          Animation::KeyframeList::const_iterator next_keyframe_iter = keyframe_iter;
          if (++next_keyframe_iter != keyframes.end())
          {
            next_keyframe_time = next_keyframe_iter->first;
            next_keyframe = &next_keyframe_iter->second;
            last_keyframe = false;
          }

          if (options.type == ImportExportType::kEosShowControl)
          {
            if (keyframe.GetType() != ValueType::kTrigger)
              continue;  // Eos show control only handles triggers
          }
          else if (options.type == ImportExportType::kEosEffect || options.type == ImportExportType::kEosCueList)
          {
            if (last_keyframe && !first_keyframe)
              continue;  // Eos effects & cue lists do not use the final keyframe in a multi-keyframe event

            if (next_keyframe)
            {
              if (next_keyframe->GetType() != ValueType::kFade)
                continue;  // Eos effects & cue lists only handles fades
            }
            else if (keyframe.GetType() != ValueType::kFade)
              continue;  // Eos effects & cue lists only handles fades
          }

          std::shared_ptr<const TargetObject> target = FLOWDB.FindTarget(event->GetTarget());
          if (!target)
            continue;  // no such target

          ExportEvent export_event;

          export_event.type = target->GetType();
          export_event.name = QStringLiteral("%1: %2").arg(track->GetName()).arg(target->GetName());
          export_event.number = target->GetNumber();
          export_event.osc = anim.GetOsc();
          if (!keyframe.GetOsc().isEmpty())
          {
            if (!export_event.osc.isEmpty() && !export_event.osc.endsWith(QLatin1Char('/')) && !keyframe.GetOsc().startsWith(QLatin1Char('/')))
              export_event.osc += QLatin1Char('/');
            export_event.osc += keyframe.GetOsc();
          }
          export_event.value_type = keyframe.GetType();
          export_event.value = keyframe.GetValue3();
          export_event.first_keyframe = first_keyframe;

          if (next_keyframe)
          {
            export_event.value_type = next_keyframe->GetType();
            export_event.next_value = next_keyframe->GetValue3();
            export_event.duration = (next_keyframe_time - keyframe_time) * time_scale;
          }
          else
            export_event.next_value = export_event.value;

          std::pair<ExportTimeList::iterator, bool> insert = time_list.insert(std::make_pair(t, ExportEventList()));
          insert.first->second.push_back(export_event);
        }
      }
    }
  }
}
}  // namespace flow
