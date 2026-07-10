#pragma once
#include "flow_object_key.h"

#include <vector>
#include <unordered_map>
#include <optional>

namespace flow
{
class Json;

class ObjectKeyList
{
public:
  struct Index
  {
    size_t value_index = 0u;
    size_t type_index = 0u;
  };

  typedef std::vector<ObjectKey> Values;
  typedef std::vector<size_t> IndexList;
  typedef std::unordered_map<ObjectKey, Index, ObjectKeyHasher> KeyLookup;
  typedef std::unordered_map<ObjectType, IndexList> TypeLookup;

  ObjectKeyList() = default;
  ObjectKeyList(const ObjectKey& key);
  bool operator==(const ObjectKeyList& other) const;
  bool operator!=(const ObjectKeyList& other) const { return !operator==(other); }

  bool IsEmpty() const { return values_.empty(); }
  size_t Size() const { return values_.size(); }
  void Clear();
  bool Add(const ObjectKey& key);
  void Add(const ObjectKeyList& keys);
  bool Remove(const ObjectKey& key);
  void ToJson(Json& json) const;
  void FromJson(const Json& json);
  const Values& values() const { return values_; }
  const KeyLookup& keyLookup() const { return key_lookup_; }
  const TypeLookup& typeLookup() const { return type_lookup_; }

  // convenience
  bool Contains(const ObjectKey& key) const;
  bool ContainsType(ObjectType type) const;
  std::optional<ObjectKey> GetFirst() const;
  std::optional<QUuid> GetFirstForType(ObjectType type) const;
  std::optional<size_t> IndexForKey(const ObjectKey& key) const;
  std::optional<ObjectKey> KeyForIndex(size_t index) const;

private:
  Values values_;
  KeyLookup key_lookup_;
  TypeLookup type_lookup_;
};
}  // namespace flow
