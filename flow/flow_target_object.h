#pragma once
#include "flow_object.h"
#include "flow_number.h"

namespace flow
{
class TargetObject : public Object
{
public:
  TargetObject(ObjectType type);
  Object& operator=(const Object& other) override;
  TargetObject& operator=(const TargetObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const TargetObject& obj) const;

  QColor DefaultColor() const override;
  void SetDefaults() override;
  const QString& GetOsc() const { return osc_; }
  void SetOsc(const QString& osc) { osc_ = osc; }
  static void WriteOsc(const QString& osc, Json& json);
  const DecimalSequence& GetNumber() const { return number_; }
  void SetNumber(const DecimalSequence& number) { number_ = number; }
  static void WriteNumber(const DecimalSequence& number, Json& json);
  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;
  QString GetDescription() const override { return QStringLiteral("%1 %2").arg(name_).arg(number_.ToString()); }

private:
  QString osc_;
  DecimalSequence number_;
};
}  // namespace flow
