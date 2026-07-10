#pragma once
#include "etc_qt_widgets.h"
#include "flow_database.h"
#include "flow_time.h"
#include "flow_track_object.h"
#include "flow_event_object.h"
#include "flow_sequence_object.h"
#include "flow_ui_inspector_data.h"
#include "flow_audio.h"

#include <map>
#include <optional>
#include <bitset>
#include <unordered_set>

namespace flow
{
class TimelineView;
class KeyframeItem;
class AnimationItem;
class BookmarkItem;
class EventItem;
class TrackItem;
class CmdGroup;
class Animation;
class Keyframe;
class Bookmark;

typedef std::map<int, std::shared_ptr<KeyframeItem>> KeyframeItems;
typedef std::vector<std::shared_ptr<KeyframeItem>> KeyframePool;
typedef std::unordered_set<std::shared_ptr<KeyframeItem>> KeyframeSet;

typedef std::map<int, std::shared_ptr<AnimationItem>> AnimationItems;
typedef std::vector<std::shared_ptr<AnimationItem>> AnimationPool;
typedef std::unordered_set<std::shared_ptr<AnimationItem>> AnimationSet;

typedef std::map<int, std::shared_ptr<EventItem>> EventItems;
typedef std::vector<std::shared_ptr<EventItem>> EventPool;
typedef std::unordered_set<std::shared_ptr<EventItem>> EventSet;

typedef std::map<int, std::shared_ptr<TrackItem>> TrackItems;
typedef std::vector<std::shared_ptr<TrackItem>> TrackPool;
typedef std::unordered_set<std::shared_ptr<TrackItem>> TrackSet;

typedef std::map<int, std::shared_ptr<BookmarkItem>> BookmarkItems;
typedef std::vector<std::shared_ptr<BookmarkItem>> BookmarkPool;
typedef std::unordered_set<std::shared_ptr<BookmarkItem>> BookmarkSet;

typedef std::map<QString, QRect> AnimationLayers;

struct EditEventItem
{
  std::shared_ptr<EventItem> item;
  std::shared_ptr<EventItem> edit;
};

typedef std::vector<EditEventItem> EditEventItemList;
typedef std::unordered_map<QUuid, size_t, QUuidHasher> EditEventItemLookup;

struct EditKeyframeItem
{
  std::shared_ptr<KeyframeItem> item;
  std::shared_ptr<KeyframeItem> edit;
};

typedef std::vector<EditKeyframeItem> EditKeyframeItemList;
typedef std::unordered_map<QUuid, size_t, QUuidHasher> EditKeyframeItemLookup;

struct EditBookmarkItem
{
  std::shared_ptr<BookmarkItem> item;
  std::shared_ptr<BookmarkItem> edit;
};

typedef std::vector<EditBookmarkItem> EditBookmarkItemList;
typedef std::unordered_map<QUuid, size_t, QUuidHasher> EditBookmarkItemLookup;

struct ItemPools
{
  KeyframePool keyframes;
  AnimationPool animations;
  BookmarkPool bookmarks;
  EventPool events;
  TrackPool tracks;
};

enum class EditMode
{
  kNone,
  kEvents,
  kKeyframes,
  kBookmarks
};

namespace TimelineItem
{
enum class CursorType
{
  kDefault,
  kLeftResize,
  kRightResize
};

enum class Flag
{
  kHover = 0,
  kSelected,
  kEditing,

  kCount
};

enum UI
{
  kEventMargin = 4,
  kKeyframeMargin = 8,
  kIconSize = 16,
  kRoundedRectCorner = 3
};

typedef std::bitset<static_cast<size_t>(Flag::kCount)> Flags;

struct Cursor
{
  CursorType type = CursorType::kDefault;
  QPoint offset;
};

struct ItemCursor
{
  std::shared_ptr<EventItem> event;
  std::shared_ptr<AnimationItem> animation;
  std::shared_ptr<KeyframeItem> keyframe;
  std::shared_ptr<BookmarkItem> bookmark;
  bool playhead = false;
  Cursor cursor;
};

struct RectQuery
{
  EditMode mode = EditMode::kNone;
  EventSet event_ignore_list;
  EventSet events;
  KeyframeSet keyframe_ignore_list;
  KeyframeSet keyframes;
  BookmarkSet bookmark_ignore_list;
  BookmarkSet bookmarks;
};

bool TestItemFlag(const TimelineItem::Flags& flags, TimelineItem::Flag flag);
void SetItemFlag(TimelineItem::Flags& flags, TimelineItem::Flag flag, bool b);
}  // namespace TimelineItem

class BookmarkItem
{
public:
  BookmarkItem() = default;

