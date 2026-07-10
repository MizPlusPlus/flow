#include "flow_object_key_list.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
ObjectKeyList::ObjectKeyList(const ObjectKey& key)
{
  Add(key);
}

bool ObjectKeyList::operator==(const ObjectKeyList& other) const
{
  return values_ == other.values_;
}

void ObjectKeyList::Clear()
{
  values_.clear();
  key_lookup_.clear();
  type_lookup_.clear();
}

bool ObjectKeyList::Add(const ObjectKey& key)
{
  std::pair<KeyLookup::iterator, bool> lookup_insert = key_lookup_.insert(std::make_pair(key, Index()));
  if (!lookup_insert.second)
    return false;  // already exists

  std::pair<TypeLookup::iterator, bool> type_insert = type_lookup_.insert(std::make_pair(key.GetType(), IndexList()));
  lookup_insert.first->second.type_index = type_insert.first->second.size();
  type_insert.first->second.push_back(values_.size());
  lookup_insert.first->second.value_index = values_.size();
  values_.push_back(key);
  return true;
}

void ObjectKeyList::Add(const ObjectKeyList& keys)
{
  for (const ObjectKey& key : keys.values_)
    Add(key);
}

bool ObjectKeyList::Remove(const ObjectKey& key)
{
  KeyLookup::iterator key_iter = key_lookup_.find(key);
  if (key_iter == key_lookup_.end())
    return false;  // no such key

  Index index = key_iter->second;
  key_lookup_.erase(key_iter);

  if (index.value_index < values_.size())
    values_.erase(values_.begin() + index.value_index);

  for (key_iter = key_lookup_.begin(); key_iter != key_lookup_.end(); ++key_iter)
  {
    if (key_iter->second.value_index > index.value_index)
      --(key_iter->second.value_index);
  }

  TypeLookup::iterator type_iter = type_lookup_.find(key.GetType());
  if (type_iter == type_lookup_.end())
    return true;

  IndexList& index_list = type_iter->second;

  if (index.type_index < index_list.size())
    index_list.erase(index_list.begin() + index.type_index);

  for (IndexList::iterator index_iter = index_list.begin(); index_iter != index_list.end(); ++index_iter)
  {
    if (*index_iter > index.type_index)
      --(*index_iter);
  }

  if (index_list.empty())
    type_lookup_.erase(type_iter);

  return true;
}

bool ObjectKeyList::Contains(const ObjectKey& key) const
{
  return (key_lookup_.find(key) != key_lookup_.end());
}

bool ObjectKeyList::ContainsType(ObjectType type) const
{
  return (type_lookup_.find(type) != type_lookup_.end());
}

std::optional<ObjectKey> ObjectKeyList::GetFirst() const
{
  if (values_.empty())
    return std::nullopt;

  return values_.front();
}

std::optional<QUuid> ObjectKeyList::GetFirstForType(ObjectType type) const
{
  TypeLookup::const_iterator i = type_lookup_.find(type);
  if (i == type_lookup_.end())
    return std::nullopt;

  const IndexList& index_list = i->second;
  if (index_list.empty())
    return std::nullopt;

  size_t index = index_list.front();
  if (index >= values_.size())
    return std::nullopt;

  return values_[index].GetId();
}

void ObjectKeyList::ToJson(Json& json) const
{
  QJsonArray json_array;
  for (Values::const_iterator i = values_.begin(); i != values_.end(); ++i)
  {
    const ObjectKey& key = *i;
    Json json_key;
    key.ToJson(json_key);
    json_array << json_key.objConst();
  }

  json.WriteValue(QLatin1String("list"), json_array);
}

void ObjectKeyList::FromJson(const Json& json)
{
  QJsonValue json_value;
  if (!json.ReadValue(QLatin1String("list"), json_value))
    return;

  Clear();

  QJsonArray json_array = json_value.toArray();
  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_key(json_array[i].toObject());
    ObjectKey key;
    key.FromJson(json_key);
    Add(key);
  }
}

std::optional<size_t> ObjectKeyList::IndexForKey(const ObjectKey& key) const
{
  KeyLookup::const_iterator i = key_lookup_.find(key);
  if (i == key_lookup_.end())
    return std::nullopt;

  return i->second.value_index;
}

std::optional<ObjectKey> ObjectKeyList::KeyForIndex(size_t index) const
{
  if (index >= values_.size())
    return std::nullopt;

  return values_[index];
}
}  // namespace flow
