#include "flow_json.h"
#include "flow_assert.h"
#include "flow_number.h"
#include "flow_object_key.h"
#include "flow_object_key_list.h"
#include "flow_audio_clip.h"
#include "etc_qt_gui.h"

#include "flow_leak_detector.h"

namespace flow
{
Json::Json(const QJsonObject& qjson /*= QJsonObject()*/)
  : obj_(qjson)
{
}

void Json::WriteBool(const QString& name, bool value)
{
  obj_.insert(name, value);
}

bool Json::ReadBool(const QString& name, bool& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  bool new_value = i->toBool();
  if (value != new_value)
  {
    if (delta)
      delta->WriteBool(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteUInt16(const QString& name, const uint16_t& value)
{
  obj_.insert(name, static_cast<int32_t>(value));
}

bool Json::ReadUInt16(const QString& name, uint16_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  uint16_t new_value = static_cast<uint16_t>(i->toInt());
  if (value != new_value)
  {
    if (delta)
      delta->WriteUInt16(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteInt32(const QString& name, const int32_t& value)
{
  obj_.insert(name, value);
}

bool Json::ReadInt32(const QString& name, int32_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  int32_t new_value = static_cast<int32_t>(i->toInt());
  if (value != new_value)
  {
    if (delta)
      delta->WriteInt32(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteUInt32(const QString& name, const uint32_t& value)
{
  obj_.insert(name, static_cast<int32_t>(value));
}

bool Json::ReadUInt32(const QString& name, uint32_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  uint32_t new_value = static_cast<uint32_t>(i->toInt());
  if (value != new_value)
  {
    if (delta)
      delta->WriteUInt32(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteInt64(const QString& name, const int64_t& value)
{
  obj_.insert(name, QString::number(value));
}

bool Json::ReadInt64(const QString& name, int64_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  int64_t new_value = static_cast<int64_t>(i->toString().toLongLong());
  if (value != new_value)
  {
    if (delta)
      delta->WriteInt64(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteUInt64(const QString& name, const uint64_t& value)
{
  obj_.insert(name, QString::number(value));
}

bool Json::ReadUInt64(const QString& name, uint64_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  uint64_t new_value = static_cast<uint64_t>(i->toString().toULongLong());
  if (value != new_value)
  {
    if (delta)
      delta->WriteUInt64(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteFloat(const QString& name, const float& value)
{
  obj_.insert(name, value);
}

bool Json::ReadFloat(const QString& name, float& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  float new_value = static_cast<float>(i->toDouble());
  if (!qFuzzyCompare(value, new_value))
  {
    if (delta)
      delta->WriteFloat(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteFloatOptional(const QString& name, const std::optional<float>& value)
{
  Json child;
  if (value.has_value())
    child.WriteFloat(QLatin1String("value"), value.value());

  WriteJson(name, child);
}

bool Json::ReadFloatOptional(const QString& name, std::optional<float>& value, Json* delta /*= nullptr*/) const
{
  Json child;
  if (!ReadJson(name, child))
    return false;

  float f = 0;
  if (child.ReadFloat(QLatin1String("value"), f))
  {
    if (!value.has_value() || !qFuzzyCompare(value.value(), f))
    {
      if (delta)
        delta->WriteFloatOptional(name, value);
      value = f;
    }
  }
  else if (value.has_value())
  {
    if (delta)
      delta->WriteFloatOptional(name, value);
    value.reset();
  }

  return true;
}

void Json::WriteDouble(const QString& name, const double& value)
{
  obj_.insert(name, value);
}

bool Json::ReadDouble(const QString& name, double& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  double new_value = i->toDouble();
  if (!qFuzzyCompare(value, new_value))
  {
    if (delta)
      delta->WriteDouble(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteSizeT(const QString& name, const size_t& value)
{
  obj_.insert(name, QString::number(value));
}

bool Json::ReadSizeT(const QString& name, size_t& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  size_t new_value = static_cast<size_t>(i->toString().toULongLong());
  if (value != new_value)
  {
    if (delta)
      delta->WriteSizeT(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteString(const QString& name, const QString& value)
{
  obj_.insert(name, value);
}

bool Json::ReadString(const QString& name, QString& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QString new_value = i->toString();
  if (value != new_value)
  {
    if (delta)
      delta->WriteString(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteStringOptional(const QString& name, const std::optional<QString>& value)
{
  Json child;
  if (value.has_value())
    child.WriteString(QLatin1String("value"), value.value());

  WriteJson(name, child);
}

bool Json::ReadStringOptional(const QString& name, std::optional<QString>& value, Json* delta /*= nullptr*/) const
{
  Json child;
  if (!ReadJson(name, child))
    return false;

  QString str;
  if (child.ReadString(QLatin1String("value"), str))
  {
    if (!value.has_value() || value.value() != str)
    {
      if (delta)
        delta->WriteStringOptional(name, value);
      value = str;
    }
  }
  else if (value.has_value())
  {
    if (delta)
      delta->WriteStringOptional(name, value);
    value.reset();
  }

  return true;
}

void Json::WriteId(const QString& name, const QUuid& value)
{
  obj_.insert(name, value.toString(QUuid::WithoutBraces));
}

bool Json::ReadId(const QString& name, QUuid& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QUuid new_value(i->toString());
  if (value != new_value)
  {
    if (delta)
      delta->WriteId(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteColor(const QString& name, const QColor& value)
{
  obj_.insert(name, value.name(QColor::HexArgb));
}

bool Json::ReadColor(const QString& name, QColor& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QColor new_value(i->toString());
  if (value != new_value)
  {
    if (delta)
      delta->WriteColor(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteNumberSequence(const QString& name, const NumberSequence& value)
{
  WriteString(name, value.ToString());
}

bool Json::ReadNumberSequence(const QString& name, NumberSequence& value, Json* delta /*= nullptr*/) const
{
  QString str;
  if (!ReadString(name, str))
    return false;

  NumberSequence new_value(str);
  if (value != new_value)
  {
    if (delta)
      delta->WriteNumberSequence(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteDecimalNumber(const QString& name, const DecimalNumber& value)
{
  WriteString(name, value.ToString());
}

bool Json::ReadDecimalNumber(const QString& name, DecimalNumber& value, Json* delta /*= nullptr*/) const
{
  QString str;
  if (!ReadString(name, str))
    return false;

  DecimalNumber new_value(str);
  if (value != new_value)
  {
    if (delta)
      delta->WriteDecimalNumber(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteDecimalSequence(const QString& name, const DecimalSequence& value)
{
  WriteString(name, value.ToString());
}

bool Json::ReadDecimalSequence(const QString& name, DecimalSequence& value, Json* delta /*= nullptr*/) const
{
  QString str;
  if (!ReadString(name, str))
    return false;

  DecimalSequence new_value(str);
  if (value != new_value)
  {
    if (delta)
      delta->WriteDecimalSequence(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteObjectKey(const QString& name, const ObjectKey& value)
{
  Json child;
  value.ToJson(child);
  obj_.insert(name, child.obj_);
}

bool Json::ReadObjectKey(const QString& name, ObjectKey& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  ObjectKey new_value;
  new_value.FromJson(i->toObject());
  if (value != new_value)
  {
    if (delta)
      delta->WriteObjectKey(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteObjectKeyList(const QString& name, const ObjectKeyList& value)
{
  Json child;
  value.ToJson(child);
  WriteJson(name, child);
}

bool Json::ReadObjectKeyList(const QString& name, ObjectKeyList& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  ObjectKeyList new_value;
  new_value.FromJson(i->toObject());
  if (value != new_value)
  {
    if (delta)
      delta->WriteObjectKeyList(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteTime(const QString& name, const Time& value)
{
  WriteDouble(name, value.GetMs());
}

bool Json::ReadTime(const QString& name, Time& value, Json* delta /*= nullptr*/) const
{
  double ms = 0;
  if (!ReadDouble(name, ms))
    return false;

  Time new_value(ms);
  if (value != new_value)
  {
    if (delta)
      delta->WriteTime(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteTimeOptional(const QString& name, const std::optional<Time>& value)
{
  Json child;
  if (value.has_value())
    child.WriteTime(QLatin1String("value"), value.value());

  WriteJson(name, child);
}

bool Json::ReadTimeOptional(const QString& name, std::optional<Time>& value, Json* delta /*= nullptr*/) const
{
  Json child;
  if (!ReadJson(name, child))
    return false;

  Time t;
  if (child.ReadTime(QLatin1String("value"), t))
  {
    if (!value.has_value() || value.value() != t)
    {
      if (delta)
        delta->WriteTimeOptional(name, value);
      value = t;
    }
  }
  else if (value.has_value())
  {
    if (delta)
      delta->WriteTimeOptional(name, value);
    value.reset();
  }

  return true;
}

void Json::WriteVector3(const QString& name, const QVector3D& value)
{
  QJsonArray json_array;
  json_array << value[0] << value[1] << value[2];
  obj_.insert(name, json_array);
}

bool Json::ReadVector3(const QString& name, QVector3D& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QJsonArray json_array = i->toArray();

  QVector3D new_value;
  qsizetype count = std::min(qsizetype(3), json_array.size());
  for (qsizetype index = 0; index < count; ++index)
    new_value[static_cast<int>(index)] = static_cast<float>(json_array[index].toDouble());

  if (value != new_value)
  {
    if (delta)
      delta->WriteVector3(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteAudioClip(const QString& name, const AudioClip& value)
{
  QJsonArray json_array;
  json_array << value.start_seconds << value.end_seconds;
  obj_.insert(name, json_array);
}

bool Json::ReadAudioClip(const QString& name, AudioClip& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QJsonArray json_array = i->toArray();
  if (json_array.size() < 2)
    return false;

  AudioClip new_value;
  new_value.start_seconds = json_array[0].toDouble();
  new_value.end_seconds = json_array[1].toDouble();

  if (value != new_value)
  {
    if (delta)
      delta->WriteAudioClip(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteByteArray(const QString& name, const QByteArray& value)
{
  obj_.insert(name, QString::fromLatin1(value.toBase64()));
}

bool Json::ReadByteArray(const QString& name, QByteArray& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QByteArray new_value = QByteArray::fromBase64(i->toString().toLatin1());
  if (value != new_value)
  {
    if (delta)
      delta->WriteByteArray(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteTimeList(const QString& name, const TimeList& value)
{
  QJsonArray json_array;
  for (TimeList::const_iterator i = value.begin(); i != value.end(); ++i)
    json_array << i->GetMs();
  obj_.insert(name, json_array);
}

bool Json::ReadTimeList(const QString& name, TimeList& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QJsonArray json_array = i->toArray();

  TimeList new_value;
  if (json_array.size() > 0)
  {
    new_value.reserve(static_cast<size_t>(json_array.size()));
    for (qsizetype index = 0; index < json_array.size(); ++index)
      new_value.push_back(Time(json_array[index].toDouble()));
  }

  if (value != new_value)
  {
    if (delta)
      delta->WriteTimeList(name, value);
    value = new_value;
  }
  return true;
}

void Json::WriteValue(const QString& name, const QJsonValue& value)
{
  obj_.insert(name, value);
}

bool Json::ReadValue(const QString& name, QJsonValue& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  if (value != *i)
  {
    if (delta)
      delta->WriteValue(name, value);
    value = *i;
  }
  return true;
}

void Json::WriteJson(const QString& name, const Json& value)
{
  obj_.insert(name, value.obj_);
}

bool Json::ReadJson(const QString& name, Json& value, Json* delta /*= nullptr*/) const
{
  QJsonObject::const_iterator i = obj_.constFind(name);
  if (i == obj_.end())
    return false;

  QJsonObject new_value = i->toObject();
  if (value.objConst() != new_value)
  {
    if (delta)
      delta->WriteJson(name, value);
    value = new_value;
  }
  return true;
}

void Json::ToByteArray(QJsonDocument::JsonFormat format, QByteArray& value) const
{
  value = QJsonDocument(obj_).toJson(format);
}

void Json::FromByteArray(const QByteArray& value)
{
  obj_ = QJsonDocument::fromJson(value).object();
}
}  // namespace flow
