#include "flow_ui_library_view.h"
#include "flow_lib.h"
#include "flow_sequence_object.h"
#include "flow_target_object.h"
#include "flow_settings_object.h"
#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_ui_mime_data.h"

#include <set>

#include "flow_leak_detector.h"

namespace flow
{
// subclass QTreeWidgetItem to get separate display and edit text
class TargetTreeWidgetItem : public QTreeWidgetItem
{
public:
  TargetTreeWidgetItem(QTreeWidget* parent)
    : QTreeWidgetItem(parent)
  {
  }

  TargetTreeWidgetItem(QTreeWidgetItem* parent)
    : QTreeWidgetItem(parent)
  {
  }

  QVariant data(int column, int role) const override
  {
    if (column == 0 && role == Qt::EditRole)
      return edit_;

    return QTreeWidgetItem::data(column, role);
  }

  void setData(int column, int role, const QVariant& value) override
  {
    if (column == 0 && role == Qt::EditRole)
    {
      if (edit_ != value)
      {
        edit_ = value;
        emitDataChanged();
      }

      return;
    }

    QTreeWidgetItem::setData(column, role, value);
  }

private:
  QVariant edit_;
};

class TargetTreeWidget : public QTreeWidget
{
public:
  TargetTreeWidget(LibraryView* parent = nullptr)
    : QTreeWidget(parent)
    , parent_(parent)
  {
    setContextMenuPolicy(Qt::CustomContextMenu);
  }

  QTreeWidgetItem* itemForIndex(const QModelIndex& index) const { return QTreeWidget::itemFromIndex(index); }

protected:
  QStringList mimeTypes() const override
  {
    QStringList types = QTreeWidget::mimeTypes();
    types << MimeData::MimeType();
    return types;
  }

  QMimeData* mimeData(const QList<QTreeWidgetItem*>& items) const override
  {
    // sort by selection order
    QList<QTreeWidgetItem*> sorted;

    QList<QTreeWidgetItem*> selected = selectedItems();
    for (QList<QTreeWidgetItem*>::const_iterator i = selected.begin(); i != selected.end(); ++i)
    {
      if (items.contains(*i))
        sorted << *i;
    }

    for (QList<QTreeWidgetItem*>::const_iterator i = items.begin(); i != items.end(); ++i)
    {
      if (!selected.contains(*i))
        sorted << *i;
    }

    return parent_->mimeData(sorted);
  }

  void dragEnterEvent(QDragEnterEvent* event) override
  {
    if (!parent_->CanDrop(event))
    {
      event->ignore();
      return;
    }

    QTreeWidget::dragEnterEvent(event);
  }

  void dragMoveEvent(QDragMoveEvent* event) override
  {
    if (!parent_->CanDrop(event))
    {
      event->ignore();
      return;
    }

    QTreeWidget::dragMoveEvent(event);
  }

  void dropEvent(QDropEvent* event) override
  {
    if (!parent_->CanDrop(event))
    {
      event->ignore();
      return;
    }

    QTreeWidget::dropEvent(event);
  }

private:
  LibraryView* parent_ = nullptr;
};

LibraryView::LibraryView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setFocusPolicy(Qt::StrongFocus);

  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  tree_ = new TargetTreeWidget(this);
  tree_->setIconSize(QSize(16, 16));
  tree_->setHeaderHidden(true);
  tree_->setIndentation(16);
  tree_->setUniformRowHeights(true);
  tree_->setSortingEnabled(false);
  tree_->setSelectionBehavior(QTreeView::SelectRows);
  tree_->setSelectionMode(QTreeView::ExtendedSelection);
  tree_->setDragEnabled(true);
  tree_->setDropIndicatorShown(true);
  tree_->setDragDropMode(QAbstractItemView::DragDrop);
  tree_->setDefaultDropAction(Qt::MoveAction);
  tree_->setAcceptDrops(true);
  connect(tree_, &TargetTreeWidget::customContextMenuRequested, this, &LibraryView::onCustomContextMenuRequested);
  grid->addWidget(tree_, 1, 0);

