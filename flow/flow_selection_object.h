#pragma once
#include "flow_object.h"

namespace flow
{
class SelectionObject : public Object
{
public:
  SelectionObject();
  Object& operator=(const Object& other) override;
  SelectionObject& operator=(const SelectionObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const SelectionObject& obj) const;

  const QUuid& GetSequence() const { return seq_; }
  void SetSequence(const QUuid& seq) { seq_ = seq; }
  static void WriteSequence(const QUuid& seq, Json& json);
  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

private:
  QUuid seq_;
};
}  // namespace flow
