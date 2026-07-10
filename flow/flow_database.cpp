#include "flow_database.h"
#include "flow_database_sync.h"
#include "flow_selection_object.h"
#include "flow_assert.h"
#include "flow_sequence_object.h"
#include "flow_selection_object.h"
#include "flow_target_object.h"
#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_settings_object.h"
#include "flow_runtime_object.h"
#include "flow_audio_object.h"
#include "flow_app_version.h"
#include "etc_compiler.h"

#include "flow_leak_detector.h"

// #define DIAGNOSTIC_DUMP 1

namespace flow
{
void DatabaseCallbacks::DatabaseCallback_Changed(const ObjectKeyList& /*keys*/) {}
void DatabaseCallbacks::DatabaseCallback_ChangedImmediate(const ObjectKey& /*key*/) {}
void DatabaseSyncCallbacks::DatabaseSyncCallback_Op(const DatabaseOp& /*op*/) {}

void Database::Undo::clear()
{
  stack.clear();
  index = saved = -1;
}

Database::Database(bool engine)
  : engine_(engine)
{
}

void Database::Init()
{
  AddStockObjects(/*add_default_objects*/ true);
  dirty_.Clear();
}

void Database::Clear()
{
  TypeDictionary temp;
  temp.swap(types_);
  types_.clear();

  for (TypeDictionary::const_iterator type_iter = temp.begin(); type_iter != temp.end(); ++type_iter)
  {
    const std::shared_ptr<ObjectDictionary>& obj_dict = type_iter->second;
    for (ObjectDictionary::const_iterator obj_iter = obj_dict->begin(); obj_iter != obj_dict->end(); ++obj_iter)
      OnChanged(obj_iter->second->GetKey());
  }
}

void Database::Dump()
{
  static uint64_t count = 0;
  Json json;
  ToJson(json);
  qDebug().noquote() << QStringLiteral("--- DUMP %1 ---\n").arg(++count) << QJsonDocument(json.objConst()).toJson(QJsonDocument::Indented);
}

void Database::AddStockObjects(bool add_default_objects)
{
  std::shared_ptr<RuntimeObject> runtime = std::make_shared<RuntimeObject>();
  std::shared_ptr<SettingsObject> settings = std::make_shared<SettingsObject>();

  if (add_default_objects && !engine_)
  {
    QSettings defaults;

    runtime->FromDefaults(defaults);
    SendSyncNotification(DatabaseOp(Cmd(*runtime)));

    settings->FromDefaults(defaults);
    SendSyncNotification(DatabaseOp(Cmd(*settings)));
  }

  Add(runtime, /*allow_stock*/ true);
  Add(settings, /*allow_stock*/ true);
  Add(std::make_shared<EngineObject>(ObjectType::kEngine), /*allow_stock*/ true);
  Add(std::make_shared<SelectionObject>(), /*allow_stock*/ true);

  if (add_default_objects)
  {
    std::shared_ptr<SequenceObject> seq = std::make_shared<SequenceObject>();
    seq->SetDefaults();
    seq->SetId(QUuid());
    Add(seq);

    std::shared_ptr<EngineObject> matrix = std::make_shared<EngineObject>(ObjectType::kMatrixEngine);
    matrix->SetDefaults();
    matrix->SetId(QUuid());
    matrix->SetSequence(seq->GetId());
    Add(matrix);

    std::shared_ptr<TargetObject> chan = std::make_shared<TargetObject>(ObjectType::kChannelTarget);
    chan->SetNumber(DecimalSequence(1));
    chan->SetDefaults();
    chan->SetId(QUuid());
    Add(chan);

    std::shared_ptr<TargetObject> group = std::make_shared<TargetObject>(ObjectType::kGroupTarget);
    group->SetNumber(DecimalSequence(1));
    group->SetDefaults();
    group->SetId(QUuid());
    Add(group);

    std::shared_ptr<TargetObject> sub = std::make_shared<TargetObject>(ObjectType::kSubTarget);
    sub->SetNumber(DecimalSequence(1));
    sub->SetDefaults();
    sub->SetId(QUuid());
    Add(sub);

    std::shared_ptr<TargetObject> macro = std::make_shared<TargetObject>(ObjectType::kMacroTarget);
    macro->SetNumber(DecimalSequence(1));
    macro->SetDefaults();
    macro->SetId(QUuid());
    Add(macro);

    std::shared_ptr<TargetObject> cue = std::make_shared<TargetObject>(ObjectType::kCueTarget);
    cue->SetNumber(DecimalSequence(1));
    cue->SetDefaults();
    cue->SetId(QUuid());
    Add(cue);

    std::shared_ptr<TargetObject> custom = std::make_shared<TargetObject>(ObjectType::kCustomTarget);
    custom->SetNumber(DecimalSequence(1));
    custom->SetDefaults();
    custom->SetId(QUuid());
    Add(custom);
  }
}

std::shared_ptr<Object> Database::CreateObject(ObjectType type)
{
  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case ObjectType::kSelection: return std::make_shared<SelectionObject>();
    case ObjectType::kSequence: return std::make_shared<SequenceObject>();
    case ObjectType::kTrack: return std::make_shared<TrackObject>();
    case ObjectType::kEvent: return std::make_shared<EventObject>();
    case ObjectType::kSettings: return std::make_shared<SettingsObject>();
    case ObjectType::kRuntime: return std::make_shared<RuntimeObject>();
    case ObjectType::kAudio: return std::make_shared<AudioObject>();

    case ObjectType::kChannelTarget:
    case ObjectType::kGroupTarget:
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget:
    case ObjectType::kCustomTarget: return std::make_shared<TargetObject>(type);

    case ObjectType::kEngine:
    case ObjectType::kMatrixEngine: return std::make_shared<EngineObject>(type);

    case ObjectType::kCount:
    case ObjectType::kInvalid: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return nullptr;
}

void Database::SortObjectList(std::shared_ptr<const ObjectDictionary> dict, SortedObjectList& sorted)
{
  sorted.clear();

  if (!dict)
    return;

  for (ObjectDictionary::const_iterator i = dict->begin(); i != dict->end(); ++i)
  {
    const std::shared_ptr<const Object>& obj = i->second;
    sorted.insert(std::make_pair(obj->GetIndex(), obj));
  }
}

bool Database::Add(std::shared_ptr<Object> obj, bool allow_stock /*= false*/)
{
  if (!obj)
    return false;

  ObjectKey key = obj->GetKey();

  TypeDictionary::iterator type_iter = types_.find(key.GetType());
  if (type_iter == types_.end())
  {
    // new type
    if (!allow_stock && IsStockObject(key.GetType()))
    {
      FLOWASSERTFAIL("add stock object type not allowed");
      return false;
    }

    std::shared_ptr<ObjectDictionary> dict = std::make_shared<ObjectDictionary>();
    (*dict)[obj->GetId()] = obj;
    types_[key.GetType()] = dict;
  }
  else
  {
    std::shared_ptr<ObjectDictionary>& dict = type_iter->second;
    ObjectDictionary::iterator dict_iter = dict->find(key.GetId());
    if (dict_iter == dict->end())
    {
      // new object
      if (!allow_stock && IsStockObject(key.GetType()))
        return false;

      (*dict)[key.GetId()] = obj;
    }
    else
    {
      // existing object
      if ((*dict_iter->second) == *obj)
        return false;  // no change

      dict_iter->second = obj;
    }
  }

  OnChanged(key);
  return true;
}

bool Database::Remove(const ObjectKey& key, Json* delta, bool allow_stock /*= false*/)
{
  TypeDictionary::iterator type_iter = types_.find(key.GetType());
  if (type_iter == types_.end())
    return false;  // no such type

  std::shared_ptr<ObjectDictionary>& dict = type_iter->second;
  ObjectDictionary::iterator dict_iter = dict->find(key.GetId());
  if (dict_iter == dict->end())
    return false;  // no such object

  if (!allow_stock && IsStockObject(key.GetType()))
  {
    FLOWASSERTFAIL("add stock object type not allowed");
    return false;
  }

  if (delta)
    dict_iter->second->ToJson(*delta);

  dict->erase(dict_iter);
  OnChanged(key);
  return true;
}

void Database::RemoveReferences(const ObjectKey& key, CmdGroup* group)
{
  if (!group)
    return;

  switch (key.GetType())
  {
    case ObjectType::kSequence:
    {
      // remove matrix engine for sequence
      std::shared_ptr<const Database::ObjectDictionary> engines = FindMatrixEngines();
      if (engines)
      {
        for (Database::ObjectDictionary::const_iterator engine_iter = engines->begin(); engine_iter != engines->end(); ++engine_iter)
        {
          std::shared_ptr<const EngineObject> engine = std::static_pointer_cast<const EngineObject>(engine_iter->second);

          if (engine->GetSequence() == key.GetId())
            group->Add(Cmd(engine->GetKey()));
        }
      }
    }
      Q_FALLTHROUGH();

    case ObjectType::kChannelTarget:
    case ObjectType::kGroupTarget:
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget:
    case ObjectType::kCustomTarget:
    {
      // remove object from all track events
      std::shared_ptr<const Database::ObjectDictionary> tracks = FindTracks();
      if (tracks)
      {
        for (Database::ObjectDictionary::const_iterator track_iter = tracks->begin(); track_iter != tracks->end(); ++track_iter)
        {
          std::shared_ptr<const TrackObject> track = std::static_pointer_cast<const TrackObject>(track_iter->second);

          const TrackObject::EventList& events = track->GetEventList();
          std::optional<TrackObject::EventList> new_events;

          for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
          {
            std::shared_ptr<const EventObject> event = FindEvent(event_iter->second.id);
            if (event && event->GetTarget() != key)
              continue;

            if (!new_events.has_value())
              new_events = events;

            TrackObject::RemoveEvent(event->GetId(), new_events.value());
          }

          if (!new_events.has_value())
            continue;

          Cmd cmd(track->GetKey());
          TrackObject::WriteEventList(new_events.value(), cmd.json());
          group->Add(cmd);
        }
      }
    }
    break;

    case ObjectType::kTrack:
    {
      // remove track from all sequences
      std::shared_ptr<const Database::ObjectDictionary> seqs = FindSequences();
      if (seqs)
      {
        for (Database::ObjectDictionary::const_iterator seq_iter = seqs->begin(); seq_iter != seqs->end(); ++seq_iter)
        {
          std::shared_ptr<const SequenceObject> seq = std::static_pointer_cast<const SequenceObject>(seq_iter->second);
          const ObjectKeyList& tracks = seq->GetTracks();
          if (!tracks.Contains(key))
            continue;

          ObjectKeyList new_tracks = tracks;
          new_tracks.Remove(key);
          Cmd cmd(seq->GetKey());
          SequenceObject::WriteTracks(new_tracks, cmd.json());
          group->Add(cmd);
        }
      }

      // remove all events from track
      std::shared_ptr<const TrackObject> track = FindTrack(key.GetId());
      if (track)
      {
        const TrackObject::EventList& events = track->GetEventList();
        for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
          group->Add(Cmd(ObjectKey(ObjectType::kEvent, event_iter->second.id)));
      }
    }
    break;

    default: break;
  }
}

void Database::Subscribe(DatabaseCallbacks* callbacks, ObjectType type, bool batched /*= true*/)
{
  if (!callbacks || type == ObjectType::kInvalid)
    return;

  Subscription sub;
  sub.enabled = true;
  sub.callbacks = callbacks;
  sub.type = type;
  sub.batched = batched;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::Unsubscribe(DatabaseCallbacks* callbacks)
{
  if (!callbacks)
    return;

  Subscription sub;
  sub.enabled = false;
  sub.callbacks = callbacks;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::Unsubscribe(DatabaseCallbacks* callbacks, ObjectType type)
{
  Subscription sub;
  sub.enabled = false;
  sub.callbacks = callbacks;
  sub.type = type;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::Unsubscribe(DatabaseCallbacks* callbacks, ObjectType type, bool batched)
{
  Subscription sub;
  sub.enabled = false;
  sub.callbacks = callbacks;
  sub.type = type;
  sub.batched = batched;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::Subscribe(DatabaseSyncCallbacks* callbacks)
{
  if (!callbacks)
    return;

  Subscription sub;
  sub.enabled = true;
  sub.sync_callbacks = callbacks;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::Unsubscribe(DatabaseSyncCallbacks* callbacks)
{
  Subscription sub;
  sub.enabled = false;
  sub.sync_callbacks = callbacks;
  subscriptions_.push_back(sub);
  UpdateSubscriptions();
}

void Database::UpdateSubscriptions()
{
  if (subscriptions_paused_)
    return;

  for (SubscriptionList::const_iterator sub_iter = subscriptions_.begin(); sub_iter != subscriptions_.end(); ++sub_iter)
  {
    const Subscription& sub = *sub_iter;

    // subscribe or unsubscribe?
    if (sub.enabled)
    {
      if (sub.sync_callbacks)
      {
        callbacks_.sync.insert(sub.sync_callbacks);
      }
      else if (sub.batched.value_or(true))
      {
        // subscribe batched
        BatchedCallbacks::iterator batched_iter = callbacks_.batched.find(sub.callbacks);
        if (batched_iter == callbacks_.batched.end())
        {
          // new callback
          ObjectTypeSet type_set;
          type_set.insert(sub.type.value());
          callbacks_.batched[sub.callbacks] = type_set;
        }
        else
          batched_iter->second.insert(sub.type.value());  // new type for existing callback
      }
      else
      {
        // subscribe immediate
        ImmediateCallbacks::iterator immediate_iter = callbacks_.immediate.find(sub.type.value());
        if (immediate_iter == callbacks_.immediate.end())
        {
          // new type
          CallbacksSet callback_set;
          callback_set.insert(sub.callbacks);
          callbacks_.immediate[sub.type.value()] = callback_set;
        }
        else
          immediate_iter->second.insert(sub.callbacks);  // new callback for existing type
      }
    }
    else if (sub.sync_callbacks)
    {
      callbacks_.sync.erase(sub.sync_callbacks);
    }
    else if (sub.type.has_value())
    {
      if (sub.batched.value_or(true))
      {
        // unsubscribe batched type
        BatchedCallbacks::iterator batched_iter = callbacks_.batched.find(sub.callbacks);
        if (batched_iter == callbacks_.batched.end())
          continue;

        batched_iter->second.erase(sub.type.value());
        if (batched_iter->second.empty())
          callbacks_.batched.erase(batched_iter);
      }
      else
      {
        // unsubscribe immediate type
        ImmediateCallbacks::iterator immediate_iter = callbacks_.immediate.find(sub.type.value());
        if (immediate_iter == callbacks_.immediate.end())
          continue;

        immediate_iter->second.erase(sub.callbacks);
        if (immediate_iter->second.empty())
          callbacks_.immediate.erase(immediate_iter);
      }
    }
    else
    {
      if (sub.batched.value_or(true))
      {
        // unsubscribe batched all types
        callbacks_.batched.erase(sub.callbacks);
      }
      else
      {
        // unsubscribe immediate all types
        for (ImmediateCallbacks::iterator immediate_iter = callbacks_.immediate.begin(); immediate_iter != callbacks_.immediate.end();)
        {
          immediate_iter->second.erase(sub.callbacks);
          if (immediate_iter->second.empty())
            callbacks_.immediate.erase(immediate_iter++);
          else
            ++immediate_iter;
        }
      }
    }
  }

  subscriptions_.clear();
}

void Database::Submit(const CmdGroup& cmd, bool flush /*= false*/)
{
  cmds_.push_back(cmd);

  if (flush)
    Flush();
}

void Database::Flush()
{
  if (!cmds_.empty())
  {
    for (CmdGroupList::iterator group_iter = cmds_.begin(); group_iter != cmds_.end(); ++group_iter)
    {
      const CmdGroup& group = *group_iter;
      UndoGroup undo_group;

      CmdGroup refs;
      for (const Cmd& cmd : group.GetCmds())
        ProcessCmd(cmd, undo_group, &refs);

      while (!refs.empty())
      {
        CmdGroup next;
        for (const Cmd& cmd : refs.GetCmds())
          ProcessCmd(cmd, undo_group, &next);

        refs = next;
      }

      if (!undo_group.cmds.empty())
      {
        undo_group.text = group.GetText();
        undo_.stack.resize(static_cast<size_t>(undo_.index + 1));
        undo_.stack.push_back(undo_group);
        undo_.index = static_cast<int>(undo_.stack.size()) - 1;
      }
    }

    cmds_.clear();
    UpdateRuntime();
  }

  SendNotifications();
}

void Database::UpdateRuntime()
{
  std::shared_ptr<RuntimeObject> runtime = std::const_pointer_cast<RuntimeObject>(FindRuntime());
  if (!runtime)
    return;

  bool edited = undo_.index != undo_.saved;

  std::optional<QString> undo;
  if (undo_.index >= 0 && undo_.index < static_cast<int>(undo_.stack.size()))
  {
    const UndoGroup& group = undo_.stack[static_cast<size_t>(undo_.index)];
    undo = group.text;
  }

  std::optional<QString> redo;
  if ((undo_.index + 1) < static_cast<int>(undo_.stack.size()))
  {
    const UndoGroup& group = undo_.stack[static_cast<size_t>(undo_.index + 1)];
    redo = group.text;
  }

  if (runtime->GetEdited() == edited && runtime->GetUndo() == undo && runtime->GetRedo() == redo)
    return;

  runtime->SetEdited(edited);
  runtime->SetUndo(undo);
  runtime->SetRedo(redo);
  OnChanged(runtime->GetKey());
}

void Database::ToJson(Json& json) const
{
  QJsonArray type_array;
  for (TypeDictionary::const_iterator type_iter = types_.begin(); type_iter != types_.end(); ++type_iter)
  {
    ObjectType type = type_iter->first;
    if (!IsUndoableObject(type))
      continue;

    const std::shared_ptr<ObjectDictionary>& dict = type_iter->second;

    QJsonArray obj_array;
    for (ObjectDictionary::const_iterator obj_iter = dict->begin(); obj_iter != dict->end(); ++obj_iter)
    {
      Json json_obj;
      obj_iter->second->ToJson(json_obj);
      obj_array << json_obj.objConst();
    }

    Json json_type;
    json_type.WriteEnum(QLatin1String("type_id"), type);
    json_type.WriteString(QLatin1String("type_name"), GetObjectTypeName(type));
    json_type.WriteValue(QLatin1String("objects"), obj_array);
    type_array << json_type.objConst();
  }

  json.WriteValue(QLatin1String("types"), type_array);
  json.WriteString(QLatin1String("version"), QLatin1String(FLOW_FILEVERSION_STR));
}

void Database::FromJson(const Json& json, bool merge)
{
  QJsonValue type_array_value;
  if (!json.ReadValue(QLatin1String("types"), type_array_value))
    return;

  CmdGroup group;

  QJsonArray type_array = type_array_value.toArray();
  for (int type_index = 0; type_index < type_array.size(); ++type_index)
  {
    Json json_type(type_array[type_index].toObject());

    ObjectType type = ObjectType::kInvalid;
    if (!json_type.ReadEnum(QLatin1String("type_id"), ObjectType::kCount, ObjectType::kInvalid, type) || !IsUndoableObject(type))
      continue;

    QJsonValue obj_array_value;
    if (!json_type.ReadValue(QLatin1String("objects"), obj_array_value))
      continue;

    QJsonArray obj_array = obj_array_value.toArray();
    for (int obj_index = 0; obj_index < obj_array.size(); ++obj_index)
    {
      Json json_obj(obj_array[obj_index].toObject());

      std::shared_ptr<Object> obj = CreateObject(type);
      if (!obj)
        break;

      obj->FromJson(json_obj);
      group.Add(Cmd(*obj));
    }
  }

  if (!group.empty())
  {
    group.SetText(merge ? qApp->tr("Merge") : qApp->tr("Open"));
    Submit(group, /*flush*/ true);
  }
}

bool Database::Open(const QString& path, bool merge)
{
  QFile file(path);
  if (!file.open(QFile::ReadOnly))
    return false;

  QByteArray data = file.readAll();

  QJsonParseError parse_result;
  QJsonDocument doc = QJsonDocument::fromJson(data, &parse_result);
  if (parse_result.error != QJsonParseError::NoError)
    qWarning() << parse_result.errorString();

  if (!merge)
    Submit(Cmd(CmdType::kClear), /*flush*/ true);

  FromJson(doc.object(), merge);

  if (!merge)
  {
    undo_.clear();
    UpdateRuntime();
  }

  return true;
}

bool Database::Save(const QString& path) const
{
  QFile file(path);
  if (!file.open(QFile::WriteOnly | QFile::Truncate))
  {
    RemoveFile(path);
    if (!file.open(QFile::WriteOnly | QFile::Truncate))
      return false;  // cannot open file for writing
  }

  Json json;
  ToJson(json);
  QByteArray data = QJsonDocument(json.objConst()).toJson();
  return (file.write(data) == data.size());
}

void Database::SyncEngine(const EngineData& engine_data, const EndpointData& endpoint_data, const EngineDataList& matrix_engines)
{
  std::shared_ptr<EngineObject> engine = std::const_pointer_cast<EngineObject>(FindEngine());
  if (!engine)
    return;

  bool changed = false;
  if (engine->GetData() != engine_data)
  {
    engine->SetData(engine_data);
    changed = true;
  }

  if (engine->GetEndpointData() != endpoint_data)
  {
    engine->SetEndpointData(endpoint_data);
    changed = true;
  }

  std::shared_ptr<const ObjectDictionary> engines = FindMatrixEngines();
  if (engines)
  {
    for (ObjectDictionary::const_iterator matrix_iter = engines->begin(); matrix_iter != engines->end(); ++matrix_iter)
    {
      std::shared_ptr<EngineObject> matrix = std::static_pointer_cast<EngineObject>(matrix_iter->second);

      EngineDataList::const_iterator data_iter = matrix_engines.find(matrix->GetId());
      if (data_iter == matrix_engines.end())
      {
        EngineData empty;
        if (matrix->GetData() == empty)
          continue;

        matrix->SetData(empty);
      }
      else if (matrix->GetData() != data_iter->second)
        matrix->SetData(data_iter->second);

      OnChanged(matrix->GetKey());
    }
  }

  if (changed)
    OnChanged(engine->GetKey());
}

void Database::ProcessCmd(const Cmd& cmd, UndoGroup& undo_group, CmdGroup* refs)
{
  // engine db may only process specific commands
  if (engine_)
  {
    switch (cmd.GetType())
    {
      case CmdType::kEdit:
      case CmdType::kNew:
      case CmdType::kClear: break;  // allowed
      default: return;              // not allowed
    }
  }

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (cmd.GetType())
  {
    case CmdType::kEdit: ProcessCmdEdit(cmd, &undo_group, refs); break;
    case CmdType::kNew: ProcessCmdNew(cmd); break;
    case CmdType::kClear: ProcessCmdClear(cmd); break;
    case CmdType::kUndo: ProcessCmdUndo(cmd); break;
    case CmdType::kRedo: ProcessCmdRedo(cmd); break;
    case CmdType::kSaved: ProcessCmdSaved(cmd); break;

    case CmdType::kCount:
    case CmdType::kInvalid: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;
}

void Database::ProcessCmdEdit(const Cmd& cmd, UndoGroup* undo_group, CmdGroup* refs)
{
  if (!engine_)
    SendSyncNotification(DatabaseOp(cmd));

  if (undo_group && (engine_ || !IsUndoableObject(cmd.GetKey().GetType())))
    undo_group = nullptr;

  UndoCmd undo_cmd;
  bool added_new_obj = false;

  // remove object?
  if (cmd.jsonConst().empty())
  {
    RemoveReferences(cmd.GetKey(), refs);

    if (!Remove(cmd.GetKey(), undo_group ? &undo_cmd.delta : nullptr))
      return;
  }
  else
  {
    std::shared_ptr<Object> obj = std::const_pointer_cast<Object>(Find(cmd.GetKey()));
    if (obj == nullptr)
    {
      // add new object
      std::shared_ptr<Object> new_obj = CreateObject(cmd.GetKey().GetType());
      if (new_obj)
      {
        new_obj->SetId(cmd.GetKey().GetId());
        if (engine_ && IsEngineObject(new_obj->GetType()))
          std::reinterpret_pointer_cast<EngineObject>(new_obj)->EngineFromJson(cmd.jsonConst());  // only the engine may edit engine data
        else
          new_obj->FromJson(cmd.jsonConst());
        if (!Add(new_obj))
          return;

        added_new_obj = true;
      }
    }
    else
    {
      // edit existing object
      if (engine_ && IsEngineObject(obj->GetType()))
        std::reinterpret_pointer_cast<EngineObject>(obj)->EngineFromJson(cmd.jsonConst(), &undo_cmd.delta);  // only the engine may edit engine data
      else
        obj->FromJson(cmd.jsonConst(), &undo_cmd.delta);
      if (!undo_cmd.delta.empty())
        OnChanged(cmd.GetKey());
    }
  }

  if (undo_group && (added_new_obj || !undo_cmd.delta.objConst().empty()))
  {
    undo_cmd.cmd = cmd;
    undo_group->cmds.push_back(undo_cmd);
  }
}

void Database::ProcessCmdNew(const Cmd& cmd)
{
  if (!engine_)
    SendSyncNotification(DatabaseOp(cmd));

  Clear();
  AddStockObjects(/*add_default_objects*/ true);
  undo_.clear();
}

void Database::ProcessCmdClear(const Cmd& cmd)
{
  if (!engine_)
    SendSyncNotification(DatabaseOp(cmd));

  Clear();
  AddStockObjects(/*add_default_objects*/ false);
  undo_.clear();
}

void Database::ProcessCmdUndo(const Cmd& /*cmd*/)
{
  if (undo_.index < 0 || undo_.index >= static_cast<int>(undo_.stack.size()))
    return;

  const UndoGroup& group = undo_.stack[static_cast<size_t>(undo_.index)];
  undo_.index--;

  for (UndoCmdList::const_reverse_iterator i = group.cmds.rbegin(); i != group.cmds.rend(); ++i)
  {
    Cmd cmd(i->cmd.GetType());
    cmd.SetKey(i->cmd.GetKey());
    cmd.json() = i->delta;
    ProcessCmdEdit(cmd, /*undo_group*/ nullptr, /*refs*/ nullptr);
  }
}

void Database::ProcessCmdRedo(const Cmd& /*cmd*/)
{
  if ((undo_.index + 1) >= static_cast<int>(undo_.stack.size()))
    return;

  undo_.index++;
  const UndoGroup& group = undo_.stack[static_cast<size_t>(undo_.index)];

  for (UndoCmdList::const_iterator i = group.cmds.begin(); i != group.cmds.end(); ++i)
    ProcessCmdEdit(i->cmd, /*undo_group*/ nullptr, /*refs*/ nullptr);
}

void Database::ProcessCmdSaved(const Cmd& /*cmd*/)
{
  undo_.saved = undo_.index;
}

void Database::SendNotifications()
{
  if (dirty_.IsEmpty())
    return;

  bool paused = subscriptions_paused_;
  subscriptions_paused_ = true;

  const ObjectKeyList::TypeLookup& types = dirty_.typeLookup();
  for (BatchedCallbacks::const_iterator batched_iter = callbacks_.batched.begin(); batched_iter != callbacks_.batched.end(); ++batched_iter)
  {
    const ObjectTypeSet& callback_types = batched_iter->second;

    bool notify = false;
    for (ObjectKeyList::TypeLookup::const_iterator type_iter = types.begin(); type_iter != types.end(); ++type_iter)
    {
      if (callback_types.find(type_iter->first) != callback_types.end())
      {
        notify = true;
        break;
      }
    }

    if (notify)
      batched_iter->first->DatabaseCallback_Changed(dirty_);
  }

  dirty_.Clear();

  subscriptions_paused_ = paused;

#if defined(DIAGNOSTIC_DUMP)
  Dump();
#endif
}

void Database::SendSyncNotification(const DatabaseOp& op)
{
  for (SyncCallbacks::const_iterator i = callbacks_.sync.begin(); i != callbacks_.sync.end(); ++i)
    (*i)->DatabaseSyncCallback_Op(op);
}

void Database::OnChanged(const ObjectKey& key)
{
  bool paused = subscriptions_paused_;
  subscriptions_paused_ = true;

  // immediate
  ImmediateCallbacks::const_iterator immediate_iter = callbacks_.immediate.find(key.GetType());
  if (immediate_iter != callbacks_.immediate.end())
  {
    const CallbacksSet& callbacks_set = immediate_iter->second;
    for (CallbacksSet::const_iterator callbacks_iter = callbacks_set.begin(); callbacks_iter != callbacks_set.end(); ++callbacks_iter)
      (*callbacks_iter)->DatabaseCallback_ChangedImmediate(key);
  }

  // batched
  dirty_.Add(key);

  subscriptions_paused_ = paused;
}

std::shared_ptr<const Database::ObjectDictionary> Database::FindObjectDictionary(ObjectType type) const
{
  TypeDictionary::const_iterator i = types_.find(type);
  return ((i == types_.end()) ? nullptr : i->second);
}

std::shared_ptr<const Object> Database::FindAny(ObjectType type) const
{
  std::shared_ptr<const ObjectDictionary> dict = FindObjectDictionary(type);
  if (dict == nullptr || dict->empty())
    return nullptr;

  return dict->begin()->second;
}

std::shared_ptr<const Object> Database::Find(const ObjectKey& key) const
{
  std::shared_ptr<const ObjectDictionary> dict = FindObjectDictionary(key.GetType());
  if (dict == nullptr)
    return nullptr;

  ObjectDictionary::const_iterator i = dict->find(key.GetId());
  return ((i == dict->end()) ? nullptr : i->second);
}

std::shared_ptr<const SelectionObject> Database::FindSelection() const
{
  return std::static_pointer_cast<const SelectionObject>(FindAny(ObjectType::kSelection));
}

std::shared_ptr<const SequenceObject> Database::FindSequence(const QUuid& id) const
{
  return std::static_pointer_cast<const SequenceObject>(Find(ObjectKey(ObjectType::kSequence, id)));
}

std::shared_ptr<const SequenceObject> Database::FindSelectedSequence() const
{
  std::shared_ptr<const SelectionObject> sel = FindSelection();
  if (sel == nullptr)
    return nullptr;

  return FindSequence(sel->GetSequence());
}

std::shared_ptr<const TrackObject> Database::FindTrack(const QUuid& id) const
{
  return std::static_pointer_cast<const TrackObject>(Find(ObjectKey(ObjectType::kTrack, id)));
}

std::shared_ptr<const EventObject> Database::FindEvent(const QUuid& id) const
{
  return std::static_pointer_cast<const EventObject>(Find(ObjectKey(ObjectType::kEvent, id)));
}

std::shared_ptr<const TargetObject> Database::FindTarget(const ObjectKey& key) const
{
  return std::static_pointer_cast<const TargetObject>(Find(key));
}

std::shared_ptr<const TargetObject> Database::FindChannelTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kChannelTarget, id)));
}

std::shared_ptr<const TargetObject> Database::FindGroupTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kGroupTarget, id)));
}