  AddCategory(tr("Sequences"), ObjectType::kSequence);
  AddCategory(tr("Tracks"), ObjectType::kTrack);
  AddCategory(tr("Channels"), ObjectType::kChannelTarget);
  AddCategory(tr("Groups"), ObjectType::kGroupTarget);
  AddCategory(tr("Subs"), ObjectType::kSubTarget);
  AddCategory(tr("Macros"), ObjectType::kMacroTarget);
  AddCategory(tr("Cues"), ObjectType::kCueTarget);
  AddCategory(tr("Customs"), ObjectType::kCustomTarget);

  FLOWDB.Subscribe(this, ObjectType::kSettings);

  connect(tree_, &QTreeWidget::itemChanged, this, &LibraryView::onItemChanged);
  connect(tree_->model(), &QAbstractItemModel::rowsInserted, this, &LibraryView::onRowsInserted);
  connect(tree_, &QTreeWidget::itemSelectionChanged, this, &LibraryView::onSelectionChanged);

  dirty_.set();
  Refresh();
}

LibraryView::~LibraryView()
{
  FLOWDB.Unsubscribe(this);
}

void LibraryView::AddCategory(const QString& text, ObjectType type)
{
  QTreeWidgetItem* item = new TargetTreeWidgetItem(tree_);
  item->setData(0, Qt::DisplayRole, text);
  item->setData(0, Qt::EditRole, text);
  item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsDropEnabled);
  item->setData(0, static_cast<int>(Data::kItemType), static_cast<int>(ItemType::kCategory));
  item->setData(0, static_cast<int>(Data::kObjectType), static_cast<int>(type));
  categories_[type] = item;

  FLOWDB.Subscribe(this, type);
}

void LibraryView::Refresh()
{
  if (dirty_.none())
    return;

  for (size_t i = 0; i < dirty_.size(); ++i)
  {
    if (!dirty_.test(i))
      continue;

    ObjectType obj_type = static_cast<ObjectType>(i);
    if (obj_type == ObjectType::kSettings)
      RefreshSettings();
    else
      RefreshObjects(obj_type);
  }

  dirty_.reset();
}

void LibraryView::RefreshObjects(ObjectType type)
{
  QTreeWidgetItem* category = GetCategoryItem(type);
  if (!category)
    return;

  bool refreshing = refreshing_;
  refreshing_ = true;

  bool updates = tree_->updatesEnabled();
  tree_->setUpdatesEnabled(false);

  Database::SortedObjectList obj_list;
  Database::SortObjectList(FLOWDB.FindObjectDictionary(type), obj_list);

  int index = 0;
  for (Database::SortedObjectList::const_iterator obj_iter = obj_list.begin(); obj_iter != obj_list.end(); ++obj_iter, ++index)
  {
    const std::shared_ptr<const Object>& obj = obj_iter->second;

    QTreeWidgetItem* item = nullptr;
    if (index < category->childCount())
      item = category->child(index);

    if (item == nullptr)
    {
      item = new TargetTreeWidgetItem(category);
      item->setData(0, static_cast<int>(Data::kItemType), static_cast<int>(ItemType::kObject));
      item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsEnabled);
    }

    item->setIcon(0, CreateIconForObject(tree_->iconSize(), devicePixelRatioF(), obj));
    item->setData(0, Qt::DisplayRole, obj->GetDescription());
    item->setData(0, Qt::EditRole, obj->GetName());
    item->setData(0, static_cast<int>(Data::kObjectType), static_cast<int>(obj->GetType()));
    item->setData(0, static_cast<int>(Data::kObjectId), obj->GetId());
  }

  // remove unused
  while (category->childCount() > index)
    delete category->takeChild(index);

  tree_->setUpdatesEnabled(updates);

  refreshing_ = refreshing;

  reorder_.clear();

  UpdateInspectorData();
}

