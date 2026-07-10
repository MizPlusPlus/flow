#include "flow_object_key.h"
#include "flow_utils.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
ObjectKey::ObjectKey(ObjectType type /*= ObjectType::kInvalid*/, const QUuid& id /*= QUuid()*/)
  : type_(type)
  , id_(id)
{
}

QString ObjectKey::ToString() const
{
  return QStringLiteral("%1, id:%2").arg(GetObjectTypeName(type_)).arg(id_.toString(QUuid::WithoutBraces));
}

std::size_t ObjectKeyHasher::operator()(const ObjectKey& key) const
{
  size_t result = 0;
  hash_combine(result, qHash(key.GetId()), static_cast<size_t>(key.GetType()));
  return result;
}

void ObjectKey::ToJson(Json& json) const
{
  json.WriteEnum(QLatin1String("type"), type_);
  json.WriteId(QLatin1String("id"), id_);
}

void ObjectKey::FromJson(const Json& json)
{
  json.ReadEnum(QLatin1String("type"), ObjectType::kCount, ObjectType::kInvalid, type_);
  json.ReadId(QLatin1String("id"), id_);
}
}  // namespace flow
