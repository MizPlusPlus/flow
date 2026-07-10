#pragma once
#include "flow_utils.h"
#include "flow_object.h"
#include "flow_object_key.h"
#include "flow_engine_object.h"
#include "flow_cmd.h"
#include "flow_object_key_list.h"

#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <map>

namespace flow
{
class SequenceObject;
class SelectionObject;
class TargetObject;
class TrackObject;
class EventObject;
class SettingsObject;
class RuntimeObject;
class AudioObject;
struct DatabaseOp;

class DatabaseCallbacks
{
public:
  virtual void DatabaseCallback_Changed(const ObjectKeyList& keys);
  virtual void DatabaseCallback_ChangedImmediate(const ObjectKey& key);
};

class DatabaseSyncCallbacks
{
public:
  virtual void DatabaseSyncCallback_Op(const DatabaseOp& op);
};

class Database
{
public:
  typedef std::unordered_map<QUuid, std::shared_ptr<Object>, QUuidHasher> ObjectDictionary;
  typedef std::unordered_map<ObjectType, std::shared_ptr<ObjectDictionary>> TypeDictionary;
  typedef std::multimap<size_t, std::shared_ptr<const Object>> SortedObjectList;

  Database(bool engine);
  std::shared_ptr<const ObjectDictionary> FindObjectDictionary(ObjectType type) const;

  void Init();
  void Subscribe(DatabaseCallbacks* callbacks, ObjectType type, bool batched = true);
  void Unsubscribe(DatabaseCallbacks* callbacks);
  void Unsubscribe(DatabaseCallbacks* callbacks, ObjectType type);
  void Unsubscribe(DatabaseCallbacks* callbacks, ObjectType type, bool batched);

  void Subscribe(DatabaseSyncCallbacks* callbacks);
  void Unsubscribe(DatabaseSyncCallbacks* callbacks);

  void Submit(const CmdGroup& cmd, bool flush = false);
  void Flush();
  bool Open(const QString& path, bool merge);
  bool Save(const QString& path) const;
  void SyncEngine(const EngineData& engine_data, const EndpointData& endpoint_data, const EngineDataList& matrix_engines);

  static std::shared_ptr<Object> CreateObject(ObjectType type);
  static void SortObjectList(std::shared_ptr<const ObjectDictionary> dict, SortedObjectList& sorted);

