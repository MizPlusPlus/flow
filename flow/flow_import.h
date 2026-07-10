#pragma once
#include "flow_globals.h"
#include "flow_time.h"
#include "flow_cmd.h"
#include "flow_number.h"
#include "flow_object_key_list.h"
#include "flow_sequence_object.h"
#include "flow_track_object.h"
#include "flow_utils.h"

#include "etc_qt_core.h"

namespace flow
{
class Importer
{
public:
  enum class BookmarkOption
  {
    kNone,
    kBookmark,
    kStop
  };

  struct Options
  {
    ImportExportType type = ImportExportType::kInvalid;
    Time offset;
    BookmarkOption boomarks = BookmarkOption::kNone;
    bool separate_tracks = false;
  };

  static bool Import(const QString& path, const Options& options, QString& error);

private:
  typedef std::unordered_map<QString, ObjectType> ObjectNameLookup;
  typedef std::unordered_map<DecimalSequence, QUuid, DecimalSequenceHasher> TargetMap;
  typedef std::pair<TargetMap::iterator, bool> TargetMapInsert;
  typedef std::unordered_map<ObjectType, TargetMap, EnumHasher> TargetTypeMap;
  typedef std::vector<TrackObject> TrackList;

  struct ImportTargets
  {
    TargetTypeMap list;

    QUuid Add(ObjectType type, const DecimalSequence& number, CmdGroup& group);
  };

  struct ImportDataEosShowControl
  {
    CmdGroup group;
    Time duration;
    ImportTargets new_targets;
    TrackList new_tracks;
    SequenceObject::BookmarkList new_bookmarks;
    ObjectNameLookup obj_name_lookup;

    ImportDataEosShowControl();
    ObjectType GetObjectNameType(const QString& name) const;
  };

  static bool ImportEosShowControl(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error);
  static void ImportLineEosShowControl(const Options& options, const QString& line, ImportDataEosShowControl& data);
  static Time EosTimecodeTime(const QString& str);

  typedef std::vector<DecimalSequence> StepChanList;
  typedef std::vector<uint32_t> StepParamList;

  struct EffectStep
  {
    DecimalSequence id;
    Time follow;
    Time duration;
    float start_value = 0;
    float end_value = 0;
    StepChanList chans;
    StepParamList params;
  };

  typedef std::vector<EffectStep> StepList;

  struct Effect
  {
    DecimalSequence id;
    QString name;
    StepList steps;
    Time duration;
  };

  typedef std::vector<Effect> EffectList;
  typedef std::unordered_map<uint32_t, QString> EffectFixLib;

  struct ImportDataEosEffectList
  {
    bool in_progress = false;
    EffectList effects;
    EffectFixLib fix_lib;
  };

  static bool ImportEosEffect(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error);
  static void ImportLineEosEffect(const QString& line, ImportDataEosEffectList& data);

  struct Param
  {
    QString name;
    float value = 0;
  };

  typedef std::vector<Param> ParamList;
  typedef std::map<DecimalSequence, ParamList> ChanList;
  typedef std::map<DecimalSequence, ChanList> CuePartLevelsList;
  typedef std::map<DecimalSequence, CuePartLevelsList> CueLevelsList;
  typedef std::map<DecimalSequence, CueLevelsList> CueStackLevelsList;

  struct CuePart
  {
    QString name;
    Time duration;
  };

  typedef std::map<DecimalSequence, CuePart> CuePartList;

  struct Cue
  {
    QString name;
    CuePartList parts;
  };

  typedef std::map<DecimalSequence, Cue> CueList;

  struct CueStack
  {
    QString name;
    CueList cues;
  };

  typedef std::map<DecimalSequence, CueStack> CueStackList;

  typedef std::map<Time, ParamList> ParamKeyframeList;
  typedef std::map<DecimalSequence, ParamKeyframeList> ChanEventList;

  struct CueEvent
  {
    DecimalSequence cue_list;
    DecimalSequence cue;
    DecimalSequence part;
    ChanEventList chans;
  };

  typedef std::map<Time, CueEvent> CueEventList;

  struct ImportDataEosCueList
  {
    enum class State
    {
      kNone,
      kLevels,
      kCues
    };

    State state = State::kNone;
    CueStackLevelsList levels;
    CueStackList stacks;

    void AddLevel(int type, const QString& type_text, const QString& cue_list, const QString& cue, const QString& part, const QString& chan, const QString& param, const QString& value);
    void AddCue(int type, const QString& type_text, const QString& cue_list, const QString& cue, const QString& part, const QString& name, const QString& duration);
    QString GetTrackName(const CueEvent& cue_event) const;
  };

  static bool ImportEosCueList(const QString& path, const QString& contents, const SequenceObject& seq, const Options& options, QString& error);
  static void ImportLineEosCueList(const QString& line, ImportDataEosCueList& data);
  static void AddCueEvent(const Time& t, const DecimalSequence& cue_list, const DecimalSequence& cue, const DecimalSequence& part, const CueStackLevelsList& levels, CueEventList& cue_events);
  static void AddParam(const Param& param, ParamList& params);
  static void AddParams(const ParamList& add, ParamList& params);
};
}  // namespace flow
