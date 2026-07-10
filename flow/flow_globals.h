#pragma once

namespace flow
{
enum class ObjectType
{
  kSelection = 0,
  kSequence,
  kTrack,
  kEvent,
  kChannelTarget,
  kGroupTarget,
  kSubTarget,
  kMacroTarget,
  kCueTarget,
  kCustomTarget,
  kSettings,
  kRuntime,
  kEngine,
  kAudio,
  kMatrixEngine,

  kCount,
  kInvalid = 0xffff
};

enum class CmdType
{
  kEdit = 0,
  kNew,
  kClear,
  kUndo,
  kRedo,
  kSaved,

  kCount,
  kInvalid = 0xffff
};

enum class TextFormat
{
  kDefault = 0,
  kShort,
  kTranslated,
  kTranslatedShort,

  kCount,
  kInvalid = 0xffff
};

enum class CurveType
{
  kLinear = 0,
  kEaseIn,
  kEaseOut,
  kEaseInOut,
  kElasticIn,
  kElasticOut,
  kElasticInOut,
  kBackIn,
  kBackOut,
  kBackInOut,
  kBounceIn,
  kBounceOut,
  kBounceInOut,
  kSnap,

  kCount,
  kInvalid = 0xffff
};

enum class IconType
{
  kKeyframe = 0,
  kTriggerKeyframe,
  kBranchOpen,
  kBranchClosed,
  kCurve,
  kPlayhead,
  kSeekStart,
  kSeekPrev,
  kPlay,
  kPause,
  kSeekNext,
  kSeekEnd,
  kLoop,
  kBookmark,
  kBookmarkPause,
  kOutOfBounds,
  kSpeaker,
  kLetter,
  kNetwork,

  kCount,
  kInvalid = 0xffff
};

enum class PropType
{
  kName = 0,
  kValueType,
  kValue,
  kCurve,
  kOsc,
  kDuration,
  kScript,
  kTime,
  kRepeat,
  kFPS,

  kCount,
  kInvalid = 0xffff
};

enum class ValueType
{
  kFade = 0,
  kColor,
  kTrigger,
  kScript,

  kCount,
  kInvalid = 0xffff
};

enum class BusyStatus
{
  kNone = 0,
  kLoadingAudio,

  kCount,
  kInvalid = 0xffff
};

enum class ImportExportType
{
  kEosShowControl = 0,
  kEosEffect,
  kEosCueList,

  kCount,
  kInvalid = 0xffff
};

enum class PlaybackAction
{
  kPlayPause = 0,
  kPlay,
  kPause,
  kSeekStart,
  kSeekEnd,

  kCount,
  kInvalid = 0xffff
};

enum class PlaybackBehavior
{
  kPlayFromStart = 0,
  kPauseAtStart,
  kPauseAtEnd,

  kCount,
  kInvalid = 0xffff
};

enum class ModifierKey
{
  kNone = 0,
  kShift,
  kControl,
  kAlt,

  kCount,
  kInvalid = 0xffff
};
}  // namespace flow