void LibraryView::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  IconKey key(IconType::kLetter, QSize(16, 16), devicePixelRatioF(), Qt::transparent, QColor(153, 153, 153), /*pen_width*/ -1, static_cast<int>('T'));
  key.font = QColor(40, 40, 40);

  for (Categories::const_iterator i = categories_.begin(); i != categories_.end(); ++i)
  {
    if (settings && settings->GetTemplates().Find(i->first))
    {
      i->second->setIcon(0, QPixmap::fromImage(FLOWICONS.Get(key)));
      i->second->setToolTip(0, tr("Template"));
    }
    else
    {
      i->second->setIcon(0, QIcon());
      i->second->setToolTip(0, QString());
    }
  }
}

void LibraryView::GetSelectedObjects(ObjectKeyList& keys, bool include_categories /*= false*/) const
{
  keys.Clear();

  QList<QTreeWidgetItem*> items = tree_->selectedItems();
  for (QList<QTreeWidgetItem*>::const_iterator item_iter = items.begin(); item_iter != items.end(); ++item_iter)
  {
    QTreeWidgetItem* item = *item_iter;
    ItemType type = GetItemType(item);
    if (type == ItemType::kObject || (include_categories && type == ItemType::kCategory))
      keys.Add(GetObjectKey(item));
  }
}

