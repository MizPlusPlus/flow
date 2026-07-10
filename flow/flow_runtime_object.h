#pragma once
#include "flow_object.h"

#include <optional>

namespace flow
{
class RuntimeObject : public Object
{
public:
  RuntimeObject();
  Object& operator=(const Object& other) override;
  RuntimeObject& operator=(const RuntimeObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const RuntimeObject& obj) const;

  const QString& GetPath() const { return path_; }
  void SetPath(const QString& path) { path_ = path; }
  static void WritePath(const QString& path, Json& json);

  const QString& GetSave() const { return save_; }
  void SetSave(const QString& save) { save_ = save; }
  static void WriteSave(const QString& save, Json& json);

  bool GetEdited() const { return edited_; }
  void SetEdited(bool edited) { edited_ = edited; }
  static void WriteEdited(bool edited, Json& json);

  const std::optional<QString>& GetUndo() const { return undo_; }
  void SetUndo(const std::optional<QString>& undo) { undo_ = undo; }
  static void WriteUndo(const std::optional<QString>& undo, Json& json);

  const std::optional<QString>& GetRedo() const { return redo_; }
  void SetRedo(const std::optional<QString>& redo) { redo_ = redo; }
  static void WriteRedo(const std::optional<QString>& redo, Json& json);

  BusyStatus GetStatus() const { return status_; }
  void SetStatus(BusyStatus status) { status_ = status; }
  static void WriteStatus(BusyStatus status, Json& json);

  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  void ToDefaults(QSettings& defaults) const override;
  void FromDefaults(QSettings& defaults) override;

private:
  QString path_;
  QString save_;
  bool edited_ = false;
  std::optional<QString> undo_;
  std::optional<QString> redo_;
  BusyStatus status_ = BusyStatus::kNone;
};
}  // namespace flow
