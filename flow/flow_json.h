#pragma once
#include "flow_time.h"
#include "etc_qt_core.h"

#include <optional>

class QColor;
class QVector3D;

namespace flow
{
class NumberSequence;
class DecimalNumber;
class DecimalSequence;
class ObjectKey;
class ObjectKeyList;
struct AudioClip;

class Json
{
public:
  Json(const QJsonObject& qjson = QJsonObject());

  QJsonObject& obj() { return obj_; }
  const QJsonObject& objConst() const { return obj_; }
  bool empty() const { return obj_.isEmpty(); }

  void WriteBool(const QString& name, bool value);
  bool ReadBool(const QString& name, bool& value, Json* delta = nullptr) const;

  void WriteUInt16(const QString& name, const uint16_t& value);
  bool ReadUInt16(const QString& name, uint16_t& value, Json* delta = nullptr) const;

  void WriteInt32(const QString& name, const int32_t& value);
  bool ReadInt32(const QString& name, int32_t& value, Json* delta = nullptr) const;

  void WriteUInt32(const QString& name, const uint32_t& value);
  bool ReadUInt32(const QString& name, uint32_t& value, Json* delta = nullptr) const;

  void WriteInt64(const QString& name, const int64_t& value);
  bool ReadInt64(const QString& name, int64_t& value, Json* delta = nullptr) const;

  void WriteUInt64(const QString& name, const uint64_t& value);
  bool ReadUInt64(const QString& name, uint64_t& value, Json* delta = nullptr) const;

  void WriteFloat(const QString& name, const float& value);
  bool ReadFloat(const QString& name, float& value, Json* delta = nullptr) const;

  void WriteFloatOptional(const QString& name, const std::optional<float>& value);
  bool ReadFloatOptional(const QString& name, std::optional<float>& value, Json* delta = nullptr) const;

  void WriteDouble(const QString& name, const double& value);
  bool ReadDouble(const QString& name, double& value, Json* delta = nullptr) const;

  void WriteSizeT(const QString& name, const size_t& value);
  bool ReadSizeT(const QString& name, size_t& value, Json* delta = nullptr) const;

  void WriteString(const QString& name, const QString& value);
  bool ReadString(const QString& name, QString& value, Json* delta = nullptr) const;

  void WriteStringOptional(const QString& name, const std::optional<QString>& value);
  bool ReadStringOptional(const QString& name, std::optional<QString>& value, Json* delta = nullptr) const;

  void WriteId(const QString& name, const QUuid& value);
  bool ReadId(const QString& name, QUuid& value, Json* delta = nullptr) const;

  void WriteColor(const QString& name, const QColor& value);
  bool ReadColor(const QString& name, QColor& value, Json* delta = nullptr) const;

  void WriteNumberSequence(const QString& name, const NumberSequence& value);
  bool ReadNumberSequence(const QString& name, NumberSequence& value, Json* delta = nullptr) const;

  void WriteDecimalNumber(const QString& name, const DecimalNumber& value);
  bool ReadDecimalNumber(const QString& name, DecimalNumber& value, Json* delta = nullptr) const;

  void WriteDecimalSequence(const QString& name, const DecimalSequence& value);
  bool ReadDecimalSequence(const QString& name, DecimalSequence& value, Json* delta = nullptr) const;

  void WriteObjectKey(const QString& name, const ObjectKey& key);
  bool ReadObjectKey(const QString& name, ObjectKey& value, Json* delta = nullptr) const;

  void WriteObjectKeyList(const QString& name, const ObjectKeyList& keys);
  bool ReadObjectKeyList(const QString& name, ObjectKeyList& value, Json* delta = nullptr) const;

  void WriteTime(const QString& name, const Time& value);
  bool ReadTime(const QString& name, Time& value, Json* delta = nullptr) const;

  void WriteTimeOptional(const QString& name, const std::optional<Time>& value);
  bool ReadTimeOptional(const QString& name, std::optional<Time>& value, Json* delta = nullptr) const;

  void WriteVector3(const QString& name, const QVector3D& value);
  bool ReadVector3(const QString& name, QVector3D& value, Json* delta = nullptr) const;

  void WriteByteArray(const QString& name, const QByteArray& value);
  bool ReadByteArray(const QString& name, QByteArray& value, Json* delta = nullptr) const;

  void WriteAudioClip(const QString& name, const AudioClip& value);
  bool ReadAudioClip(const QString& name, AudioClip& value, Json* delta = nullptr) const;

  void WriteTimeList(const QString& name, const TimeList& value);
  bool ReadTimeList(const QString& name, TimeList& value, Json* delta = nullptr) const;

  template <class T>
  void WriteEnum(const QString& name, const T& value)
  {
    WriteUInt64(name, static_cast<uint64_t>(value));
  }

  template <class T>
  bool ReadEnum(const QString& name, T enum_count, T enum_invalid, T& value, Json* delta = nullptr) const
  {
    uint64_t v = static_cast<uint64_t>(value);
    if (!ReadUInt64(name, v, delta))
      return false;

    value = ((v < static_cast<uint64_t>(enum_count)) ? static_cast<T>(v) : enum_invalid);
    return true;
  }

  void WriteValue(const QString& name, const QJsonValue& value);
  bool ReadValue(const QString& name, QJsonValue& value, Json* delta = nullptr) const;

  void WriteJson(const QString& name, const Json& value);
  bool ReadJson(const QString& name, Json& value, Json* delta = nullptr) const;

  void ToByteArray(QJsonDocument::JsonFormat format, QByteArray& value) const;
  void FromByteArray(const QByteArray& value);

private:
  QJsonObject obj_;
};
}  // namespace flow