void LibraryView::onItemChanged(QTreeWidgetItem* item, int /*column*/)
{
  if (refreshing_)
    return;  // ignore changes while refreshing

  if (GetItemType(item) != ItemType::kObject)
    return;  // not an object

  std::shared_ptr<const Object> obj = FLOWDB.Find(GetObjectKey(item));
  if (!obj)
    return;  // no such object

  QString name = item->data(0, Qt::EditRole).toString();
  if (obj->GetName() == name)
    return;  // no change

  Cmd cmd(obj->GetKey());
  Object::WriteName(name, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Rename") + QLatin1Char(' ') + name));
}

void LibraryView::onRowsInserted(const QModelIndex& parent, int /*first*/, int /*last*/)
{
  if (refreshing_)
    return;  // ignore changes while refreshing

  ObjectType type = GetObjectType(static_cast<TargetTreeWidget*>(tree_)->itemForIndex(parent));
  if (type == ObjectType::kInvalid)
    return;  // bad item

  if (std::find(reorder_.begin(), reorder_.end(), type) != reorder_.end())
    return;  // already reordering this type

  reorder_.push_back(type);
  QTimer::singleShot(0, this, &LibraryView::onReordered);
}

void LibraryView::onReordered()
{
  for (ObjectType type : reorder_)
    Reorder(type);

  reorder_.clear();
}

void LibraryView::Reorder(ObjectType type)
{
  QTreeWidgetItem* category = GetCategoryItem(type);
  if (!category)
    return;

  CmdGroup group;

  size_t index = 0;
  for (int i = 0; i < category->childCount(); ++i)
  {
    QTreeWidgetItem* item = category->child(i);
    if (GetItemType(item) != ItemType::kObject)
      continue;

    ObjectKey key = GetObjectKey(item);
    if (key.GetType() != type)
      continue;

    Cmd cmd(key);
    Object::WriteIndex(index, cmd.json());
    group.Add(cmd);

    ++index;
  }

  if (group.empty())
    return;

  group.SetText(tr("Reorder %2").arg(GetObjectTypeName(type, TextFormat::kTranslated)));
  FLOWDB.Submit(group);
}

void LibraryView::onSelectionChanged()
{
  if (refreshing_)
    return;  // ignore changes while refreshing

  UpdateInspectorData();
}

void LibraryView::onCustomContextMenuRequested(const QPoint& pos)
{
  QTreeWidgetItem* item = tree_->itemAt(pos);

  QMenu* menu = new QMenu(this);
  menu->setAttribute(Qt::WA_DeleteOnClose);
  menu_data_.type = GetObjectType(item);

  ItemType item_type = GetItemType(item);
  switch (item_type)
  {
    case ItemType::kCategory:
    {
      menu_data_.id = std::nullopt;
      AppendAddActions(menu);
      menu->addSeparator();
    }
    break;

    case ItemType::kObject:
    {
      menu_data_.id = GetObjectId(item);

      if (menu_data_.type == ObjectType::kSequence)
        menu->addAction(tr("&Load"), this, &LibraryView::onLoadSequenceTriggered);

      AppendAddActions(menu);
      menu->addAction(tr("&Delete"), this, &LibraryView::onDeleteTriggered);
      menu->addSeparator();
    }
    break;

    default: break;
  }

  menu->addAction(tr("&Sort"), this, &LibraryView::onSortTriggered);
  menu->addAction(tr("Delete &Unused"), this, &LibraryView::onDeleteUnusedTriggered);

  if (item_type == ItemType::kCategory)
  {
    menu->addSeparator();
    menu->addAction(tr("Delete Template"), this, &LibraryView::onDeleteTemplateTriggered);
  }

  menu->popup(tree_->mapToGlobal(pos));
}

void LibraryView::onLoadSequenceTriggered(bool /*checked*/)
{
  if (menu_data_.type == ObjectType::kSequence && menu_data_.id.has_value())
    SetSelectedSequence(menu_data_.id.value());
}

void LibraryView::onSortTriggered(bool /*checked*/)
{
  if (!IsTargetObject(menu_data_.type))
    return;

  std::shared_ptr<const Database::ObjectDictionary> objs = FLOWDB.FindObjectDictionary(menu_data_.type);
  if (!objs)
    return;

  std::multimap<DecimalSequence, std::shared_ptr<const Object>> sorted;
  for (Database::ObjectDictionary::const_iterator i = objs->begin(); i != objs->end(); ++i)
  {
    std::shared_ptr<const Object> obj = i->second;
    const DecimalSequence& number = std::static_pointer_cast<const TargetObject>(obj)->GetNumber();
    sorted.insert(std::make_pair(number, obj));
  }

  CmdGroup group;

  size_t index = 0;
  for (std::multimap<DecimalSequence, std::shared_ptr<const Object>>::const_iterator i = sorted.begin(); i != sorted.end(); ++i, ++index)
  {
    Cmd cmd(i->second->GetKey());
    Object::WriteIndex(index, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  group.SetText(tr("Sort %1").arg(GetObjectTypeName(menu_data_.type, TextFormat::kTranslated)));
  FLOWDB.Submit(group);
}

void LibraryView::AppendAddActions(QMenu* menu) const
{
  AddAction* action = new AddAction(1);
  action->setText(tr("&Add"));
  connect(action, &AddAction::add, this, &LibraryView::onAddTriggered);
  menu->addAction(action);

  QMenu* sub = menu->addMenu(tr("Add &Multiple"));
  if (sub)
  {
    for (size_t i = 1; i <= 10; ++i)
    {
      action = new AddAction(i);
      connect(action, &AddAction::add, this, &LibraryView::onAddTriggered);
      sub->addAction(action);
    }

    action = new AddAction(15);
    connect(action, &AddAction::add, this, &LibraryView::onAddTriggered);
    sub->addAction(action);

    for (size_t i = 20; i <= 50; i += 10)
    {
      action = new AddAction(i);
      connect(action, &AddAction::add, this, &LibraryView::onAddTriggered);
      sub->addAction(action);
    }
  }
}

void LibraryView::onAddTriggered(size_t count)
{
  if (count == 0)
    return;

  std::vector<std::shared_ptr<Object>> new_objs;
  new_objs.resize(count);
  for (size_t i = 0; i < count; ++i)
  {
    new_objs[i] = Database::CreateObject(menu_data_.type);
    if (!new_objs[i])
      return;
  }

  CmdGroup group;

  // reorder
  int64_t number = 1;
  size_t index = 0;
  bool new_objs_inserted = false;
  Database::SortedObjectList obj_list;
  Database::SortObjectList(FLOWDB.FindObjectDictionary(menu_data_.type), obj_list);
  for (Database::SortedObjectList::const_iterator obj_iter = obj_list.begin(); obj_iter != obj_list.end(); ++obj_iter, ++index)
  {
    std::shared_ptr<const Object> obj = obj_iter->second;
    if (IsTargetObject(obj->GetType()))
      number = std::max(number, std::static_pointer_cast<const TargetObject>(obj)->GetNumber().Get(0).constValue() + 1);

    Cmd reorder_cmd(obj->GetKey());
    Object::WriteIndex(index, reorder_cmd.json());
    group.Add(reorder_cmd);

    // insert new obj at specific index?
    if (!new_objs_inserted && menu_data_.id.has_value() && obj->GetId() == menu_data_.id.value())
    {
      for (size_t i = 0; i < count; ++i)
        new_objs[i]->SetIndex(++index);

      new_objs_inserted = true;
    }
  }

  for (size_t i = 0; i < count; ++i)
  {
    new_objs[i]->SetDefaults();
    if (IsTargetObject(new_objs[i]->GetType()))
      std::static_pointer_cast<TargetObject>(new_objs[i])->SetNumber(DecimalSequence(number++));
  }

  if (!new_objs_inserted)
  {
    for (size_t i = 0; i < count; ++i)
      new_objs[i]->SetIndex(index++);
  }

  for (size_t i = 0; i < count; ++i)
  {
    Cmd add_cmd(new_objs[i]->GetKey());
    new_objs[i]->ToJson(add_cmd.json());
    group.Add(add_cmd);
  }

  group.SetText(tr("Add %1").arg(GetObjectTypeName(menu_data_.type, TextFormat::kTranslated)));
  FLOWDB.Submit(group);
}

void LibraryView::onDeleteTriggered(bool /*checked*/)
{
  ObjectKeyList keys;
  GetSelectedObjects(keys);

  if (menu_data_.id.has_value())
    keys.Add(ObjectKey(menu_data_.type, menu_data_.id.value()));

  CmdGroup group;
  for (ObjectKeyList::Values::const_iterator i = keys.values().begin(); i != keys.values().end(); ++i)
    group.Add(Cmd(*i));

  if (group.empty())
    return;

  FLOWDB.Submit(group);
}

bool IsInUse(const ObjectKey& key)
{
  if (key.GetType() == ObjectType::kTrack)
  {
    // check if any sequence references this track
    std::shared_ptr<const Database::ObjectDictionary> seqs = FLOWDB.FindSequences();
    if (seqs)
    {
      for (Database::ObjectDictionary::const_iterator seq_iter = seqs->begin(); seq_iter != seqs->end(); ++seq_iter)
      {
        std::shared_ptr<const SequenceObject> seq = std::static_pointer_cast<const SequenceObject>(seq_iter->second);
        const ObjectKeyList& tracks = seq->GetTracks();
        if (tracks.Contains(key))
          return true;
      }
    }

    return false;
  }
  else if (IsTargetObject(key.GetType()))
  {
    // check if any track references this target
    std::shared_ptr<const Database::ObjectDictionary> tracks = FLOWDB.FindTracks();
    if (tracks)
    {
      for (Database::ObjectDictionary::const_iterator track_iter = tracks->begin(); track_iter != tracks->end(); ++track_iter)
      {
        std::shared_ptr<const TrackObject> track = std::static_pointer_cast<const TrackObject>(track_iter->second);

        const TrackObject::EventList& events = track->GetEventList();
        for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
        {
          const TrackObject::Event track_event = event_iter->second;
          std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(track_event.id);
          if (event && event->GetTarget() == key)
            return true;
        }
      }
    }

    return false;
  }

  return true;
}

void LibraryView::onDeleteUnusedTriggered(bool /*checked*/)
{
  ObjectKeyList keys;
  GetSelectedObjects(keys, /*include_categories*/ true);

  if (!menu_data_.id.has_value())
  {
    std::shared_ptr<const Database::ObjectDictionary> objs = FLOWDB.FindObjectDictionary(menu_data_.type);
    if (objs)
    {
      for (Database::ObjectDictionary::const_iterator obj_iter = objs->begin(); obj_iter != objs->end(); ++obj_iter)
        keys.Add(obj_iter->second->GetKey());
    }
  }
  else
    keys.Add(ObjectKey(menu_data_.type, menu_data_.id.value()));

  CmdGroup group;

  for (ObjectKeyList::Values::const_iterator key_iter = keys.values().begin(); key_iter != keys.values().end(); ++key_iter)
  {
    const ObjectKey& key = *key_iter;
    if (!IsInUse(key))
      group.Add(Cmd(key));
  }

  if (group.empty())
    return;

  if (group.size() > 1)
    group.SetText(tr("Delete %1 Unused").arg(group.size()));
  else
    group.SetText(tr("Delete Unused"));

  FLOWDB.Submit(group);
}

void LibraryView::onDeleteTemplateTriggered(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  EventTemplateList templates = settings->GetTemplates();
  if (!templates.Remove(menu_data_.type))
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteTemplates(templates, cmd.json());
  QString text = tr("Delete %1 Template").arg(GetObjectTypeName(menu_data_.type, TextFormat::kTranslated));
  FLOWDB.Submit(CmdGroup(cmd, text));
}

void LibraryView::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  SetObjectDirtyFlags(keys, dirty_);

  if (isVisible())
    Refresh();
}

LibraryView::ItemType LibraryView::GetItemType(QTreeWidgetItem* item)
{
  if (!item)
    return ItemType::kInvalid;

  QVariant v = item->data(0, static_cast<int>(Data::kItemType));
  if (!v.canConvert<int>())
    return ItemType::kInvalid;

  int type = v.toInt();
  if (type < 0 || type >= static_cast<int>(ItemType::kCount))
    return ItemType::kInvalid;

  return static_cast<ItemType>(type);
}

ObjectType LibraryView::GetObjectType(QTreeWidgetItem* item)
{
  if (!item)
    return ObjectType::kInvalid;

  QVariant v = item->data(0, static_cast<int>(Data::kObjectType));
  if (!v.canConvert<int>())
    return ObjectType::kInvalid;

  int type = v.toInt();
  if (type < 0 || type >= static_cast<int>(ObjectType::kCount))
    return ObjectType::kInvalid;

  return static_cast<ObjectType>(type);
}

QUuid LibraryView::GetObjectId(QTreeWidgetItem* item)
{
  if (!item)
    return QUuid();

  return item->data(0, static_cast<int>(Data::kObjectId)).toUuid();
}

ObjectKey LibraryView::GetObjectKey(QTreeWidgetItem* item)
{
  return ObjectKey(GetObjectType(item), GetObjectId(item));
}

QTreeWidgetItem* LibraryView::GetCategoryItem(ObjectType type)
{
  Categories::const_iterator i = categories_.find(type);
  return ((i == categories_.end()) ? nullptr : i->second);
}

void LibraryView::ToInspectorData(InspectorData& inspector_data) const
{
  inspector_data = InspectorData();

  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  QList<QTreeWidgetItem*> items = tree_->selectedItems();
  for (QList<QTreeWidgetItem*>::const_iterator item_iter = items.begin(); item_iter != items.end(); ++item_iter)
  {
    QTreeWidgetItem* item = *item_iter;
    if (GetItemType(item) != ItemType::kObject)
      continue;

    ObjectKey key = GetObjectKey(item);
    std::shared_ptr<const Object> obj = FLOWDB.Find(key);
    if (!obj)
      continue;

    inspector_data.Add(PropType::kName, obj->GetName());

    if (IsTargetObject(obj->GetType()))
    {
      inspector_data.Add(PropType::kValue, std::static_pointer_cast<const TargetObject>(obj)->GetNumber().ToString());
      inspector_data.Add(PropType::kOsc, std::static_pointer_cast<const TargetObject>(obj)->GetOsc());
    }

    if (obj->GetType() == ObjectType::kSequence)
      inspector_data.Add(PropType::kDuration, std::static_pointer_cast<const SequenceObject>(obj)->GetDuration().ToString(settings->GetTimeFormat()));

    ++(inspector_data.count);
  }
}

void LibraryView::ApplyInspectorData(const InspectorData& inspector_data) const
{
  if (inspector_data.items.empty())
    return;

  CmdGroup group;
  size_t count = 0;

  QList<QTreeWidgetItem*> items = tree_->selectedItems();
  for (QList<QTreeWidgetItem*>::const_iterator item_iter = items.begin(); item_iter != items.end(); ++item_iter)
  {
    QTreeWidgetItem* item = *item_iter;
    if (GetItemType(item) != ItemType::kObject)
      continue;

    Cmd cmd;
    cmd.SetKey(GetObjectKey(item));
    std::shared_ptr<const Object> obj = FLOWDB.Find(cmd.GetKey());
    if (!obj)
      continue;

    for (InspectorItemList::const_iterator data_iter = inspector_data.items.begin(); data_iter != inspector_data.items.end(); ++data_iter)
    {
      switch (data_iter->first)
      {
        case PropType::kName:
        {
          Object::WriteName(data_iter->second.value.toString(), cmd.json());
        }
        break;

        case PropType::kValue:
        {
          if (IsTargetObject(obj->GetType()))
            TargetObject::WriteNumber(DecimalSequence(data_iter->second.value.toString()), cmd.json());
        }
        break;

        case PropType::kOsc:
        {
          if (IsTargetObject(obj->GetType()))
            TargetObject::WriteOsc(data_iter->second.value.toString(), cmd.json());
        }
        break;

        case PropType::kDuration:
        {
          if (obj->GetType() == ObjectType::kSequence)
            SequenceObject::WriteDuration(Time::StringToTime(data_iter->second.value.toString()), cmd.json());
        }
        break;

        default: break;
      }
    }

    if (cmd.json().empty())
      continue;

    group.Add(cmd);
    ++count;
  }

  if (group.empty())
    return;

  if (count > 1)
  {
    if (inspector_data.items.size() > 1)
      group.SetText(tr("Edit properties for %1 objects").arg(count));
    else
      group.SetText(tr("Edit %1 for %2 objects").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated).arg(count)));
  }
  else if (inspector_data.items.size() > 1)
    group.SetText(tr("Edit properties for object").arg(count));
  else
    group.SetText(tr("Edit %1 for object").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated)));

  FLOWDB.Submit(group);
}

