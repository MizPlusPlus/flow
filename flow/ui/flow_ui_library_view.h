#pragma once
#include "etc_qt_widgets.h"
#include "flow_database.h"
#include "flow_ui_inspector_data.h"

#include <optional>
#include <unordered_map>

namespace flow
{
class LibraryView : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  LibraryView(QWidget* parent = nullptr);
  ~LibraryView() override;

  QSize sizeHint() const override { return QSize(200, 400); }
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
  QMimeData* mimeData(const QList<QTreeWidgetItem*> items) const;
  QTreeWidget& GetTree() { return *tree_; }
  void GetSelectedObjects(ObjectKeyList& keys, bool include_categories = false) const;
  bool CanDrop(QDropEvent* event) const;

Q_SIGNALS:
  void inspectorDataChanged(const InspectorData& inspector_data);

public Q_SLOTS:
  void onInspectorDataEdited(const InspectorData& inspector_data);

private Q_SLOTS:
  void onItemChanged(QTreeWidgetItem* item, int column);
  void onRowsInserted(const QModelIndex& parent, int first, int last);
  void onReordered();
  void onSelectionChanged();
  void onCustomContextMenuRequested(const QPoint& pos);
  void onLoadSequenceTriggered(bool checked);
  void onSortTriggered(bool checked);
  void onAddTriggered(size_t count);
  void onDeleteTriggered(bool checked);
  void onDeleteUnusedTriggered(bool checked);
  void onDeleteTemplateTriggered(bool checked);

protected:
  void showEvent(QShowEvent* event) override;

private:
  typedef std::unordered_map<ObjectType, QTreeWidgetItem*> Categories;
  typedef std::vector<ObjectType> ReorderList;

  enum class ItemType
  {
    kCategory = 0,
    kObject,

    kCount,
    kInvalid
  };

  enum class Data
  {
    kItemType = Qt::UserRole,
    kObjectType,
    kObjectId,
  };

  struct MenuData
  {
    ObjectType type = ObjectType::kInvalid;
    std::optional<QUuid> id;
  };

  QTreeWidget* tree_ = nullptr;
  Categories categories_;
  InspectorData inspector_data_;
  MenuData menu_data_;
  bool refreshing_ = false;
  ReorderList reorder_;
  ObjectDirtyFlags dirty_;

  void AddCategory(const QString& text, ObjectType type);
  void Refresh();
  void RefreshObjects(ObjectType type);
  void RefreshSettings();
  QTreeWidgetItem* GetCategoryItem(ObjectType type);
  void ToInspectorData(InspectorData& inspector_data) const;
  void ApplyInspectorData(const InspectorData& inspector_data) const;
  void UpdateInspectorData();
  void Reorder(ObjectType type);
  void AppendAddActions(QMenu* menu) const;

  static ItemType GetItemType(QTreeWidgetItem* item);
  static ObjectType GetObjectType(QTreeWidgetItem* item);
  static QUuid GetObjectId(QTreeWidgetItem* item);
  static ObjectKey GetObjectKey(QTreeWidgetItem* item);
};

class AddAction : public QAction
{
  Q_OBJECT

public:
  AddAction(size_t count);

Q_SIGNALS:
  void add(size_t count);

private Q_SLOTS:
  void onTriggered(bool checked);

private:
  size_t count_ = 0;
};
}  // namespace flow
