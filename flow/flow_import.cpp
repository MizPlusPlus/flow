#include "flow_import.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_target_object.h"
#include "flow_event_object.h"

#include "flow_leak_detector.h"

namespace flow
{
bool Importer::Import(const QString& path, const Options& options, QString& error)
{
  if (options.type != ImportExportType::kInvalid)
  {
    std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
    if (!seq)
    {
      error = qApp->tr("no current sequence");
      return false;
    }

    QString contents;
    {
      QFile file(path);
      QTextStream stream(&file);
      if (!file.open(QFile::ReadOnly | QFile::Text))
      {
        error = file.errorString();
        return false;
      }

      stream.setEncoding(QStringConverter::Utf8);
      contents = stream.readAll();
      contents.remove(QLatin1Char('\r'));
    }

    switch (options.type)
    {
      case ImportExportType::kEosShowControl: return ImportEosShowControl(path, contents, *seq, options, error);
      case ImportExportType::kEosEffect: return ImportEosEffect(path, contents, *seq, options, error);
      case ImportExportType::kEosCueList: return ImportEosCueList(path, contents, *seq, options, error);
      default: break;
    }
  }

  error = qApp->tr("invalid import type");
  return false;
}

bool Importer::ImportEosShowControl(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error)
{
  ImportDataEosShowControl data;
  qsizetype line_start = 0;
  for (;;)
  {
    qsizetype n = contents.indexOf(QLatin1Char('\n'), line_start);
    if (n < 0)
    {
      ImportLineEosShowControl(options, contents.mid(line_start), data);
      break;
    }

    ImportLineEosShowControl(options, contents.mid(line_start, n - line_start), data);
    line_start = n + 1;
  }

  if (data.new_tracks.empty())
  {
    error = qApp->tr("nothing to import");
    return false;
  }

  Cmd cmd(seq.GetKey());

  // add tracks
  ObjectKeyList tracks = seq.GetTracks();
  for (TrackList::const_iterator i = data.new_tracks.begin(); i != data.new_tracks.end(); ++i)
  {
    tracks.Add(i->GetKey());
    data.group.Add(Cmd(*i));
  }

  SequenceObject::WriteTracks(tracks, cmd.json());

  // add new bookmarks
  if (!data.new_bookmarks.empty())
  {
    SequenceObject::BookmarkList bookmarks = seq.GetBookmarks();
    for (SequenceObject::BookmarkList::const_iterator i = data.new_bookmarks.begin(); i != data.new_bookmarks.end(); ++i)
      bookmarks[i->first] = i->second;
    SequenceObject::WriteBookmarks(bookmarks, cmd.json());
  }

  // expand duration if necessary
  if (data.duration > seq.GetDuration())
    SequenceObject::WriteDuration(data.duration, cmd.json());

  data.group.Add(cmd);
  data.group.SetText(qApp->tr("Import %1").arg(NativePath(path)));

  FLOWDB.Submit(data.group);
  return true;
}

void Importer::ImportLineEosShowControl(const Options& options, const QString& line, ImportDataEosShowControl& data)
{
  QStringList parts = line.split(QLatin1Char(','));
  if (parts.size() < 10)
    return;

  if (parts[0].trimmed().toInt() != 28 || parts[1].trimmed().compare(QLatin1String("Event"), Qt::CaseInsensitive) != 0)
    return;

  QStringList target_parts = parts[9].split(QLatin1Char(' '), Qt::SkipEmptyParts);
  if (target_parts.size() < 2)
    return;

  // add target
  ObjectKey target(data.GetObjectNameType(target_parts[0].trimmed()));
  if (target.IsNull())
    return;

  const QString& name = parts[5];
  Time t = EosTimecodeTime(parts[6]) + options.offset;

  // add bookmark
  if (options.boomarks != BookmarkOption::kNone)
  {
    Bookmark bookmark;
    bookmark.SetPause(options.boomarks == BookmarkOption::kStop);
    data.new_bookmarks[t] = bookmark;
  }

  DecimalSequence number;
  number.FromString(target_parts.back());
  target.SetId(data.new_targets.Add(target.GetType(), number, data.group));

  // add event
  Keyframe keyframe;
  keyframe.SetType(ValueType::kTrigger);
  Animation::KeyframeList keyframes;
  keyframes[Time()] = keyframe;
  Animation animation(keyframes);
  EventObject event;
  event.SetTarget(target);
  event.SetAnimations({animation});
  data.group.Add(Cmd(event));

  // add event to track
  TrackObject::Event track_event;
  track_event.id = event.GetId();
  track_event.duration = Time::ForSeconds(1);

  if (options.separate_tracks || data.new_tracks.empty() || !data.new_tracks.back().InsertEvent(t, track_event, /*allow_modifications*/ false))
  {
    TrackObject track;
    track.SetColor(track.DefaultColor());
    track.SetName(name.isEmpty() ? qApp->tr("New Track") : name);
    if (track.InsertEvent(t, track_event, /*allow_modifications*/ false))
      data.new_tracks.push_back(track);
  }

  data.duration = qMax(data.duration, t + track_event.duration);
}

Time Importer::EosTimecodeTime(const QString& str)
{
  QStringList parts = str.split(QLatin1Char(':'));
  if (parts.size() > 3)
  {
    double hours = parts[0].trimmed().toDouble();
    double mins = parts[1].trimmed().toDouble();
    double secs = parts[2].trimmed().toDouble();
    double frames = parts[3].trimmed().toDouble();
    return Time(hours * 3600000 + mins * 60000 + secs * 1000 + Time::MsForFrames(frames));
  }
  else if (parts.size() > 2)
  {
    double mins = parts[0].trimmed().toDouble();
    double secs = parts[1].trimmed().toDouble();
    double frames = parts[2].trimmed().toDouble();
    return Time(mins * 60000 + secs * 1000 + Time::MsForFrames(frames));
  }
  else if (parts.size() > 1)
  {
    double secs = parts[0].trimmed().toDouble();
    double frames = parts[1].trimmed().toDouble();
    return Time(secs * 1000 + Time::MsForFrames(frames));
  }
  else if (parts.size() > 0)
    return Time::ForFrames(parts[0].trimmed().toDouble());

  return Time();
}

QUuid Importer::ImportTargets::Add(ObjectType type, const DecimalSequence& number, CmdGroup& group)
{
  TargetMapInsert insert = list.insert(std::make_pair(type, TargetMap())).first->second.insert(std::make_pair(number, QUuid::createUuid()));
  const QUuid& id = insert.first->second;

  if (insert.second)
  {
    TargetObject target(type);
    target.SetId(id);
    target.SetNumber(number);
    target.SetDefaults();
    group.Add(Cmd(target));
  }

  return id;
}

Importer::ImportDataEosShowControl::ImportDataEosShowControl()
{
  for (int type = 0; type < static_cast<int>(ObjectType::kCount); ++type)
    obj_name_lookup[GetObjectTypeName(static_cast<ObjectType>(type)).toLower()] = static_cast<ObjectType>(type);
}

ObjectType Importer::ImportDataEosShowControl::GetObjectNameType(const QString& name) const
{
  ObjectNameLookup::const_iterator i = obj_name_lookup.find(name.toLower());
  if (i == obj_name_lookup.end())
    return ObjectType::kInvalid;

  return i->second;
}

bool Importer::ImportEosEffect(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error)
{
  ImportDataEosEffectList data;
  qsizetype line_start = 0;
  for (;;)
  {
    qsizetype n = contents.indexOf(QLatin1Char('\n'), line_start);
    if (n < 0)
    {
      ImportLineEosEffect(contents.mid(line_start), data);
      break;
    }

    ImportLineEosEffect(contents.mid(line_start, n - line_start), data);
    line_start = n + 1;
  }

  // remove empty effects
  for (EffectList::iterator effect_iter = data.effects.begin(); effect_iter != data.effects.end();)
  {
    if (effect_iter->steps.empty() || effect_iter->duration <= Time(0))
      effect_iter = data.effects.erase(effect_iter);
    else
      ++effect_iter;
  }

  CmdGroup group;
  ImportTargets new_targets;
  bool add_new_seq = false;

  for (EffectList::const_iterator effect_iter = data.effects.begin(); effect_iter != data.effects.end(); ++effect_iter)
  {
    Time event_time = options.offset;
    TrackList new_tracks;
    SequenceObject::BookmarkList new_bookmarks;

    Time seq_duration;
    if (!add_new_seq)
      seq_duration = seq.GetDuration();

    const Effect& effect = *effect_iter;
    for (StepList::const_iterator step_iter = effect.steps.begin(); step_iter != effect.steps.end(); ++step_iter)
    {
      const EffectStep& step = *step_iter;
      if (!step.params.empty())
      {
        for (StepChanList::const_iterator chan_iter = step.chans.begin(); chan_iter != step.chans.end(); ++chan_iter)
        {
          // add target
          ObjectKey target(ObjectType::kChannelTarget);
          target.SetId(new_targets.Add(target.GetType(), *chan_iter, group));

          // build keyframes
          Keyframe start_keyframe;
          start_keyframe.SetType(ValueType::kFade);
          start_keyframe.SetValue(step.start_value);

          Keyframe end_keyframe;
          end_keyframe.SetType(ValueType::kFade);
          end_keyframe.SetValue(step.end_value);

          Animation::KeyframeList keyframes;
          keyframes[Time(0)] = start_keyframe;
          keyframes[step.duration] = end_keyframe;

          // add animations
          EventObject::AnimationList animations;
          animations.resize(step.params.size());
          for (size_t anim_index = 0; anim_index < animations.size(); ++anim_index)
          {
            QString osc = QLatin1String("/param/");
            EffectFixLib::const_iterator fix_iter = data.fix_lib.find(step.params[anim_index]);
            if (fix_iter == data.fix_lib.end())
              osc += QString::number(step.params[anim_index]);
            else
              osc += fix_iter->second;

            animations[anim_index].SetOsc(osc);
            animations[anim_index].SetKeyframes(keyframes);
          }

          // add event
          EventObject event;
          event.SetTarget(target);
          event.SetAnimations(animations);
          group.Add(Cmd(event));

          // add event to track
          TrackObject::Event track_event;
          track_event.id = event.GetId();
          std::optional<TimeRange> range = event.GetTimeRange();
          if (range.has_value())
            track_event.duration = std::max(Time(1), range.value().end);
          else
            track_event.duration = Time::ForSeconds(1);

          if (options.separate_tracks || new_tracks.empty() || !new_tracks.back().InsertEvent(event_time, track_event, /*allow_modifications*/ false))
          {
            TrackObject track;
            track.SetColor(track.DefaultColor());
            track.SetName(GetObjectTypeName(ObjectType::kChannelTarget, TextFormat::kTranslated) + QLatin1Char(' ') + chan_iter->ToString());
            if (track.InsertEvent(event_time, track_event, /*allow_modifications*/ false))
              new_tracks.push_back(track);
          }

          seq_duration = qMax(seq_duration, event_time + track_event.duration);

          // add bookmark
          if (options.boomarks != BookmarkOption::kNone)
          {
            Bookmark bookmark;
            bookmark.SetPause(options.boomarks == BookmarkOption::kStop);
            for (Animation::KeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
            {
              const Time& t = keyframe_iter->first;
              new_bookmarks[event_time + t] = bookmark;
            }
          }
        }
      }

      event_time += step.follow;
    }

    // add tracks
    ObjectKeyList tracks;
    if (!add_new_seq)
      tracks = seq.GetTracks();
    for (TrackList::const_iterator i = new_tracks.begin(); i != new_tracks.end(); ++i)
    {
      tracks.Add(i->GetKey());
      group.Add(Cmd(*i));
    }

    QString name = effect.id.ToString();
    if (!effect.name.isEmpty())
    {
      if (!name.isEmpty())
        name += QLatin1Char(' ');

      name += effect.name;
    }

    if (add_new_seq)
    {
      SequenceObject new_seq;
      new_seq.SetDefaults();
      new_seq.SetName(name);
      new_seq.SetTracks(tracks);
      new_seq.SetBookmarks(new_bookmarks);
      new_seq.SetDuration(seq_duration);
      group.Add(Cmd(new_seq));
    }
    else
    {
      Cmd cmd(seq.GetKey());
      if (seq.GetTracks().IsEmpty())
        SequenceObject::WriteName(name, cmd.json());

      SequenceObject::WriteTracks(tracks, cmd.json());

      // add new bookmarks
      if (!new_bookmarks.empty())
      {
        SequenceObject::BookmarkList bookmarks = seq.GetBookmarks();
        for (SequenceObject::BookmarkList::const_iterator i = new_bookmarks.begin(); i != new_bookmarks.end(); ++i)
          bookmarks[i->first] = i->second;
        SequenceObject::WriteBookmarks(bookmarks, cmd.json());
      }

      // expand duration if necessary
      if (seq_duration > seq.GetDuration())
        SequenceObject::WriteDuration(seq_duration, cmd.json());

      group.Add(cmd);

      add_new_seq = true;
    }
  }

  if (group.empty())
  {
    error = qApp->tr("nothing to import");
    return false;
  }

  group.SetText(qApp->tr("Import %1").arg(NativePath(path)));

  FLOWDB.Submit(group);
  return true;
}

void Importer::ImportLineEosEffect(const QString& line, ImportDataEosEffectList& data)
{
  QStringList parts = line.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
  if (parts.size() < 2)
    return;

  if (parts[0].compare(QLatin1String("$ParamType"), Qt::CaseInsensitive) == 0)
  {
    data.in_progress = false;  // non-effect data

    if (parts.size() > 3)
      data.fix_lib.insert(std::make_pair(parts[1].toUInt(), parts[3]));
  }
  else if (parts[0].compare(QLatin1String("$Effect"), Qt::CaseInsensitive) == 0)
  {
    // new effect
    data.effects.push_back(Effect());
    data.effects.back().id.FromString(parts[1]);
    data.in_progress = true;
  }
  else if (parts[0].compare(QLatin1String("Text"), Qt::CaseInsensitive) == 0)
  {
    if (data.in_progress && !data.effects.empty())
      data.effects.back().name = parts[1];
  }
  else if (parts[0].compare(QLatin1String("$$Step"), Qt::CaseInsensitive) == 0)
  {
    if (data.in_progress && !data.effects.empty() && parts.size() > 7)
    {
      EffectStep step;
      step.id.FromString(parts[1]);
      step.follow = Time::ForSeconds(parts[2].toDouble());
      step.duration = Time::ForSeconds(parts[5].toDouble());
      step.end_value = parts[6].toFloat();
      step.end_value = parts[7].toFloat();
      data.effects.back().steps.push_back(step);
      data.effects.back().duration += step.duration;
    }
  }
  else if (parts[0].compare(QLatin1String("$$ChanList"), Qt::CaseInsensitive) == 0)
  {
    if (data.in_progress && !data.effects.empty() && !data.effects.back().steps.empty())
    {
      for (int i = 1; i < parts.size(); ++i)
        data.effects.back().steps.back().chans.push_back(DecimalSequence(parts[i]));
    }
  }
  else if (parts[0].compare(QLatin1String("$$ParamList"), Qt::CaseInsensitive) == 0)
  {
    if (data.in_progress && !data.effects.empty() && !data.effects.back().steps.empty())
    {
      for (int i = 1; i < parts.size(); ++i)
        data.effects.back().steps.back().params.push_back(parts[i].toUInt());
    }
  }
  else if (data.in_progress && parts[0].size() > 1 && parts[0][0] == QLatin1Char('$') && parts[0][1] != QLatin1Char('$'))
    data.in_progress = false;  // non-effect
}

bool Importer::ImportEosCueList(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error)
{
  ImportDataEosCueList data;
  qsizetype line_start = 0;
  for (;;)
  {
    qsizetype n = contents.indexOf(QLatin1Char('\n'), line_start);
    if (n < 0)
    {
      ImportLineEosCueList(contents.mid(line_start), data);
      break;
    }

    ImportLineEosCueList(contents.mid(line_start, n - line_start), data);
    line_start = n + 1;
  }

  CmdGroup group;
  ImportTargets new_targets;
  bool add_new_seq = false;

  for (CueStackList::const_iterator stack_iter = data.stacks.begin(); stack_iter != data.stacks.end(); ++stack_iter)
  {
    Time cue_time = options.offset;
    CueEventList cue_events;

    const DecimalSequence& cue_list_number = stack_iter->first;
    const CueStack& cue_stack = stack_iter->second;
    for (CueList::const_iterator cue_iter = cue_stack.cues.begin(); cue_iter != cue_stack.cues.end(); ++cue_iter)
    {
      const DecimalSequence& cue_number = cue_iter->first;
      const Cue& cue = cue_iter->second;
      for (CuePartList::const_iterator part_iter = cue.parts.begin(); part_iter != cue.parts.end(); ++part_iter)
      {
        const DecimalSequence& part_number = part_iter->first;
        const CuePart& part = part_iter->second;
        cue_time += std::max(Time(1), part.duration);
        AddCueEvent(cue_time, cue_list_number, cue_number, part_number, data.levels, cue_events);
      }
    }

    if (cue_events.empty())
      continue;  // no cue events

    Time seq_duration;
    if (!add_new_seq)
      seq_duration = seq.GetDuration();

    TrackList new_tracks;
    SequenceObject::BookmarkList new_bookmarks;

    for (CueEventList::const_iterator event_iter = cue_events.begin(); event_iter != cue_events.end(); ++event_iter)
    {
      const Time& event_time = event_iter->first;
      const CueEvent& cue_event = event_iter->second;
      for (ChanEventList::const_iterator chan_iter = cue_event.chans.begin(); chan_iter != cue_event.chans.end(); ++chan_iter)
      {
        const DecimalSequence& chan_number = chan_iter->first;
        const ParamKeyframeList& keyframes = chan_iter->second;

        // add target
        ObjectKey target(ObjectType::kChannelTarget);
        target.SetId(new_targets.Add(target.GetType(), chan_number, group));

        // add animations
        EventObject::AnimationList animations;
        for (ParamKeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
        {
          const Time& t = keyframe_iter->first;
          const ParamList& params = keyframe_iter->second;
          for (size_t index = 0; index < params.size(); ++index)
          {
            QString osc = QLatin1String("/param/") + params[index].name;
            Animation* anim = EventObject::FindAnimationForOsc(osc, animations);
            if (!anim)
            {
              animations.push_back(Animation());
              anim = &animations.back();
              anim->SetOsc(osc);
            }

            Keyframe keyframe;
            keyframe.SetType(ValueType::kFade);
            keyframe.SetValue(params[index].value);
            anim->InsertKeyframe(t, keyframe);
          }
        }

        // add event
        EventObject event;
        event.SetTarget(target);
        event.SetAnimations(animations);
        group.Add(Cmd(event));

        // add event to track
        TrackObject::Event track_event;
        track_event.id = event.GetId();
        std::optional<TimeRange> range = event.GetTimeRange();
        if (range.has_value())
          track_event.duration = std::max(Time(1), range.value().end);
        else
          track_event.duration = Time::ForSeconds(1);

        Time insert_time = event_time;
        if (options.separate_tracks || new_tracks.empty() || !new_tracks.back().InsertEvent(insert_time, track_event, /*allow_modifications*/ false))
        {
          TrackObject track;
          track.SetColor(track.DefaultColor());
          track.SetName(data.GetTrackName(cue_event));
          if (track.InsertEvent(insert_time, track_event, /*allow_modifications*/ false))
            new_tracks.push_back(track);
        }

        seq_duration = qMax(seq_duration, insert_time + track_event.duration);

        // add bookmark
        if (options.boomarks != BookmarkOption::kNone)
        {
          Bookmark bookmark;
          bookmark.SetPause(options.boomarks == BookmarkOption::kStop);
          for (ParamKeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
          {
            const Time& t = keyframe_iter->first;
            new_bookmarks[insert_time + t] = bookmark;
          }
        }
      }
    }

    // add tracks
    ObjectKeyList tracks;
    if (!add_new_seq)
      tracks = seq.GetTracks();
    for (TrackList::const_iterator i = new_tracks.begin(); i != new_tracks.end(); ++i)
    {
      tracks.Add(i->GetKey());
      group.Add(Cmd(*i));
    }

    QString name = cue_list_number.ToString();
    if (!cue_stack.name.isEmpty())
    {
      if (!name.isEmpty())
        name += QLatin1Char(' ');

      name += cue_stack.name;
    }

    if (add_new_seq)
    {
      SequenceObject new_seq;
      new_seq.SetDefaults();
      new_seq.SetName(name);
      new_seq.SetTracks(tracks);
      new_seq.SetBookmarks(new_bookmarks);
      new_seq.SetDuration(seq_duration);
      group.Add(Cmd(new_seq));
    }
    else
    {
      Cmd cmd(seq.GetKey());
      if (seq.GetTracks().IsEmpty())
        SequenceObject::WriteName(name, cmd.json());

      SequenceObject::WriteTracks(tracks, cmd.json());

      // add new bookmarks
      if (!new_bookmarks.empty())
      {
        SequenceObject::BookmarkList bookmarks = seq.GetBookmarks();
        for (SequenceObject::BookmarkList::const_iterator i = new_bookmarks.begin(); i != new_bookmarks.end(); ++i)
          bookmarks[i->first] = i->second;
        SequenceObject::WriteBookmarks(bookmarks, cmd.json());
      }

      // expand duration if necessary
      if (seq_duration > seq.GetDuration())
        SequenceObject::WriteDuration(seq_duration, cmd.json());

      group.Add(cmd);

      add_new_seq = true;
    }
  }

  if (group.empty())
  {
    error = qApp->tr("nothing to import");
    return false;
  }

  group.SetText(qApp->tr("Import %1").arg(NativePath(path)));

  FLOWDB.Submit(group);
  return true;
}

void Importer::AddCueEvent(const Time& t, const DecimalSequence& cue_list, const DecimalSequence& cue, const DecimalSequence& part, const CueStackLevelsList& levels, CueEventList& cue_events)
{
  // find levels for this cue list
  CueStackLevelsList::const_iterator stack_levels_iter = levels.find(cue_list);
  if (stack_levels_iter == levels.end())
    return;

  // find levels for this cue
  const CueLevelsList& cue_stack_levels = stack_levels_iter->second;
  CueLevelsList::const_iterator cue_levels_iter = cue_stack_levels.find(cue);
  if (cue_levels_iter == cue_stack_levels.end())
    return;

  // find levels for this cue part
  const CuePartLevelsList& cue_levels = cue_levels_iter->second;
  CuePartLevelsList::const_iterator part_levels_iter = cue_levels.find(part);
  if (part_levels_iter == cue_levels.end())
    return;

  // add events for all channels & params in this cue part
  const ChanList& chan_levels = part_levels_iter->second;
  for (ChanList::const_iterator chan_iter = chan_levels.begin(); chan_iter != chan_levels.end(); ++chan_iter)
  {
    const DecimalSequence& chan_number = chan_iter->first;
    const ParamList& chan_params = chan_iter->second;

    // find this chan in cue_event
    Time event_time = t;
    ParamKeyframeList* param_events = nullptr;
    for (CueEventList::iterator event_iter = cue_events.begin(); event_iter != cue_events.end(); ++event_iter)
    {
      CueEvent& cue_event = event_iter->second;
      ChanEventList::iterator chan_event_iter = cue_event.chans.find(chan_number);
      if (chan_event_iter != cue_event.chans.end())
      {
        event_time = event_iter->first;
        param_events = &chan_event_iter->second;
        break;
      }
    }

    if (!param_events)
    {
      CueEvent& cue_event = cue_events.insert(std::make_pair(t, CueEvent())).first->second;
      cue_event.cue_list = cue_list;
      cue_event.cue = cue;
      cue_event.part = part;
      param_events = &cue_event.chans.insert(std::make_pair(chan_number, ParamKeyframeList())).first->second;
    }

    ParamList& new_params = param_events->insert(std::make_pair(t - event_time, ParamList())).first->second;
    AddParams(chan_params, new_params);
  }
}

void Importer::ImportLineEosCueList(const QString& line, ImportDataEosCueList& data)
{
  QStringList parts = line.split(QLatin1Char(','));
  if (parts.size() < 1)
    return;

  QString section = parts[0].trimmed();
  if (section.compare(QStringLiteral("START_LEVELS"), Qt::CaseInsensitive) == 0)
  {
    data.state = ImportDataEosCueList::State::kLevels;
    return;
  }
  else if (section.compare(QStringLiteral("START_TARGETS"), Qt::CaseInsensitive) == 0)
  {
    data.state = ImportDataEosCueList::State::kCues;
    return;
  }
  else if (section.compare(QStringLiteral("END_LEVELS"), Qt::CaseInsensitive) == 0 || section.compare(QStringLiteral("END_TARGETS"), Qt::CaseInsensitive) == 0)
  {
    data.state = ImportDataEosCueList::State::kNone;
    return;
  }

  switch (data.state)
  {
    case ImportDataEosCueList::State::kLevels:
    {
      if (parts.size() > 8)
        data.AddLevel(/*type*/ section.toInt(), /*type_text*/ parts[1].trimmed(), /*cue_list*/ parts[2].trimmed(), /*cue*/ parts[3].trimmed(), /*part*/ parts[4].trimmed(), /*chan*/ parts[5].trimmed(),
                      /*param*/ parts[7],
                      /*value*/ parts[8].trimmed());
    }
    break;

    case ImportDataEosCueList::State::kCues:
    {
      if (parts.size() > 17)
        data.AddCue(/*type*/ section.toInt(), /*type_text*/ parts[1].trimmed(), /*cue_list*/ parts[2].trimmed(), /*cue*/ parts[3].trimmed(), /*part*/ parts[5].trimmed(), /*name*/ parts[6],
                    /*duration*/ parts[17].trimmed());
    }
    break;
  }
}

void Importer::ImportDataEosCueList::AddLevel(int type, const QString& type_text, const QString& cue_list, const QString& cue, const QString& part, const QString& chan, const QString& param,
                                              const QString& value)
{
  if (type != 1 || type_text.compare(QLatin1String("Cue"), Qt::CaseInsensitive) != 0)
    return;  // not a cue level

  CueLevelsList& new_list = levels.insert(std::make_pair(DecimalSequence(cue_list), CueLevelsList())).first->second;
  CuePartLevelsList& new_cue = new_list.insert(std::make_pair(DecimalSequence(cue), CuePartLevelsList())).first->second;
  ChanList& new_chans = new_cue.insert(std::make_pair(DecimalSequence(part), ChanList())).first->second;
  ParamList& new_params = new_chans.insert(std::make_pair(DecimalSequence(chan), ParamList())).first->second;
  AddParam({param, value.toFloat()}, new_params);
}

void Importer::ImportDataEosCueList::AddCue(int type, const QString& type_text, const QString& cue_list, const QString& cue, const QString& part, const QString& name, const QString& duration)
{
  if (type == 15 && type_text.compare(QLatin1String("Cue_List"), Qt::CaseInsensitive) == 0)
  {
    // cue stack
    CueStack& new_stack = stacks.insert(std::make_pair(DecimalSequence(cue), CueStack())).first->second;
    if (new_stack.name.isEmpty())
      new_stack.name = name;
  }
  else if (type == 1 && type_text.compare(QLatin1String("Cue"), Qt::CaseInsensitive) == 0)
  {
    // cue
    CueStack& new_stack = stacks.insert(std::make_pair(DecimalSequence(cue_list), CueStack())).first->second;
    Cue& new_cue = new_stack.cues.insert(std::make_pair(DecimalSequence(cue), Cue())).first->second;
    CuePart& new_part = new_cue.parts.insert(std::make_pair(DecimalSequence(part), CuePart())).first->second;
    new_part.name = name;
    new_part.duration = Time::StringToTime(duration);
    if (!name.isEmpty())
    {
      if (new_part.name.isEmpty())
        new_part.name = name;
      if (new_cue.name.isEmpty())
        new_cue.name = name;
      if (new_stack.name.isEmpty())
        new_stack.name = name;
    }
  }
}

QString Importer::ImportDataEosCueList::GetTrackName(const CueEvent& cue_event) const
{
  QString name;

  CueStackList::const_iterator stack_iter = stacks.find(cue_event.cue_list);
  if (stack_iter != stacks.end())
  {
    const CueStack& cue_stack = stack_iter->second;
    CueList::const_iterator cue_iter = cue_stack.cues.find(cue_event.cue);
    if (cue_iter != cue_stack.cues.end())
    {
      const Cue& cue = cue_iter->second;
      name = cue_event.cue.ToString();

      CuePartList::const_iterator part_iter = cue.parts.find(cue_event.part);
      if (part_iter != cue.parts.end())
      {
        const CuePart& part = part_iter->second;

        QString part_name = cue_event.part.ToString();
        if (!part_name.isEmpty())
          name += QLatin1Char('.') + part_name;

        if (!part.name.isEmpty())
        {
          if (!name.isEmpty())
            name += QLatin1Char(' ');

          name += part.name;
        }
        else if (!cue.name.isEmpty())
        {
          if (!name.isEmpty())
            name += QLatin1Char(' ');

          name += cue.name;
        }
      }
      else if (!cue.name.isEmpty())
      {
        if (!name.isEmpty())
          name += QLatin1Char(' ');

        name += cue.name;
      }
    }
  }

  if (name.isEmpty())
    name = qApp->tr("New Track");

  return name;
}

void Importer::AddParams(const ParamList& add, ParamList& params)
{
  for (size_t i = 0; i < add.size(); ++i)
    AddParam(add[i], params);
}

void Importer::AddParam(const Param& param, ParamList& params)
{
  // handle duplicates
  for (size_t i = 0; i < params.size(); ++i)
  {
    if (params[i].name == param.name)
    {
      params[i].value = param.value;
      return;
    }
  }

  params.push_back(param);
}
}  // namespace flow