void LibraryView::UpdateInspectorData()
{
  InspectorData inspector_data;
  ToInspectorData(inspector_data);
  if (inspector_data_ == inspector_data)
    return;

  inspector_data_ = inspector_data;
  emit inspectorDataChanged(inspector_data_);
}

void LibraryView::onInspectorDataEdited(const InspectorData& inspector_data)
{
  ApplyInspectorData(inspector_data);
}

QMimeData* LibraryView::mimeData(const QList<QTreeWidgetItem*> items) const
{
  ObjectKeyList object_list;

  for (QList<QTreeWidgetItem*>::const_iterator i = items.begin(); i != items.end(); ++i)
  {
    QTreeWidgetItem* item = *i;
    if (GetItemType(item) == ItemType::kObject)
      object_list.Add(GetObjectKey(item));
  }

  MimeData mime;
  mime.SetObjectList(object_list);
  return mime.ToQMimeData();
}

bool LibraryView::CanDrop(QDropEvent* event) const
{
  QTreeWidgetItem* item = tree_->itemAt(event->position().toPoint());
  if (GetItemType(item) != ItemType::kObject)
    return false;  // can only re-order objects

  MimeData mime(event->mimeData());
  const ObjectKeyList& keys = mime.GetObjectList();
  const ObjectKeyList::TypeLookup types = keys.typeLookup();
  if (types.size() != 1)
    return false;  // must be a single object type

  return (types.begin()->first == GetObjectType(item));  // can only re-order objects of same type
}

void LibraryView::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}

AddAction::AddAction(size_t count)
  : QAction(QString::number(count))
  , count_(count)
{
  connect(this, &AddAction::triggered, this, &AddAction::onTriggered);
}

void AddAction::onTriggered(bool /*checked*/)
{
  emit add(count_);
}
}  // namespace flow