  const Time& GetTime() const { return time_; }
  void SetTime(const Time& t) { time_ = t; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  IconType GetIcon() const { return icon_; }
  void SetIcon(IconType icon) { icon_ = icon; }
  const TimelineItem::Flags& GetFlags() const { return flags_; }
  void SetFlags(const TimelineItem::Flags& flags) { flags_ = flags; }
  bool TestFlag(TimelineItem::Flag flag) const { return TimelineItem::TestItemFlag(flags_, flag); }
  void SetFlag(TimelineItem::Flag flag, bool b) { TimelineItem::SetItemFlag(flags_, flag, b); }
  void Paint(QPainter& painter, const QPoint& offset);

private:
  Time time_;
  QUuid id_;
  QRect rect_;
  IconType icon_ = IconType::kBookmark;
  TimelineItem::Flags flags_;
};

class KeyframeItem
{
public:
  KeyframeItem() = default;

  const Time& GetTime() const { return time_; }
  void SetTime(const Time& t) { time_ = t; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  const QUuid& GetAnimationId() const { return animation_id_; }
  void SetAnimationId(const QUuid& animation_id) { animation_id_ = animation_id; }
  const QUuid& GetEventId() const { return event_id_; }
  void SetEventId(const QUuid& event_id) { event_id_ = event_id; }
  const QUuid& GetTrackId() const { return track_id_; }
  void SetTrackId(const QUuid& track_id) { track_id_ = track_id; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  const TimelineItem::Flags& GetFlags() const { return flags_; }
  void SetFlags(const TimelineItem::Flags& flags) { flags_ = flags; }
  bool TestFlag(TimelineItem::Flag flag) const { return TimelineItem::TestItemFlag(flags_, flag); }
  void SetFlag(TimelineItem::Flag flag, bool b) { TimelineItem::SetItemFlag(flags_, flag, b); }
  const KeyframeData& GetData() const { return data_; }
  void SetData(const KeyframeData& data) { data_ = data; }
  void Paint(QPainter& painter, TimelineItem::Flags flags, const QPoint& offset);
  QString GetAnimationOsc() const;

private:
  Time time_;
  QUuid id_;
  QUuid animation_id_;
  QUuid event_id_;
  QUuid track_id_;
  QRect rect_;
  TimelineItem::Flags flags_;
  KeyframeData data_;
};

class AnimationItem
{
public:
  AnimationItem() = default;
  AnimationItem(const AnimationItem& other) { operator=(other); }
  AnimationItem& operator=(const AnimationItem& other);

  size_t GetIndex() const { return index_; }
  void SetIndex(size_t index) { index_ = index; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  const QUuid& GetEventId() const { return event_id_; }
  void SetEventId(const QUuid& event_id) { event_id_ = event_id; }
  const QUuid& GetTrackId() const { return track_id_; }
  void SetTrackId(const QUuid& track_id) { track_id_ = track_id; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  const TimelineItem::Flags& GetFlags() const { return flags_; }
  void SetFlags(const TimelineItem::Flags& flags, bool include_children = false);
  bool TestFlag(TimelineItem::Flag flag) const { return TimelineItem::TestItemFlag(flags_, flag); }
  void SetFlag(TimelineItem::Flag flag, bool b) { TimelineItem::SetItemFlag(flags_, flag, b); }
  const KeyframeItems& GetKeyframes() const { return keyframes_; }
  void Paint(QPainter& painter, const QRect& view_rect, bool sorted, TimelineItem::Flags flags, const QPoint& offset);
  std::shared_ptr<KeyframeItem> KeyframeItemForPos(int x);
  void RefreshKeyframes(TimelineView& view, const Time& t, const Animation& animation, ItemPools& pools);
  std::shared_ptr<KeyframeItem> KeyframeItemForId(const QUuid& id);
  void AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query);

private:
  struct Graphic
  {
    QImage img;
    KeyframeData left;
    KeyframeData right;
  };

  size_t index_ = 0;
  QUuid id_;
  QUuid event_id_;
  QUuid track_id_;
  QRect rect_;
  TimelineItem::Flags flags_;
  KeyframeItems keyframes_;
  Graphic graphic_;

  void PaintGraphic(QPainter& painter, std::shared_ptr<KeyframeItem> left, std::shared_ptr<KeyframeItem> right, TimelineItem::Flags flags, const QPoint& offset);
  void PaintGraphicColorGradient(QPainter& painter, std::shared_ptr<KeyframeItem> left, std::shared_ptr<KeyframeItem> right, TimelineItem::Flags flags, const QPoint& offset);
};

class EventItem
{
public:
  EventItem() = default;
  EventItem(const EventItem& other) { operator=(other); }
  EventItem& operator=(const EventItem& other);

  const Time& GetTime() const { return time_; }
  void SetTime(const Time& t) { time_ = t; }
  const Time& GetDuration() const { return duration_; }
  void SetDuration(const Time& duration) { duration_ = duration; }
  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  bool GetRepeat() const { return repeat_; }
  void SetRepeat(bool repeat) { repeat_ = repeat; }
  float GetFPS() const { return fps_; }
  void SetFPS(float fps) { fps_ = fps; }
  const QUuid& GetTrackId() const { return track_id_; }
  void SetTrackId(const QUuid& track_id) { track_id_ = track_id; }
  const ObjectKey& GetTarget() const { return target_; }
  void SetTarget(const ObjectKey& target) { target_ = target; }
  const std::optional<size_t>& GetEditTrackIndex() const { return edit_track_index_; }
  void SetEditTrackIndex(const std::optional<size_t>& index) { edit_track_index_ = index; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  QRect GetTopRect() const { return QRect(rect_.x(), rect_.y(), rect_.width(), row_height_); }
  const QColor& GetColor() const { return color_; }
  void SetColor(const QColor& color) { color_ = color; }
  const QString& GetText() const { return text_; }
  void SetText(const QString& text) { text_ = text; }
  const std::optional<Time>& GetResizeMin() const { return resize_min_; }
  void SetResizeMin(const std::optional<Time>& resize_min) { resize_min_ = resize_min; }
  const std::optional<Time>& GetResizeMax() const { return resize_max_; }
  void SetResizeMax(const std::optional<Time>& resize_max) { resize_max_ = resize_max; }
  const TimelineItem::Flags& GetFlags() const { return flags_; }
  void SetFlags(const TimelineItem::Flags& flags, bool include_children = false);
  bool TestFlag(TimelineItem::Flag flag) const { return TimelineItem::TestItemFlag(flags_, flag); }
  void SetFlag(TimelineItem::Flag flag, bool b) { TimelineItem::SetItemFlag(flags_, flag, b); }
  const AnimationItems& GetAnimations() const { return animations_; }
  void Paint(QPainter& painter, const QRect& view_rect, bool sorted, const QPoint& offset, const EditKeyframeItemLookup* keyframes);
  void RefreshAnimations(TimelineView& view, const EventObject& event, const std::optional<AnimationLayers>& layers, ItemPools& pools);
  std::shared_ptr<AnimationItem> AnimationItemForPos(int y);
  std::optional<TimelineItem::ItemCursor> CursorForPos(const QPoint& pos);
  std::shared_ptr<AnimationItem> AnimationItemForId(const QUuid& id);
  std::shared_ptr<KeyframeItem> KeyframeItemForId(const QUuid& animation_id, const QUuid& keyframe_id);
  void AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query);

private:
  Time time_;
  Time duration_;
  bool repeat_ = false;
  float fps_ = 30.0f;
  QUuid id_;
  QUuid track_id_;
  ObjectKey target_;
  std::optional<size_t> edit_track_index_;
  QRect rect_;
  int row_height_ = 0;
  QColor color_;
  QString text_;
  std::optional<Time> resize_min_;
  std::optional<Time> resize_max_;
  TimelineItem::Flags flags_;
  AnimationItems animations_;
};

class TrackItem
{
public:
  TrackItem() = default;

  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  const QRect& GetRect() const { return rect_; }
  void SetRect(const QRect& rect) { rect_ = rect; }
  const EventItems& GetEvents() const { return events_; }
  const std::optional<AnimationLayers>& GetAnimationLayers() const { return layers_; }
  void Paint(QPainter& painter, const QRect& view_rect, const QPoint& offset, std::shared_ptr<TrackItem> highlight_track);
  void RefreshEvents(TimelineView& view, const TrackObject& track, ItemPools& pools);
  std::shared_ptr<EventItem> EventItemForPos(int x, int margin);
  std::shared_ptr<EventItem> EventItemForId(const QUuid& id);
  TimelineItem::ItemCursor CursorForPos(const QPoint& pos);
  void AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query);
  int GetEventListWidth() const;

private:
  QUuid id_;
  QRect rect_;
  EventItems events_;
  std::optional<AnimationLayers> layers_;  // nullopt = no layers, empty = collapsed, filled = expanded
};

class TimelineView : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  TimelineView(QWidget* parent = nullptr);
  ~TimelineView() override;

  QSize sizeHint() const override { return QSize(1920, 1080); }
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
  Time TimeForPos(int x, bool scroll = true, bool snap = false) const;
  int PosForTime(const Time& t, bool scroll = true) const;
  const QRect& GetTimeRect() const { return time_rect_; }
  const TrackItems& GetTrackItems() const { return tracks_; }
  QPoint GetScrollOffset() const { return QPoint(h_scroll_->value(), v_scroll_->value()); }
  void HandleWheel(QWheelEvent* event);

  static void InitNewTrack(TrackObject& track);

Q_SIGNALS:
  void tracksChanged();
  void scrollChanged();
  void inspectorDataChanged(const InspectorData& inspector_data);

public Q_SLOTS:
  void onInspectorDataEdited(const InspectorData& inspector_data);

private Q_SLOTS:
  void onScrollValueChanged(int value);
  void onExpandTrackTriggered(bool /*checked*/) { ExpandTrack(menu_data_.track_id, true); }
  void onCollapseTrackTriggered(bool /*checked*/) { ExpandTrack(menu_data_.track_id, false); }
  void onExpandAllTriggered(bool /*checked*/) { ExpandAllTracks(true); }
  void onCollapseAllTriggered(bool /*checked*/) { ExpandAllTracks(false); }
  void onAddLayerTriggered(bool checked);
  void onAddKeyframeTriggered(bool checked);
  void onAddBookmarkTriggered(bool /*checked*/) { AddBookmark(menu_data_.t, /*pause*/ false); }
  void onAddPauseBookmarkTriggered(bool /*checked*/) { AddBookmark(menu_data_.t, /*pause*/ true); }
  void onMoveAudioTriggered(bool checked);
  void onAddLayer(const QString& name);
  void onDeleteTriggered(bool checked);
  void onTrimTriggered(bool checked);
  void onFillLeftTriggered(bool /*checked*/) { FillSelected(/*left*/ true, /*right*/ false); }
  void onFillRightTriggered(bool /*checked*/) { FillSelected(/*left*/ false, /*right*/ true); }
  void onFillAllTriggered(bool /*checked*/) { FillSelected(/*left*/ true, /*right*/ true); }
  void onSetTemplateTriggered(bool checked);
  void onLoadNestedSequenceTriggered(bool checked);
  void onSeekTriggered(bool checked);
  void onCustomContextMenuRequested(const QPoint& pos);
  void UpdateAutoScroll();
  void onAudioImagerFinished(const QImage& image, const QAudioFormat& format, double seconds);

protected:
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void paintEvent(QPaintEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dragLeaveEvent(QDragLeaveEvent* event) override;
  void dragMoveEvent(QDragMoveEvent* event) override;
  void dropEvent(QDropEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;
  void leaveEvent(QEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;

private:
  typedef std::unordered_map<QUuid, TrackObject::EventList, QUuidHasher> EditTracks;
  typedef std::map<size_t, TrackObject> NewTracks;
  typedef std::vector<EventObject> EditEvents;
  typedef std::unordered_map<QUuid, EventObject::AnimationList, QUuidHasher> EditKeyframes;
  typedef std::unordered_map<QUuid, SequenceObject::BookmarkList, QUuidHasher> EditBookmarks;

  struct Grabbed
  {
    size_t index = 0;
    bool playhead = false;
    TimelineItem::Cursor cursor;
  };

  struct EditBounds
  {
    bool valid = false;
    int min_track_delta = 0;
    int max_track_delta = 0;
    Time min_time_delta;
  };

  struct Edits
  {
    EditEventItemList event_list;
    EditEventItemLookup event_lookup;
    EditKeyframeItemList keyframe_list;
    EditKeyframeItemLookup keyframe_lookup;
    EditBookmarkItemList bookmark_list;
    EditBookmarkItemLookup bookmark_lookup;
    std::optional<Grabbed> grabbed;
    EditTracks tracks;                 // event list for tracks, excluding the events being edited
    std::optional<EditBounds> bounds;  // bounds for translation
    bool dirty = false;

    void Clear();
    EditEventItem* GetGrabbedEvent();
    EditKeyframeItem* GetGrabbedKeyframe();
    EditBookmarkItem* GetGrabbedBookmark();
    EditEventItem* EditEventItemForId(const QUuid& id);
    void Select(TimelineItem::ItemCursor item_cursor, Qt::KeyboardModifiers mods);
    void OnSelectionChanged(std::shared_ptr<EventItem> item);
    const TrackObject::EventList& GetEditTrack(const QUuid& id);
    void InitBounds();
    EditMode GetEditMode();
    void ToInspectorData(InspectorData& data) const;
    void ApplyInspectorData(const InspectorData& data);
    void ApplyInspectorDataForEvents(const InspectorData& data);
    void ApplyInspectorDataForKeyframes(const InspectorData& data);
  };

  struct DragRect
  {
    std::optional<QPoint> anchor;
    QRect rect;
    bool active = false;
    TimelineItem::RectQuery query;
  };

  struct Mouse
  {
    bool over = false;
    QPoint pos;
    std::optional<QPoint> delta;
    TimelineItem::ItemCursor item_cursor;
    Edits edits;
    DragRect drag_rect;
  };

  struct AutoScroll
  {
    bool active = false;
    QPoint direction;
    QPointF delta;
    QTimer* timer = nullptr;
    QElapsedTimer elapsed_timer;
  };

  struct MenuData
  {
    Time t;
    QUuid track_id;
    QUuid event_id;
    QUuid animation_id;
    size_t animation_index = 0;
    ObjectKey target;
  };

  struct Playhead
  {
    Time t;
    QRect rect;
  };

  struct Audio
  {
    bool dirty = false;
    bool generating = false;
    qreal dpr = 1;
    qreal pixelsPerSecond = 0;
    Time t;
    float time_scale_for_fps = 1;
    AudioImager imager;
    QImage img;
    double seconds = 0;
  };

  struct TimeData
  {
    Time::Format format = Time::Format::kInvalid;
    double scale = 0;
  };

  struct TimeStep
  {
    TimeData time_data;
    Time major;
    Time minor;
  };

  QScrollBar* v_scroll_ = nullptr;
  QScrollBar* h_scroll_ = nullptr;
  QSize scroll_content_;
  QRect view_rect_;
  int sequence_end_x_ = 0;
  BookmarkItems bookmarks_;
  TrackItems tracks_;
  ItemPools pools_;
  int track_height_ = 24;
  QRect time_rect_;
  QRect bookmark_rect_;
  QRect playhead_rect_;
  Time::Format time_format_ = Time::Format::kDefault;
  double time_scale_ = 1;
  TimeStep time_step_;
  Time new_event_duration_ = Time::ForSeconds(1);
  std::optional<QPoint> drag_;
  Mouse mouse_;
  AutoScroll auto_scroll_;
  MenuData menu_data_;
  InspectorData inspector_data_;
  Playhead playhead_;
  Audio audio_;
  Time snap_ = Time::ForFrames(1);
  ObjectDirtyFlags dirty_;

  void UpdateLayout();
  void Refresh();
  void RefreshSequence();
  void RefreshBookmarks();
  void RefreshSettings();
  void RefreshEngine();
  void RefreshAudio();
  void SetTrackHeight(int height);
  void SetFrameWidth(int width);
  void SetTimeFormat(Time::Format format);
  void SetTimeScale(double scale);
  void PaintBookmarks(QPainter& painter, const QPoint& offset);
  void PaintAudio(QPainter& painter, const QStyleOption& opt, const QPoint& offset);
  void PaintTime(QPainter& painter, const QStyleOption& opt, const QPoint& offset);
  void PaintTracks(QPainter& painter, const QPoint& offset);
  void PaintDrag(QPainter& painter, const QStyleOption& opt);
  void PaintMouse(QPainter& painter, const QStyleOption& opt);
  void PaintMouse(QPainter& painter, const QStyleOption& opt, const QPoint& pos, const QColor& color);
  void PaintPlayhead(QPainter& painter, const QStyleOption& opt);
  void PaintOutOfBounds(QPainter& painter, const QStyleOption& opt, const QPoint& offset);
  void PaintDragRect(QPainter& painter, const QStyleOption& opt);
  std::shared_ptr<TrackItem> TrackItemForId(const QUuid& id);
  std::shared_ptr<TrackItem> TrackItemForPos(int y);
  std::shared_ptr<EventItem> EventItemForKeyframeItem(const std::shared_ptr<KeyframeItem>& keyframe);
  std::shared_ptr<BookmarkItem> BookmarkItemForId(const QUuid& id);
  std::shared_ptr<BookmarkItem> BookmarkItemForPos(const QPoint& pos);
  TimelineItem::ItemCursor CursorForPos(const QPoint& pos);
  void ItemsForRect(const QRect& r, TimelineItem::RectQuery& query);
  void AddBookmarksForRect(const QRect& r, TimelineItem::RectQuery& query);
  bool DropObjectKey(const SequenceObject& seq, std::shared_ptr<const TrackObject> track, const Time& t, const ObjectKey& key, ObjectKeyList& new_tracks, CmdGroup& group,
                     EditEventItemList& selection);
  void HandleMouseEvent(QMouseEvent* event);
  void HandleMousePress(QMouseEvent* event);
  void HandleMouseRelease(QMouseEvent* event);
  void HandleMouseMove(QMouseEvent* event);
  void ScaleKeyframesForEventResize();
  void ResizeItem(std::shared_ptr<EventItem> item, Time t, bool left);
  void TranslateKeyframeItem(EditKeyframeItem& edit_keyframe, Time t, bool delta);
  void TranslateBookmarkItem(EditBookmarkItem& edit_bookmarks, Time t, bool delta);
  void HandleMouseResize(QMouseEvent* event, bool left);
  void HandleMouseGrabbed(QMouseEvent* event);
  void HandleMouseTranslate(QMouseEvent* event);
  void HandleMousePlayheadTranslate(QMouseEvent* event);
  void HandleMouseEventTranslate(QMouseEvent* event);
  void HandleMouseKeyframeTranslate(QMouseEvent* event);
  void HandleMouseBookmarkTranslate(QMouseEvent* event);
  void FinishMouseEdits();
  void FinishMouseEventEdits();
  void FinishMouseKeyframeEdits();
  void FinishMouseBookmarkEdits();
  void UpdateScrollBars();
  void SetSelection(const EditEventItemList& event_selection, const EditKeyframeItemList& keyframe_selection, const EditBookmarkItemList& bookmark_selection);
  void DeleteSelected();
  void DeleteSelectedEvents();
  void DeleteSelectedKeyframes();
  void DeleteSelectedBookmarks();
  void UpdateInspectorData();
  void AddBookmark(const Time& t, bool pause);
  void ExpandTrack(const QUuid& id, bool expand);
  void ExpandAllTracks(bool expand);
  void ZoomTimeScale(QWheelEvent* event);
  void FillSelected(bool left, bool right);
  bool ShouldPromptForNewLayerName() const;
};
}  // namespace flow
