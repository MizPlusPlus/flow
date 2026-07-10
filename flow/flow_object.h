#pragma once
#include "flow_object_key.h"
#include "etc_qt_core.h"
#include "etc_qt_gui.h"

#include <unordered_set>

namespace flow
{
class Database;
class Json;

class Object
{
public:
  Object(ObjectType type);
  virtual Object& operator=(const Object& other);
  virtual bool operator==(const Object& other) const;
  bool operator!=(const Object& other) const { return !operator==(other); }

  ObjectType GetType() const { return type_; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  static void WriteId(const QUuid& id, Json& json);
  ObjectKey GetKey() const { return ObjectKey(type_, id_); }
  const QString& GetName() const { return name_; }
  void SetName(const QString& name) { name_ = name; }
  static void WriteName(const QString& name, Json& json);
  const QColor& GetColor() const { return color_; }
  void SetColor(const QColor& color) { color_ = color; }
  static void WriteColor(const QColor& color, Json& json);
  size_t GetIndex() const { return index_; }
  void SetIndex(size_t index) { index_ = index; }
  static void WriteIndex(size_t index, Json& json);
  virtual QString DefaultName() const;
  virtual QColor DefaultColor() const { return QColor(56, 56, 56); }
  virtual void SetDefaults();
  virtual void ToJson(Json& json) const;
  virtual void FromJson(const Json& json, Json* delta = nullptr);
  virtual void ToDefaults(QSettings& defaults) const;
  virtual void FromDefaults(QSettings& defaults);
  virtual QString GetDescription() const { return name_; }

protected:
  const ObjectType type_;
  QUuid id_ = QUuid::createUuid();
  QString name_;
  QColor color_;
  size_t index_ = 0;
};
}  // namespace flow