std::shared_ptr<const TargetObject> Database::FindSubTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kSubTarget, id)));
}

std::shared_ptr<const TargetObject> Database::FindMacroTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kMacroTarget, id)));
}

std::shared_ptr<const TargetObject> Database::FindCueTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kCueTarget, id)));
}

std::shared_ptr<const TargetObject> Database::FindCustomTarget(const QUuid& id) const
{
  return std::static_pointer_cast<const TargetObject>(Find(ObjectKey(ObjectType::kCustomTarget, id)));
}

std::shared_ptr<const EngineObject> Database::FindMatrixEngine(const QUuid& id) const
{
  return std::static_pointer_cast<const EngineObject>(Find(ObjectKey(ObjectType::kMatrixEngine, id)));
}

std::shared_ptr<const SettingsObject> Database::FindSettings() const
{
  return std::static_pointer_cast<const SettingsObject>(FindAny(ObjectType::kSettings));
}

std::shared_ptr<const RuntimeObject> Database::FindRuntime() const
{
  return std::static_pointer_cast<const RuntimeObject>(FindAny(ObjectType::kRuntime));
}

std::shared_ptr<const EngineObject> Database::FindEngine() const
{
  return std::static_pointer_cast<const EngineObject>(FindAny(ObjectType::kEngine));
}

std::shared_ptr<const AudioObject> Database::FindAudio() const
{
  return std::static_pointer_cast<const AudioObject>(FindAny(ObjectType::kAudio));
}
}  // namespace flow