  // convenience
  std::shared_ptr<const Object> FindAny(ObjectType type) const;
  std::shared_ptr<const Object> Find(const ObjectKey& key) const;
  std::shared_ptr<const ObjectDictionary> FindSequences() const { return FindObjectDictionary(ObjectType::kSequence); }
  std::shared_ptr<const ObjectDictionary> FindTracks() const { return FindObjectDictionary(ObjectType::kTrack); }
  std::shared_ptr<const ObjectDictionary> FindEvents() const { return FindObjectDictionary(ObjectType::kEvent); }
  std::shared_ptr<const ObjectDictionary> FindChannelTargets() const { return FindObjectDictionary(ObjectType::kChannelTarget); }
  std::shared_ptr<const ObjectDictionary> FindGroupTargets() const { return FindObjectDictionary(ObjectType::kGroupTarget); }
  std::shared_ptr<const ObjectDictionary> FindSubTargets() const { return FindObjectDictionary(ObjectType::kSubTarget); }
  std::shared_ptr<const ObjectDictionary> FindMacroTargets() const { return FindObjectDictionary(ObjectType::kMacroTarget); }
  std::shared_ptr<const ObjectDictionary> FindCueTargets() const { return FindObjectDictionary(ObjectType::kCueTarget); }
  std::shared_ptr<const ObjectDictionary> FindCustomTargets() const { return FindObjectDictionary(ObjectType::kCustomTarget); }
  std::shared_ptr<const ObjectDictionary> FindMatrixEngines() const { return FindObjectDictionary(ObjectType::kMatrixEngine); }
  std::shared_ptr<const SelectionObject> FindSelection() const;
  std::shared_ptr<const SequenceObject> FindSequence(const QUuid& id) const;
  std::shared_ptr<const SequenceObject> FindSelectedSequence() const;
  std::shared_ptr<const TrackObject> FindTrack(const QUuid& id) const;
  std::shared_ptr<const EventObject> FindEvent(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindTarget(const ObjectKey& key) const;
  std::shared_ptr<const TargetObject> FindChannelTarget(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindGroupTarget(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindSubTarget(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindMacroTarget(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindCueTarget(const QUuid& id) const;
  std::shared_ptr<const TargetObject> FindCustomTarget(const QUuid& id) const;
  std::shared_ptr<const EngineObject> FindMatrixEngine(const QUuid& id) const;
  std::shared_ptr<const SettingsObject> FindSettings() const;
  std::shared_ptr<const RuntimeObject> FindRuntime() const;
  std::shared_ptr<const EngineObject> FindEngine() const;
  std::shared_ptr<const AudioObject> FindAudio() const;

private:
  struct Subscription
  {
    bool enabled = false;
    DatabaseCallbacks* callbacks = nullptr;
    DatabaseSyncCallbacks* sync_callbacks = nullptr;
    std::optional<ObjectType> type;
    std::optional<bool> batched;
  };

  typedef std::vector<Subscription> SubscriptionList;

  typedef std::unordered_set<ObjectType> ObjectTypeSet;
  typedef std::unordered_map<DatabaseCallbacks*, ObjectTypeSet> BatchedCallbacks;

  typedef std::unordered_set<DatabaseCallbacks*> CallbacksSet;
  typedef std::unordered_map<ObjectType, CallbacksSet> ImmediateCallbacks;

  typedef std::unordered_set<DatabaseSyncCallbacks*> SyncCallbacks;

  typedef std::vector<CmdGroup> CmdGroupList;

  struct Callbacks
  {
    BatchedCallbacks batched;
    ImmediateCallbacks immediate;
    SyncCallbacks sync;
  };

  struct UndoCmd
  {
    Cmd cmd;
    Json delta;
  };

  typedef std::vector<UndoCmd> UndoCmdList;

  struct UndoGroup
  {
    QString text;
    UndoCmdList cmds;
  };

  typedef std::vector<UndoGroup> UndoStack;

  struct Undo
  {
    UndoStack stack;
    int index = -1;
    int saved = -1;

    void clear();
  };

  bool engine_ = false;
  Callbacks callbacks_;
  TypeDictionary types_;
  ObjectKeyList dirty_;
  SubscriptionList subscriptions_;
  bool subscriptions_paused_ = false;
  CmdGroupList cmds_;
  Undo undo_;

  void Dump();
  void Clear();
  void ToJson(Json& json) const;
  void FromJson(const Json& json, bool merge);
  void AddStockObjects(bool add_default_objects);
  bool Remove(const ObjectKey& key, Json* delta, bool allow_stock = false);
  void RemoveReferences(const ObjectKey& key, CmdGroup* group);
  bool Add(std::shared_ptr<Object> obj, bool allow_stock = false);
  void UpdateSubscriptions();
  void OnChanged(const ObjectKey& key);
  void ProcessCmd(const Cmd& cmd, UndoGroup& undo_group, CmdGroup* refs);
  void ProcessCmdEdit(const Cmd& cmd, UndoGroup* undo_group, CmdGroup* refs);
  void ProcessCmdNew(const Cmd& cmd);
  void ProcessCmdClear(const Cmd& cmd);
  void ProcessCmdUndo(const Cmd& cmd);
  void ProcessCmdRedo(const Cmd& cmd);
  void ProcessCmdSaved(const Cmd& cmd);
  void SendNotifications();
  void SendSyncNotification(const DatabaseOp& op);
  void UpdateRuntime();
};
}  // namespace flow
