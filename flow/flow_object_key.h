#pragma once
#include "flow_globals.h"
#include "etc_qt_core.h"

#include <unordered_set>

namespace flow
{
class Json;

class ObjectKey
{
public:
  explicit ObjectKey(ObjectType type = ObjectType::kInvalid, const QUuid& id = QUuid());

  ObjectKey& operator=(const ObjectKey&) = default;

  ObjectType GetType() const { return type_; }
  void SetType(ObjectType type) { type_ = type; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  bool IsNull() const { return (type_ == ObjectType::kInvalid); }
  QString ToString() const;
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

  friend bool operator==(const ObjectKey& lhs, const ObjectKey& rhs) { return (lhs.type_ == rhs.type_ && lhs.id_ == rhs.id_); }
  friend bool operator!=(const ObjectKey& lhs, const ObjectKey& rhs) { return !(lhs == rhs); }
  friend bool operator<(const ObjectKey& lhs, const ObjectKey& rhs)
  {
    if (lhs.type_ != rhs.type_)
      return (lhs.type_ < rhs.type_);
    return (lhs.id_ < rhs.id_);
  }
  friend bool operator>(const ObjectKey& lhs, const ObjectKey& rhs) { return rhs < lhs; }
  friend bool operator<=(const ObjectKey& lhs, const ObjectKey& rhs) { return !(lhs > rhs); }
  friend bool operator>=(const ObjectKey& lhs, const ObjectKey& rhs) { return !(lhs < rhs); }

private:
  ObjectType type_ = ObjectType::kInvalid;
  QUuid id_;
};

struct ObjectKeyHasher
{
  std::size_t operator()(const ObjectKey& key) const;
};

typedef std::unordered_set<ObjectKey, ObjectKeyHasher> ObjectKeySet;
}  // namespace flow
