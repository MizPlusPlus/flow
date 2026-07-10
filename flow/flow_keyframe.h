#pragma once
#include "flow_globals.h"
#include "etc_qt_core.h"
#include "etc_qt_gui.h"

namespace flow
{
class Json;

struct KeyframeData
{
  CurveType curve = CurveType::kLinear;
  ValueType type = ValueType::kFade;
  QVector3D value;
  QString osc;
  QString script;

  bool operator==(const KeyframeData& other) const { return (curve == other.curve && type == other.type && qFuzzyCompare(value, other.value) && osc == other.osc && script == other.script); }
  bool operator!=(const KeyframeData& other) const { return !operator==(other); }
};

class Keyframe
{
public:
  Keyframe() = default;
  bool operator==(const Keyframe& other) const;
  bool operator!=(const Keyframe& other) const { return !operator==(other); }

  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  CurveType GetCurve() const { return data_.curve; }
  void SetCurve(CurveType curve) { data_.curve = curve; }
  ValueType GetType() const { return data_.type; }
  void SetType(ValueType type) { data_.type = type; }
  float GetValue() const { return data_.value[0]; }
  void SetValue(float value) { data_.value[0] = value; }
  QVector2D GetValue2() const { return data_.value.toVector2D(); }
  void SetValue2(const QVector2D& value) { data_.value = QVector3D(value); }
  const QVector3D& GetValue3() const { return data_.value; }
  void SetValue3(const QVector3D& value) { data_.value = value; }
  const QString& GetScript() const { return data_.script; }
  void SetScript(const QString& script) { data_.script = script; }
  const QString& GetOsc() const { return data_.osc; }
  void SetOsc(const QString& osc) { data_.osc = osc; }
  const KeyframeData& GetData() const { return data_; }
  void SetData(const KeyframeData& data) { data_ = data; }
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

  // convenience
  QVector3D Lerp(const Keyframe& next, float percent, int* components = nullptr) const;
  QVector3D Lerp(const Keyframe* next, float percent, int* components = nullptr) const;
  static QVector3D Lerp(const KeyframeData& left, const KeyframeData& right, float percent, int* components = nullptr);

private:
  QUuid id_ = QUuid::createUuid();
  KeyframeData data_;
};
}  // namespace flow
