#pragma once
#include "flow_ui_timeline_view.h"

#include <optional>

namespace flow
{
class HeaderItem;

typedef std::map<int, std::shared_ptr<HeaderItem>> HeaderItems;
typedef std::vector<std::shared_ptr<HeaderItem>> HeaderPool;

class LineEditPopup : public QWidget
{
  Q_OBJECT

public:
  LineEditPopup(const QUuid& id, int layer, const QString& text, QWidget* parent = nullptr);

  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  int GetLayer() const { return layer_; }
  void SetLayer(int layer) { layer_ = layer; }
  const QString& GetOldText() const { return old_text_; }
  void SetOldText(const QString& text) { old_text_ = text; }
  QLineEdit& GetEdit() { return *edit_; }

Q_SIGNALS:
  void editingFinished(const QUuid& id, int layer, const QString& old_text, const QString& new_text);

private Q_SLOTS:
  void onReturnPressed();

private:
  QUuid id_;
  int layer_ = -1;
  QString old_text_;
  QLineEdit* edit_ = nullptr;
};

class HeaderItem
{
public:
  struct Layer
  {
    QString name;
    bool selected = false;
  };

  typedef std::vector<Layer> LayerList;

  HeaderItem() = default;

  size_t GetIndex() const { return index_; }
  void SetIndex(size_t index) { index_ = index; }
  const QUuid& GetTrackId() const { return track_id_; }
  void SetTrackId(const QUuid& id) { track_id_ = id; }
  const QString& GetName() const { return name_; }
  void SetName(const QString& name) { name_ = name; }
  QString GetLayerName(int index) const;
  const std::optional<LayerList>& GetLayers() const { return layers_; }
  void SetLayers(const std::optional<LayerList>& layers) { layers_ = layers; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  const TimelineItem::Flags& GetFlags() const { return flags_; }
  void SetFlags(const TimelineItem::Flags& flags) { flags_ = flags; }
  bool TestFlag(TimelineItem::Flag flag) const { return TimelineItem::TestItemFlag(flags_, flag); }
  void SetFlag(TimelineItem::Flag flag, bool b) { TimelineItem::SetItemFlag(flags_, flag, b); }
  void Paint(QPainter& painter, const QPoint& offset, const QColor& color, bool focus, bool hover, bool hover_branch, int hover_layer);
  QRect GetBranchRect() const;
  QRect GetNameRect() const;
  QRect GetShortcutRect() const;
  QRect GetLayerRect(int index) const;
  int GetLayerForPos(const QPoint& pos) const;
  int sizeHint(QWidget& widget) const;
  void UpdateLayout();
  bool GetLayerSelected(int index) const;
  void SetLayerSelected(int index, bool selected);
  void ClearSelection();
  bool HasShortcut() const { return (index_ < 9); }

private:
  size_t index_ = 0;
  QUuid track_id_;
  QString name_;
  std::optional<LayerList> layers_;
  QRect rect_;
  int row_height_ = 0;
  TimelineItem::Flags flags_;
};

class TrackView : public QWidget
{
  Q_OBJECT

public:
  TrackView(QWidget* parent = nullptr);

  void SyncTracks(TimelineView& timeline);
  void SyncScroll(TimelineView& timeline);
  QSize sizeHint() const override { return QSize(400, 1080); }
  bool event(QEvent* event) override;

private Q_SLOTS:
  void onScrollValueChanged(int value);
  void onEditingFinished(const QUuid& id, int layer, const QString& old_text, const QString& new_text);
  void onDeleteTriggered(bool /*checked*/) { DeleteSelected(); }
  void onExpandTriggered(bool /*checked*/) { ExpandSelected(true); }
  void onCollapseTriggered(bool /*checked*/) { ExpandSelected(false); }
  void onExpandAllTriggered(bool /*checked*/) { ExpandAll(true); }
  void onCollapseAllTriggered(bool /*checked*/) { ExpandAll(false); }
  void onAddTrackTriggered(bool /*checked*/) { AddTrack(); }

protected:
  void resizeEvent(QResizeEvent* event) override;
  void paintEvent(QPaintEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;
  void leaveEvent(QEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;

private:
  struct SelectionKey
  {
    std::shared_ptr<HeaderItem> item;
    int layer = -1;

    explicit SelectionKey(const std::shared_ptr<HeaderItem>& Item = std::shared_ptr<HeaderItem>(), int Layer = -1)
      : item(Item)
      , layer(Layer)
    {
    }

    bool operator==(const SelectionKey& other) const { return item == other.item && layer == other.layer; }
    bool operator!=(const SelectionKey& other) const { return !operator==(other); }
  };

  struct SelectionKeyHasher
  {
    std::size_t operator()(const SelectionKey& key) const;
  };

  struct SavedSelectionKey
  {
    QUuid id;
    std::optional<QString> layer;

    explicit SavedSelectionKey(const QUuid& Id = QUuid(), const std::optional<QString>& Layer = std::nullopt)
      : id(Id)
      , layer(Layer)
    {
    }
  };

  typedef std::vector<SavedSelectionKey> SavedSelection;

  typedef std::vector<SelectionKey> SelectionItemList;
  typedef std::unordered_map<SelectionKey, size_t, SelectionKeyHasher> SelectionItemLookup;

  struct Selection
  {
    SelectionItemList items;
    SelectionItemLookup lookup;
    bool layers = false;

    void Clear();
    void Select(const std::shared_ptr<HeaderItem>& item, int layer, Qt::KeyboardModifiers mods);
    void Save(SavedSelection& save) const;
  };

  struct Mouse
  {
    bool over = false;
    QPoint pos;
    std::shared_ptr<HeaderItem> header;
    std::shared_ptr<HeaderItem> grabbed;
    std::shared_ptr<HeaderItem> insert_after;
    bool branch = false;
    int layer = -1;
    Selection selection;

    void Reset();
  };

  typedef std::unordered_set<QString> LayerSet;
  typedef std::unordered_map<QUuid, LayerSet, QUuidHasher> TrackLayers;

  QScrollBar* h_scroll_ = nullptr;
  int scroll_content_;
  QRect view_rect_;
  int track_scroll_offset_ = 0;
  HeaderItems headers_;
  HeaderPool pool_;
  Mouse mouse_;

  void UpdateLayout();
  void UpdateScrollBar();
  void PaintHeaders(QPainter& painter, const QPoint& offset, const QStyleOption& opt);
  void PaintDrag(QPainter& painter, const QPoint& offset);
  void HandleMouseEvent(QMouseEvent* event);
  std::shared_ptr<HeaderItem> HeaderForPos(int y);
  std::shared_ptr<HeaderItem> HeaderForTrackId(const QUuid& id);
  std::shared_ptr<HeaderItem> InsertAfterForPos(int y);
  bool BranchForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos);
  bool ShortcutForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos);
  int LayerForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos);
  void SetSelection(const SavedSelection& selection);
  void ReorderSelected();
  void DeleteSelected();
  void ExpandSelected(bool expand);
  void ToggleTrackExpanded(const QUuid& id);
  void ExpandAll(bool expand);
  void AddTrack();
};
}  // namespace flow
