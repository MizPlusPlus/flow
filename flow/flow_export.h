#pragma once
#include "flow_number.h"
#include "flow_time.h"
#include "flow_sequence_object.h"
#include "flow_utils.h"
#include "etc_qt_core.h"

#include <vector>
#include <map>
#include <set>
#include <unordered_map>

namespace flow
{
class Time;
class SettingsObject;
class EventObject;
class AudioObject;
class Animation;
class Keyframe;

class Exporter
{
public:
  struct Options
  {
    ImportExportType type = ImportExportType::kInvalid;
    QString name;
    QString show_control_type;
    DecimalSequence id;
    Time offset;
    bool ltc = false;
  };

  static bool Export(const QString& path, const Options& options, QString& error);

private:
  struct ExportEvent
  {
    ObjectType type = ObjectType::kInvalid;
    QString name;
    DecimalSequence number;
    QString osc;
    ValueType value_type = ValueType::kInvalid;
    QVector3D value;
    std::optional<QVector3D> next_value;
    Time duration;
    bool first_keyframe = false;
  };

  struct EffectStepKey
  {
    Time duration;
    float start_value = 0;
    float end_value = 0;

    bool operator==(const EffectStepKey& other) const { return duration == other.duration && qFuzzyCompare(start_value, other.start_value) && qFuzzyCompare(end_value, other.end_value); }
  };

  struct EffectStepKeyHasher
  {
    std::size_t operator()(const EffectStepKey& key) const;
  };

  typedef std::set<DecimalSequence> EffectStepChanList;
  typedef std::set<uint32_t> EffectStepParamList;

  struct EffectStep
  {
    EffectStepKey key;
    EffectStepChanList chans;
    EffectStepParamList params;
  };

  typedef std::vector<EffectStep> EffectStepList;
  typedef std::unordered_map<EffectStepKey, size_t, EffectStepKeyHasher> EffectStepLookup;

  enum class AdvanceType
  {
    kNone,
    kFollow,
    kHang
  };

  struct CueLevel
  {
    DecimalSequence number;
    uint32_t param_code = 0;
    QString param;
    QVector3D value;
  };

  struct Cue
  {
    DecimalSequence number;
    Time duration;
    AdvanceType advance_type = AdvanceType::kNone;
    Time advance_time;
  };

  typedef std::vector<ExportEvent> ExportEventList;
  typedef std::map<Time, ExportEventList> ExportTimeList;
  typedef std::vector<CueLevel> CueLevelList;
  typedef std::map<Time, CueLevelList> CuePartList;
  typedef std::vector<Cue> CueList;

  static QString EosTimecodeStr(const Time& t);
  static QString EosTimeStr(const Time& t);
  static void AddExportSeq(const std::shared_ptr<const SettingsObject>& settings, const std::shared_ptr<const AudioObject>& audio, const std::shared_ptr<const SequenceObject>& seq,
                           const Options& options, ExportTimeList& time_list, const Time& global_time, double time_scale, SeqPtrList& visited);
  static void ExportCue(const QString& id_str, const Time& t, const std::optional<Time>& next_t, const CuePartList& cue_parts, QTextStream& stream, CueList& cues, int& count);
};
}  // namespace flow
