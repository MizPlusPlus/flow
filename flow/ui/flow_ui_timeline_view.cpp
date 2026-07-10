#include "flow_ui_timeline_view.h"
#include "flow_ui_timeline_view.h"
#include "flow_ui_mime_data.h"
#include "flow_ui_add_layer_popup.h"
#include "flow_settings_object.h"
#include "flow_engine_object.h"
#include "flow_audio_object.h"
#include "flow_runtime_object.h"
#include "flow_lib.h"
#include "flow_cmd.h"

#include "etc_compiler.h"

#include "flow_leak_detector.h"

namespace flow
{
namespace TimelineItem
{
bool TestItemFlag(const TimelineItem::Flags& flags, TimelineItem::Flag flag)
{
  size_t index = static_cast<size_t>(flag);
  return (index < flags.size() && flags[index]);
}

void SetItemFlag(TimelineItem::Flags& flags, TimelineItem::Flag flag, bool b)
{
  size_t index = static_cast<size_t>(flag);
  if (index < flags.size())
    flags[index] = b;
}
}  // namespace TimelineItem

void BookmarkItem::Paint(QPainter& painter, const QPoint& offset)
{
  QRect r = rect_.translated(offset);

  IconKey icon_key(icon_, rect_.size(), painter.device()->devicePixelRatioF());

  if (TestFlag(TimelineItem::Flag::kEditing))
  {
    painter.setOpacity(0.15);
  }
  else
  {
    if (TestFlag(TimelineItem::Flag::kSelected))
    {
      icon_key.pen = Qt::white;
    }
    else if (TimelineItem::TestItemFlag(flags_, TimelineItem::Flag::kHover))
      icon_key.brush = icon_key.brush.lighter(125);
  }

  const QImage& icon = FLOWICONS.Get(icon_key);
  if (icon.isNull())
    return;

  QSize icon_size = icon.size();
  if (icon.devicePixelRatioF() > 0)
    icon_size /= icon.devicePixelRatioF();

  painter.drawImage(r.x() + qRound((r.width() - icon_size.width()) / 2.0), r.y() + qRound((r.height() - icon_size.height()) / 2.0), icon);
  painter.setOpacity(1);
}

void KeyframeItem::Paint(QPainter& painter, TimelineItem::Flags flags, const QPoint& offset)
{
  QRect r = rect_.translated(offset);

  IconKey icon_key((data_.type == ValueType::kTrigger) ? IconType::kTriggerKeyframe : IconType::kKeyframe, rect_.size(), painter.device()->devicePixelRatioF());

  if (TimelineItem::TestItemFlag(flags_ | flags, TimelineItem::Flag::kEditing))
  {
    painter.setOpacity(0.15);
  }
  else
  {
    if (TimelineItem::TestItemFlag(flags_, TimelineItem::Flag::kSelected))
    {
      icon_key.pen = icon_key.brush;
      icon_key.brush = Qt::white;
    }
    else if (TimelineItem::TestItemFlag(flags_, TimelineItem::Flag::kHover))
      icon_key.brush = icon_key.brush.darker(200);
  }

  const QImage& icon = FLOWICONS.Get(icon_key);
  if (icon.isNull())
    return;

  QSize icon_size = icon.size();
  if (icon.devicePixelRatioF() > 0)
    icon_size /= icon.devicePixelRatioF();

  painter.drawImage(r.x() + qRound((r.width() - icon_size.width()) / 2.0), r.y() + qRound((r.height() - icon_size.height()) / 2.0), icon);
  painter.setOpacity(1);
}

QString KeyframeItem::GetAnimationOsc() const
{
  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(event_id_);
  if (!event)
    return QString();

  const Animation* anim = event->FindAnimation(animation_id_);
  if (!anim)
    return QString();

  return anim->GetOsc();
}

AnimationItem& AnimationItem::operator=(const AnimationItem& other)
{
  index_ = other.index_;
  id_ = other.id_;
  event_id_ = other.event_id_;
  track_id_ = other.track_id_;
  rect_ = other.rect_;
  flags_ = other.flags_;

  keyframes_.clear();
  for (KeyframeItems::const_iterator i = other.keyframes_.begin(); i != other.keyframes_.end(); ++i)
    keyframes_[i->first] = std::make_shared<KeyframeItem>(*(i->second));

  return (*this);
}

void AnimationItem::SetFlags(const TimelineItem::Flags& flags, bool include_children /*= false*/)
{
  flags_ = flags;

  if (!include_children)
    return;

  for (KeyframeItems::const_iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
    i->second->SetFlags(flags);
}

void AnimationItem::Paint(QPainter& painter, const QRect& view_rect, bool sorted, TimelineItem::Flags flags, const QPoint& offset)
{
  if (keyframes_.empty())
    return;

  QPoint keyframe_offset = rect_.topLeft() + offset;
  flags |= flags_;

  if (sorted)
  {
    // skip to 1st visible keyframe
    KeyframeItems::const_iterator i = keyframes_.upper_bound(-keyframe_offset.x());
    if (i == keyframes_.end() || i != keyframes_.begin())
      --i;

    if ((i->second->GetRect().right() + keyframe_offset.x()) < view_rect.x())
      ++i;  // skip past first non-visible keyframe

    bool first = true;
    for (; i != keyframes_.end(); ++i)
    {
      if (first)
      {
        if (i != keyframes_.begin())
        {
          KeyframeItems::const_iterator prev = i;
          --prev;
          PaintGraphic(painter, prev->second, i->second, flags, keyframe_offset);
        }

        first = false;
      }

      KeyframeItems::const_iterator next = i;
      ++next;
      if (next != keyframes_.end())
        PaintGraphic(painter, i->second, next->second, flags, keyframe_offset);

      if ((i->second->GetRect().x() + keyframe_offset.x()) > view_rect.right())
        break;  // beyond last visible keyframe

      i->second->Paint(painter, flags, keyframe_offset);
    }
  }
  else
  {
    for (KeyframeItems::const_iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
    {
      KeyframeItems::const_iterator next = i;
      ++next;
      if (next == keyframes_.end())
        break;

      if ((i->second->GetRect().x() + keyframe_offset.x()) > view_rect.right())
        continue;  // non-visible gradient

      if ((next->second->GetRect().right() + keyframe_offset.x()) < view_rect.x())
        continue;  // non-visible gradient

      PaintGraphic(painter, i->second, next->second, flags, keyframe_offset);
    }

    for (KeyframeItems::const_iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
    {
      if ((i->second->GetRect().right() + keyframe_offset.x()) < view_rect.x())
        continue;  // non-visible keyframe

      if ((i->second->GetRect().x() + keyframe_offset.x()) > view_rect.right())
        continue;  // non-visible keyframe

      i->second->Paint(painter, flags, keyframe_offset);
    }
  }
}

void AnimationItem::PaintGraphic(QPainter& painter, std::shared_ptr<KeyframeItem> left, std::shared_ptr<KeyframeItem> right, TimelineItem::Flags flags, const QPoint& offset)
{
  if (TimelineItem::TestItemFlag(left->GetFlags() | right->GetFlags(), TimelineItem::Flag::kEditing))
    return;

  if (left->GetData().type == ValueType::kColor || right->GetData().type == ValueType::kColor)
    PaintGraphicColorGradient(painter, left, right, flags, offset);
}

void AnimationItem::PaintGraphicColorGradient(QPainter& painter, std::shared_ptr<KeyframeItem> left, std::shared_ptr<KeyframeItem> right, TimelineItem::Flags flags, const QPoint& offset)
{
  QRect r = right->GetRect().translated(offset);
  r.setRight(r.center().x());
  r.setLeft(left->GetRect().translated(offset).center().x());
  r.setTop(r.y() + qRound((r.height() - TimelineItem::UI::kIconSize) / 2.0));
  r.setHeight(TimelineItem::UI::kIconSize);
  r.adjust(1, 2, -1, -2);

  qreal dpr = 1;
  if (painter.device()->devicePixelRatioF() > 0)
    dpr = painter.device()->devicePixelRatioF();

  r.setWidth(qRound(r.width() * dpr));
  r.setHeight(qRound(r.height() * dpr));

  if (r.isEmpty())
    return;

  // do we need to re-generate the image?
  if (graphic_.img.size() != r.size() || !qFuzzyCompare(graphic_.img.devicePixelRatioF(), dpr) || left->GetData() != graphic_.left || right->GetData() != graphic_.right)
  {
    graphic_.img = QImage(r.width(), r.height(), QImage::Format_ARGB32);
    graphic_.img.setDevicePixelRatio(dpr);
    graphic_.left = left->GetData();
    graphic_.right = right->GetData();

    // compute gradient for 1st row
    QRgb* bits = reinterpret_cast<QRgb*>(graphic_.img.bits());
    float w = static_cast<float>(std::max(1, graphic_.img.width() - 1));
    for (int x = 0; x < graphic_.img.width(); ++x)
    {
      QVector3D value = Keyframe::Lerp(left->GetData(), right->GetData(), x / w);
      QColor color = QColor::fromRgbF(value[0], value[1], value[2]);
      bits[x] = color.rgb();
    }

    // copy to all rows
    if (graphic_.img.bytesPerLine() > 0)
    {
      for (int y = 1; y < graphic_.img.height(); ++y)
        memcpy(graphic_.img.scanLine(y), graphic_.img.scanLine(0), static_cast<size_t>(graphic_.img.bytesPerLine()));
    }
  }

  if (graphic_.img.isNull())
    return;

  qreal old_opacity = painter.opacity();
  if (TimelineItem::TestItemFlag(flags, TimelineItem::Flag::kEditing))
    painter.setOpacity(0.15);

  painter.drawImage(r.topLeft(), graphic_.img);

  painter.setOpacity(old_opacity);
}

std::shared_ptr<KeyframeItem> AnimationItem::KeyframeItemForPos(int x)
{
  if (keyframes_.empty())
    return nullptr;

  std::shared_ptr<KeyframeItem> item;
  KeyframeItems::const_iterator i = keyframes_.upper_bound(x);
  if (i == keyframes_.end())
    item = keyframes_.rbegin()->second;
  else if (i != keyframes_.begin())
    item = (--i)->second;

  if (item && (x < item->GetRect().left() || x > item->GetRect().right()))
    return nullptr;

  return item;
}

void AnimationItem::RefreshKeyframes(TimelineView& view, const Time& t, const Animation& animation, ItemPools& pools)
{
  // move existing items to pool
  pools.keyframes.reserve(keyframes_.size());
  pools.keyframes.clear();
  for (KeyframeItems::iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
    pools.keyframes.push_back(i->second);
  keyframes_.clear();

  // rebuild keyframes, sorted by position
  int half_w = TimelineItem::kKeyframeMargin;
  int w = half_w * 2;
  size_t pool_index = 0;
  const Animation::KeyframeList& keyframes = animation.GetKeyframes();
  for (Animation::KeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
  {
    Time keyframe_time = keyframe_iter->first;
    const Keyframe& keyframe = keyframe_iter->second;

    std::shared_ptr<KeyframeItem> item;
    if (pool_index < pools.keyframes.size())
      item = pools.keyframes[pool_index++];
    else
      item = std::make_shared<KeyframeItem>();

    int x = view.PosForTime(t + keyframe_time, /*scroll*/ false) - view.PosForTime(t, /*scroll*/ false);
    x -= half_w;
    keyframes_[x] = item;

    item->SetId(keyframe.GetId());
    item->SetTime(keyframe_time);
    item->SetAnimationId(animation.GetId());
    item->SetEventId(event_id_);
    item->SetTrackId(track_id_);
    item->SetRect(QRect(x, qRound((rect_.height() - w) / 2.0), w, w));
    item->SetFlags(0);
    item->SetData(keyframe.GetData());
  }

  pools.keyframes.clear();
}

std::shared_ptr<KeyframeItem> AnimationItem::KeyframeItemForId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (KeyframeItems::const_iterator i = keyframes_.begin(); i != keyframes_.end(); ++i)
  {
    if (i->second->GetId() == id)
      return i->second;
  }

  return nullptr;
}

void AnimationItem::AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query)
{
  for (KeyframeItems::const_iterator i = keyframes_.lower_bound(r.left()); i != keyframes_.end(); ++i)
  {
    const std::shared_ptr<KeyframeItem>& keyframe = i->second;
    if (r.right() < keyframe->GetRect().left())
      break;  // remaining events are right of the rect

    if (r.right() < keyframe->GetRect().right() || r.top() > keyframe->GetRect().top() || r.bottom() < keyframe->GetRect().bottom())
      continue;  // not fully contained

    if (query.keyframe_ignore_list.find(keyframe) != query.keyframe_ignore_list.end())
      continue;  // ignore this keyframe

    query.keyframes.insert(keyframe);
    query.mode = EditMode::kKeyframes;
  }
}

EventItem& EventItem::operator=(const EventItem& other)
{
  time_ = other.time_;
  duration_ = other.duration_;
  id_ = other.id_;
  repeat_ = other.repeat_;
  fps_ = other.fps_;
  track_id_ = other.track_id_;
  edit_track_index_ = other.edit_track_index_;
  rect_ = other.rect_;
  row_height_ = other.row_height_;
  color_ = other.color_;
  text_ = other.text_;
  resize_min_ = other.resize_min_;
  resize_max_ = other.resize_max_;
  flags_ = other.flags_;

  animations_.clear();
  for (AnimationItems::const_iterator i = other.animations_.begin(); i != other.animations_.end(); ++i)
    animations_[i->first] = std::make_shared<AnimationItem>(*(i->second));

  return (*this);
}

void EventItem::SetFlags(const TimelineItem::Flags& flags, bool include_children /*= false*/)
{
  flags_ = flags;

  if (!include_children)
    return;

  for (AnimationItems::const_iterator i = animations_.begin(); i != animations_.end(); ++i)
    i->second->SetFlags(flags, include_children);
}

void EventItem::Paint(QPainter& painter, const QRect& view_rect, bool sorted, const QPoint& offset, const EditKeyframeItemLookup* keyframes)
{
  QRect r = rect_;
  r.translate(offset);
  r.adjust(0, 2, -1, -3);
  if (r.width() < 1)
    r.setWidth(1);

  QColor dark = color_.darker(400);

  if (!keyframes)
  {
    if (TestFlag(TimelineItem::Flag::kEditing))
    {
      QColor editing_color = color_;
      editing_color.setAlphaF(0.15f);
      painter.setPen(Qt::NoPen);
      painter.setBrush(editing_color);
    }
    else
    {
      painter.setRenderHint(QPainter::Antialiasing, false);
      painter.fillRect(r, dark);
      painter.setRenderHint(QPainter::Antialiasing, true);

      if (TestFlag(TimelineItem::Flag::kSelected))
      {
        painter.setPen(QPen(Qt::white, 2));
        painter.setBrush(color_);
      }
      else if (TestFlag(TimelineItem::Flag::kHover))
      {
        painter.setPen(Qt::NoPen);
        painter.setBrush(color_.lighter(110));
      }
      else
      {
        painter.setPen(Qt::NoPen);
        painter.setBrush(color_);
      }
    }

    QRect hr = r;
    hr.setHeight(row_height_ - 5);
    painter.drawRoundedRect(hr, TimelineItem::kRoundedRectCorner, TimelineItem::kRoundedRectCorner);

    if (!text_.isEmpty())
    {
      if (hr.left() < 0)
        hr.setLeft(0);
      hr.adjust(TimelineItem::kEventMargin, 0, -TimelineItem::kEventMargin, 0);
      if (!hr.isEmpty())
      {
        painter.setPen(dark);
        painter.drawText(hr, Qt::AlignLeft | Qt::AlignVCenter, painter.fontMetrics().elidedText(text_, Qt::ElideRight, hr.width()));
      }
    }
  }

  if (animations_.empty())
    return;

  QPoint animation_offset = rect_.topLeft() + offset;
  QColor b_color = dark.darker(120);

  if (sorted)
  {
    // skip to 1st visible animation
    AnimationItems::const_iterator i = animations_.upper_bound(-animation_offset.y());
    if (i == animations_.end() || i != animations_.begin())
      --i;

    if ((i->second->GetRect().bottom() + animation_offset.y()) < view_rect.y())
      ++i;  // skip past first non-visible animation

    for (; i != animations_.end(); ++i)
    {
      const std::shared_ptr<AnimationItem>& anim = i->second;
      if ((anim->GetRect().y() + animation_offset.y()) > view_rect.bottom())
        break;  // beyond last visible animation

      if (!TestFlag(TimelineItem::Flag::kEditing) && (anim->GetIndex() % 2) == 0)
      {
        painter.setRenderHint(QPainter::Antialiasing, false);
        QRect lr(r.x(), animation_offset.y() + anim->GetRect().y(), r.width(), anim->GetRect().height());
        painter.fillRect(lr, b_color);
        painter.setRenderHint(QPainter::Antialiasing, true);
      }

      anim->Paint(painter, view_rect, sorted, flags_, animation_offset);
    }
  }
  else
  {
    for (AnimationItems::const_iterator i = animations_.begin(); i != animations_.end(); ++i)
    {
      const std::shared_ptr<AnimationItem>& anim = i->second;
      if ((anim->GetRect().bottom() + animation_offset.y()) < view_rect.y())
        continue;  // non-visible animation

      if ((anim->GetRect().y() + animation_offset.y()) > view_rect.bottom())
        continue;  // non-visible animation

      if (!TestFlag(TimelineItem::Flag::kEditing) && (anim->GetIndex() % 2) == 0)
      {
        painter.setRenderHint(QPainter::Antialiasing, false);
        QRect lr(r.x(), animation_offset.y() + anim->GetRect().y(), r.width(), anim->GetRect().height());
        painter.fillRect(lr, b_color);
        painter.setRenderHint(QPainter::Antialiasing, true);
      }

      anim->Paint(painter, view_rect, sorted, flags_, animation_offset);
    }
  }
}

void EventItem::RefreshAnimations(TimelineView& view, const EventObject& event, const std::optional<AnimationLayers>& layers, ItemPools& pools)
{
  // move existing items to pool
  pools.animations.reserve(animations_.size());
  pools.animations.clear();
  for (AnimationItems::iterator i = animations_.begin(); i != animations_.end(); ++i)
    pools.animations.push_back(i->second);
  animations_.clear();

  row_height_ = rect_.height();

  // rebuild animations, sorted by position
  size_t layer_count = 0;
  if (layers.has_value() && !layers->empty())
  {
    layer_count = layers->size();

    size_t animation_index = 0;
    size_t pool_index = 0;
    Animation dummy;
    dummy.SetId(QUuid());
    for (AnimationLayers::const_iterator layer_iter = layers->begin(); layer_iter != layers->end(); ++layer_iter, ++animation_index)
    {
      const Animation* animation = event.FindAnimationForOsc(layer_iter->first);
      if (!animation)
      {
        dummy.SetOsc(layer_iter->first);
        animation = &dummy;
      }

      const QRect& r = layer_iter->second;

      std::shared_ptr<AnimationItem> item;
      if (pool_index < pools.animations.size())
        item = pools.animations[pool_index++];
      else
        item = std::make_shared<AnimationItem>();

      animations_[r.y()] = item;

      item->SetIndex(animation_index);
      item->SetId(animation->GetId());
      item->SetEventId(id_);
      item->SetTrackId(track_id_);
      item->SetRect(r);
      item->SetFlags(0);

      item->RefreshKeyframes(view, time_, *animation, pools);
    }
  }

  rect_.setHeight(static_cast<int>(layer_count + 1) * row_height_);

  pools.animations.clear();
}

std::shared_ptr<AnimationItem> EventItem::AnimationItemForPos(int y)
{
  if (animations_.empty())
    return nullptr;

  std::shared_ptr<AnimationItem> item;
  AnimationItems::const_iterator i = animations_.upper_bound(y);
  if (i == animations_.end())
    item = animations_.rbegin()->second;
  else if (i != animations_.begin())
    item = (--i)->second;

  if (item && (y < item->GetRect().top() || y > item->GetRect().bottom()))
    return nullptr;

  return item;
}

std::optional<TimelineItem::ItemCursor> EventItem::CursorForPos(const QPoint& pos)
{
  std::shared_ptr<AnimationItem> animation = AnimationItemForPos(pos.y() - rect_.y());
  if (animation)
  {
    TimelineItem::ItemCursor item_cursor;
    item_cursor.animation = animation;

    std::shared_ptr<KeyframeItem> keyframe = animation->KeyframeItemForPos(pos.x() - rect_.x());
    if (keyframe)
    {
      item_cursor.keyframe = keyframe;
      item_cursor.cursor.offset = pos - (rect_.topLeft() + animation->GetRect().topLeft() + item_cursor.keyframe->GetRect().center());
    }
    else
      item_cursor.cursor.offset = pos - (rect_.topLeft() + animation->GetRect().topLeft());

    return item_cursor;
  }
  else if (pos.x() >= (rect_.left() - TimelineItem::kEventMargin) && pos.x() <= (rect_.right() + TimelineItem::kEventMargin) && pos.y() <= (rect_.top() + row_height_ - 1))
  {
    TimelineItem::ItemCursor item_cursor;

    if (pos.x() <= (rect_.left() + TimelineItem::kEventMargin))
      item_cursor.cursor.type = TimelineItem::CursorType::kLeftResize;

    if (pos.x() >= (rect_.right() - TimelineItem::kEventMargin))
      item_cursor.cursor.type = TimelineItem::CursorType::kRightResize;

    item_cursor.cursor.offset = pos - rect_.topLeft();

    return item_cursor;
  }

  return std::nullopt;
}

std::shared_ptr<AnimationItem> EventItem::AnimationItemForId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (AnimationItems::const_iterator i = animations_.begin(); i != animations_.end(); ++i)
  {
    if (i->second->GetId() == id)
      return i->second;
  }

  return nullptr;
}

std::shared_ptr<KeyframeItem> EventItem::KeyframeItemForId(const QUuid& animation_id, const QUuid& keyframe_id)
{
  std::shared_ptr<AnimationItem> animation = AnimationItemForId(animation_id);
  if (!animation)
    return nullptr;

  return animation->KeyframeItemForId(keyframe_id);
}

void EventItem::AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query)
{
  if (animations_.empty())
    return;

  AnimationItems::const_iterator i = animations_.upper_bound(r.top());
  if (i == animations_.end())
  {
    const std::shared_ptr<AnimationItem>& animation = animations_.rbegin()->second;
    if (r.top() <= animation->GetRect().bottom() && r.bottom() >= animation->GetRect().top())
      animation->AddItemsForRect(r.translated(-animation->GetRect().topLeft()), query);
  }
  else
  {
    if (i != animations_.begin())
      --i;

    for (; i != animations_.end(); ++i)
    {
      const std::shared_ptr<AnimationItem>& animation = i->second;
      if (r.top() > animation->GetRect().bottom())
        continue;  // animation is above the rect

      if (r.bottom() < animation->GetRect().top())
        break;  // remaining animations are below the rect

      animation->AddItemsForRect(r.translated(-animation->GetRect().topLeft()), query);
    }
  }
}

void TrackItem::Paint(QPainter& painter, const QRect& view_rect, const QPoint& offset, std::shared_ptr<TrackItem> highlight_track)
{
  QRect r = rect_.translated(0, offset.y());
  bool highlight = (highlight_track.get() == this);
  QColor a_color = (highlight ? QColor(30, 30, 30) : QColor(25, 25, 25));
  QColor b_color = a_color.darker(120);
  painter.setRenderHint(QPainter::Antialiasing, false);
  painter.fillRect(r, a_color);
  if (layers_.has_value() && layers_->size() > 1)
  {
    QRect rr = r;
    rr.setHeight(r.height() / static_cast<int>(layers_->size() + 1));
    for (size_t row = 1; row < layers_->size(); row += 2)
    {
      rr.moveTop(r.y() + static_cast<int>(row * rr.height()));
      painter.fillRect(rr, b_color);
    }
  }
  painter.setPen(QPen(QColor(50, 50, 50), 2));
  painter.drawLine(r.bottomLeft(), r.bottomRight());

  if (events_.empty())
    return;

  // skip to 1st visible event
  int vl = view_rect.left() - offset.x() - TimelineItem::kKeyframeMargin;
  EventItems::const_iterator i = events_.upper_bound(vl);
  if (i == events_.end() || i != events_.begin())
    --i;

  if (i->second->GetRect().right() < vl)
    ++i;  // skip past first non-visible event

  painter.setRenderHint(QPainter::Antialiasing, true);
  int vr = view_rect.right() - offset.x() + TimelineItem::kKeyframeMargin;
  for (; i != events_.end(); ++i)
  {
    if (i->second->GetRect().x() > vr)
      break;  // beyond last visible event

    i->second->Paint(painter, view_rect, /*sorted*/ true, offset, /*keyframes*/ nullptr);
  }
}

void TrackItem::RefreshEvents(TimelineView& view, const TrackObject& track, ItemPools& pools)
{
  // move existing items to pool
  pools.events.reserve(events_.size());
  pools.events.clear();
  for (EventItems::iterator i = events_.begin(); i != events_.end(); ++i)
    pools.events.push_back(i->second);
  events_.clear();

  // build animation layers
  const TrackObject::EventList& track_events = track.GetEventList();
  layers_.reset();

  if (track.GetExpanded())
  {
    for (TrackObject::EventList::const_iterator event_iter = track_events.begin(); event_iter != track_events.end(); ++event_iter)
    {
      const TrackObject::Event& track_event = event_iter->second;
      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(track_event.id);
      if (!event)
        continue;

      const EventObject::AnimationList& animations = event->GetAnimations();
      for (EventObject::AnimationList::const_iterator anim_iter = animations.begin(); anim_iter != animations.end(); ++anim_iter)
      {
        if (!layers_.has_value())
          layers_ = AnimationLayers();

        layers_->insert(std::make_pair(anim_iter->GetOsc(), QRect()));
      }
    }

    int y = rect_.height();
    if (layers_.has_value())
    {
      for (AnimationLayers::iterator i = layers_->begin(); i != layers_->end(); ++i)
      {
        i->second = QRect(0, y, rect_.width(), rect_.height());
        y += rect_.height();
      }
    }
  }
  else
  {
    bool has_animations = false;

    for (TrackObject::EventList::const_iterator event_iter = track_events.begin(); event_iter != track_events.end(); ++event_iter)
    {
      const TrackObject::Event& track_event = event_iter->second;
      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(track_event.id);
      if (!event)
        continue;

      const EventObject::AnimationList& animations = event->GetAnimations();
      if (!animations.empty())
      {
        has_animations = true;
        break;
      }
    }

    if (has_animations)
      layers_ = AnimationLayers();
  }

  // rebuild events, sorted by position
  size_t pool_index = 0;
  const TrackObject::EventList& event_list = track.GetEventList();
  for (TrackObject::EventList::const_iterator event_iter = event_list.begin(); event_iter != event_list.end(); ++event_iter)
  {
    const Time& t = event_iter->first;
    const TrackObject::Event& event = event_iter->second;

    std::shared_ptr<const EventObject> event_obj = FLOWDB.FindEvent(event.id);
    if (!event_obj)
      continue;

    std::shared_ptr<const Object> target = FLOWDB.Find(event_obj->GetTarget());
    if (!target)
      continue;

    std::shared_ptr<EventItem> item;
    if (pool_index < pools.events.size())
      item = pools.events[pool_index++];
    else
      item = std::make_shared<EventItem>();

    int x0 = view.PosForTime(t, /*scroll*/ false);
    events_[x0] = item;

    int x1 = view.PosForTime(t + event.duration, /*scroll*/ false);
    item->SetId(event.id);
    item->SetRepeat(event.repeat);
    item->SetFPS(event.fps);
    item->SetTime(t);
    item->SetDuration(event.duration);
    item->SetTrackId(track.GetId());
    item->SetTarget(event_obj->GetTarget());
    item->SetColor(target->GetColor());
    item->SetText(target->GetDescription());
    item->SetRect(QRect(x0, rect_.y(), x1 - x0 + 1, rect_.height()));
    item->SetFlags(0);

    if (event_iter != event_list.begin())
    {
      TrackObject::EventList::const_iterator prev_iter = event_iter;
      --prev_iter;
      const Time& prev_t = prev_iter->first;
      const TrackObject::Event& prev_event = prev_iter->second;
      item->SetResizeMin(prev_t + prev_event.duration);
    }
    else
      item->SetResizeMin(std::nullopt);

    TrackObject::EventList::const_iterator next_iter = event_iter;
    ++next_iter;
    if (next_iter != event_list.end())
    {
      const Time& next_t = next_iter->first;
      item->SetResizeMax(next_t);
    }
    else
      item->SetResizeMax(std::nullopt);

    item->RefreshAnimations(view, *event_obj, layers_, pools);
  }

  size_t layer_count = 0;
  if (layers_.has_value())
    layer_count = layers_->size();
  rect_.setHeight(static_cast<int>(layer_count + 1) * rect_.height());

  pools.events.clear();
}

std::shared_ptr<EventItem> TrackItem::EventItemForPos(int x, int margin)
{
  if (events_.empty())
    return nullptr;

  std::shared_ptr<EventItem> item;
  EventItems::const_iterator i = events_.upper_bound(x + margin);
  if (i == events_.end())
    item = events_.rbegin()->second;
  else if (i != events_.begin())
    item = (--i)->second;

  if (item && (x < (item->GetRect().left() - margin) || x > (item->GetRect().right() + margin)))
    return nullptr;

  return item;
}

std::shared_ptr<EventItem> TrackItem::EventItemForId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (EventItems::const_iterator i = events_.begin(); i != events_.end(); ++i)
  {
    const std::shared_ptr<EventItem>& event = i->second;
    if (event->GetId() == id)
      return event;
  }

  return nullptr;
}

TimelineItem::ItemCursor TrackItem::CursorForPos(const QPoint& pos)
{
  TimelineItem::ItemCursor item_cursor;

  std::shared_ptr<EventItem> event = EventItemForPos(pos.x(), /*margin*/ 0);  // try precise selection 1st
  if (!event)
    event = EventItemForPos(pos.x(), TimelineItem::kKeyframeMargin);

  if (event)
  {
    std::optional<TimelineItem::ItemCursor> event_cursor = event->CursorForPos(pos);
    if (event_cursor)
    {
      item_cursor = event_cursor.value();
      item_cursor.event = event;
    }
  }

  return item_cursor;
}

void TrackItem::AddItemsForRect(const QRect& r, TimelineItem::RectQuery& query)
{
  if (events_.empty())
    return;

  EventItems::const_iterator i = events_.upper_bound(r.left() - TimelineItem::kKeyframeMargin);
  if (i == events_.end())
  {
    const std::shared_ptr<EventItem>& event = events_.rbegin()->second;
    if (r.left() <= (event->GetRect().right() + TimelineItem::kKeyframeMargin) && r.right() >= (event->GetRect().left() - TimelineItem::kKeyframeMargin))
    {
      if (query.mode == EditMode::kEvents && query.event_ignore_list.find(event) != query.event_ignore_list.end())
        return;

      if (query.mode == EditMode::kNone || query.mode == EditMode::kEvents)
      {
        QRect tr = event->GetTopRect();
        if (r.left() <= tr.left() && r.right() >= tr.right() && r.top() <= tr.top() && r.bottom() >= tr.bottom())
        {
          query.events.insert(event);
          query.mode = EditMode::kEvents;
        }
      }

      if (query.mode == EditMode::kNone || query.mode == EditMode::kKeyframes)
        event->AddItemsForRect(r.translated(-event->GetRect().topLeft()), query);
    }
  }
  else
  {
    if (i != events_.begin())
      --i;

    for (; i != events_.end(); ++i)
    {
      const std::shared_ptr<EventItem>& event = i->second;
      if (r.left() > (event->GetRect().right() + TimelineItem::kKeyframeMargin))
        continue;  // event is left of the rect

      if (r.right() < (event->GetRect().left() - TimelineItem::kKeyframeMargin))
        break;  // remaining events are right of the rect

      if (query.mode == EditMode::kEvents && query.event_ignore_list.find(event) != query.event_ignore_list.end())
        continue;  // ignore this event

      if (query.mode == EditMode::kNone || query.mode == EditMode::kEvents)
      {
        QRect tr = event->GetTopRect();
        if (r.left() <= tr.left() && r.right() >= tr.right() && r.top() <= tr.top() && r.bottom() >= tr.bottom())
        {
          query.events.insert(event);
          query.mode = EditMode::kEvents;
        }
      }

      if (query.mode == EditMode::kNone || query.mode == EditMode::kKeyframes)
        event->AddItemsForRect(r.translated(-event->GetRect().topLeft()), query);
    }
  }
}

int TrackItem::GetEventListWidth() const
{
  if (events_.empty())
    return 0;

  return events_.rbegin()->second->GetRect().right() + 1;
}

void TimelineView::Edits::Clear()
{
  if (!event_list.empty())
    dirty = true;

  for (EditEventItemList::iterator i = event_list.begin(); i != event_list.end(); ++i)
    i->item->SetFlag(TimelineItem::Flag::kEditing, false);
  event_lookup.clear();
  event_list.clear();

  if (!keyframe_list.empty())
    dirty = true;

  for (EditKeyframeItemList::iterator i = keyframe_list.begin(); i != keyframe_list.end(); ++i)
    i->item->SetFlag(TimelineItem::Flag::kEditing, false);
  keyframe_lookup.clear();
  keyframe_list.clear();

  if (!bookmark_list.empty())
    dirty = true;

  for (EditBookmarkItemList::iterator i = bookmark_list.begin(); i != bookmark_list.end(); ++i)
    i->item->SetFlag(TimelineItem::Flag::kEditing, false);
  bookmark_lookup.clear();
  bookmark_list.clear();

  grabbed.reset();
  tracks.clear();
  bounds.reset();
}

EditEventItem* TimelineView::Edits::GetGrabbedEvent()
{
  if (!grabbed.has_value())
    return nullptr;

  if (grabbed.value().index >= event_list.size())
    return nullptr;

  return &event_list[grabbed.value().index];
}

EditKeyframeItem* TimelineView::Edits::GetGrabbedKeyframe()
{
  if (!grabbed.has_value())
    return nullptr;

  if (grabbed.value().index >= keyframe_list.size())
    return nullptr;

  return &keyframe_list[grabbed.value().index];
}

EditBookmarkItem* TimelineView::Edits::GetGrabbedBookmark()
{
  if (!grabbed.has_value())
    return nullptr;

  if (grabbed.value().index >= bookmark_list.size())
    return nullptr;

  return &bookmark_list[grabbed.value().index];
}

EditEventItem* TimelineView::Edits::EditEventItemForId(const QUuid& id)
{
  EditEventItemLookup::const_iterator i = event_lookup.find(id);
  if (i == event_lookup.end())
    return nullptr;

  size_t index = i->second;
  if (index >= event_list.size())
    return nullptr;

  return &(event_list[index]);
}

void TimelineView::Edits::Select(TimelineItem::ItemCursor item_cursor, Qt::KeyboardModifiers mods)
{
  grabbed.reset();

  if (item_cursor.playhead)
  {
    grabbed = Grabbed();
    grabbed.value().playhead = true;
    grabbed.value().cursor = item_cursor.cursor;
    return;
  }

  bool shift = mods.testFlag(Qt::ShiftModifier);
  bool ctrl = mods.testFlag(Qt::ControlModifier);

  if (!item_cursor.event && !item_cursor.bookmark)
  {
    if (!shift && !ctrl)
      Clear();

    return;
  }

  // selecting an event or a keyframe?
  if (item_cursor.event)
  {
    if (item_cursor.keyframe)
    {
      // is an event or bookmark already selected? (can't mix)
      EditMode edit_mode = GetEditMode();
      if (edit_mode != EditMode::kNone && edit_mode != EditMode::kKeyframes)
      {
        if (shift || ctrl)
          return;  // ignore keyframes, during event or bookmark selection

        Clear();
      }

      // keyframe already selected?
      EditKeyframeItemLookup::iterator keyframe_lookup_iter = keyframe_lookup.find(item_cursor.keyframe->GetId());
      if (keyframe_lookup_iter != keyframe_lookup.end())
      {
        // yes
        size_t keyframe_index = keyframe_lookup_iter->second;
        if (!shift)
        {
          if (ctrl)
          {
            // remove selected keyframe
            keyframe_lookup.erase(keyframe_lookup_iter);

            if (keyframe_index < keyframe_list.size())
            {
              keyframe_list[keyframe_index].item->SetFlag(TimelineItem::Flag::kEditing, false);
              keyframe_list[keyframe_index].edit->SetFlag(TimelineItem::Flag::kSelected, false);
              keyframe_list.erase(keyframe_list.begin() + keyframe_index);
              dirty = true;

              // fixup lookup indicies
              for (keyframe_lookup_iter = keyframe_lookup.begin(); keyframe_lookup_iter != keyframe_lookup.end(); ++keyframe_lookup_iter)
              {
                if (keyframe_lookup_iter->second >= keyframe_index)
                  --(keyframe_lookup_iter->second);
              }
            }

            // is this event still selected by any other keyframes?
            bool event_selected = false;
            for (EditKeyframeItemList::const_iterator keyframe_iter = keyframe_list.begin(); keyframe_iter != keyframe_list.end(); ++keyframe_iter)
            {
              if (keyframe_iter->item->GetEventId() == item_cursor.event->GetId())
              {
                event_selected = true;
                break;
              }
            }

            if (!event_selected)
            {
              // remove selected event
              EditEventItemLookup::iterator event_lookup_iter = event_lookup.find(item_cursor.event->GetId());
              if (event_lookup_iter != event_lookup.end())
              {
                size_t event_index = event_lookup_iter->second;
                event_lookup.erase(event_lookup_iter);

                if (event_index < event_list.size())
                {
                  std::shared_ptr<EventItem> item = event_list[event_index].item;
                  item->SetFlag(TimelineItem::Flag::kEditing, false);
                  event_list.erase(event_list.begin() + event_index);
                  dirty = true;

                  // fixup lookup indicies
                  for (event_lookup_iter = event_lookup.begin(); event_lookup_iter != event_lookup.end(); ++event_lookup_iter)
                  {
                    if (event_lookup_iter->second >= event_index)
                      --(event_lookup_iter->second);
                  }

                  OnSelectionChanged(item);
                }
              }
            }
          }
          else
          {
            // grabbed
            grabbed = Grabbed();
            grabbed.value().index = keyframe_index;
            grabbed.value().cursor = item_cursor.cursor;
          }
        }

        return;
      }

      if (!shift && !ctrl)
        Clear();

      // is the event already selected?
      size_t event_index = 0;
      EditEventItemLookup::iterator event_lookup_iter = event_lookup.find(item_cursor.event->GetId());
      if (event_lookup_iter == event_lookup.end())
      {
        // no, select the event
        EditEventItem edit_event;
        edit_event.item = item_cursor.event;
        edit_event.edit = std::make_shared<EventItem>(*item_cursor.event);
        edit_event.edit->SetFlags(TimelineItem::Flags(), /*include_children*/ true);
        event_lookup[edit_event.item->GetId()] = event_list.size();
        event_index = event_list.size();
        event_list.push_back(edit_event);
        dirty = true;
        OnSelectionChanged(edit_event.item);
      }
      else
        event_index = event_lookup_iter->second;

      // select they keyframe
      item_cursor.keyframe->SetFlag(TimelineItem::Flag::kEditing, true);

      EditKeyframeItem edit_keyframe;
      edit_keyframe.item = item_cursor.keyframe;
      edit_keyframe.edit = event_list[event_index].edit->KeyframeItemForId(item_cursor.keyframe->GetAnimationId(), item_cursor.keyframe->GetId());
      if (edit_keyframe.edit)
      {
        edit_keyframe.edit->SetFlag(TimelineItem::Flag::kSelected, true);
        keyframe_lookup[edit_keyframe.item->GetId()] = keyframe_list.size();
        keyframe_list.push_back(edit_keyframe);
        dirty = true;
      }
    }
    else if (item_cursor.animation)
    {
      // empty part of animation layer
      if (!shift && !ctrl)
        Clear();
    }
    else
    {
      // is a keyframe or bookmark already selected? (can't mix)
      EditMode edit_mode = GetEditMode();
      if (edit_mode != EditMode::kNone && edit_mode != EditMode::kEvents)
      {
        if (shift || ctrl)
          return;  // ignore events, during keyframe or bookmark selection

        Clear();
      }

      // already selected?
      EditEventItemLookup::iterator lookup_iter = event_lookup.find(item_cursor.event->GetId());
      if (lookup_iter != event_lookup.end())
      {
        // yes
        size_t index = lookup_iter->second;
        if (!shift)
        {
          if (ctrl)
          {
            // remove selected
            event_lookup.erase(lookup_iter);

            if (index < event_list.size())
            {
              std::shared_ptr<EventItem> item = event_list[index].item;
              item->SetFlag(TimelineItem::Flag::kEditing, false);
              event_list.erase(event_list.begin() + index);
              dirty = true;

              // fixup lookup indicies
              for (lookup_iter = event_lookup.begin(); lookup_iter != event_lookup.end(); ++lookup_iter)
              {
                if (lookup_iter->second >= index)
                  --(lookup_iter->second);
              }

              OnSelectionChanged(item);
            }
          }
          else
          {
            // grabbed
            grabbed = Grabbed();
            grabbed.value().index = index;
            grabbed.value().cursor = item_cursor.cursor;
          }
        }

        return;
      }

      if (!shift && !ctrl)
        Clear();

      item_cursor.event->SetFlag(TimelineItem::Flag::kEditing, true);

      EditEventItem edit_event;
      edit_event.item = item_cursor.event;
      edit_event.edit = std::make_shared<EventItem>(*item_cursor.event);
      edit_event.edit->SetFlags(TimelineItem::Flags(), /*include_children*/ true);
      edit_event.edit->SetFlag(TimelineItem::Flag::kSelected, true);
      event_lookup[edit_event.item->GetId()] = event_list.size();
      event_list.push_back(edit_event);
      dirty = true;
      OnSelectionChanged(edit_event.item);
    }
  }
  else if (item_cursor.bookmark)
  {
    // is a keyframe or event already selected? (can't mix)
    EditMode edit_mode = GetEditMode();
    if (edit_mode != EditMode::kNone && edit_mode != EditMode::kBookmarks)
    {
      if (shift || ctrl)
        return;  // ignore bookmarks, during keyframe or event selection

      Clear();
    }

    // already selected?
    EditBookmarkItemLookup::iterator lookup_iter = bookmark_lookup.find(item_cursor.bookmark->GetId());
    if (lookup_iter != bookmark_lookup.end())
    {
      // yes
      size_t index = lookup_iter->second;
      if (!shift)
      {
        if (ctrl)
        {
          // remove selected
          bookmark_lookup.erase(lookup_iter);

          if (index < bookmark_list.size())
          {
            std::shared_ptr<BookmarkItem> item = bookmark_list[index].item;
            item->SetFlag(TimelineItem::Flag::kEditing, false);
            bookmark_list.erase(bookmark_list.begin() + index);
            dirty = true;

            // fixup lookup indicies
            for (lookup_iter = bookmark_lookup.begin(); lookup_iter != bookmark_lookup.end(); ++lookup_iter)
            {
              if (lookup_iter->second >= index)
                --(lookup_iter->second);
            }
          }
        }
        else
        {
          // grabbed
          grabbed = Grabbed();
          grabbed.value().index = index;
          grabbed.value().cursor = item_cursor.cursor;
        }
      }

      return;
    }

    if (!shift && !ctrl)
      Clear();

    item_cursor.bookmark->SetFlag(TimelineItem::Flag::kEditing, true);

    EditBookmarkItem edit_bookmark;
    edit_bookmark.item = item_cursor.bookmark;
    edit_bookmark.edit = std::make_shared<BookmarkItem>(*item_cursor.bookmark);
    edit_bookmark.edit->SetFlags(TimelineItem::Flags());
    edit_bookmark.edit->SetFlag(TimelineItem::Flag::kSelected, true);
    bookmark_lookup[edit_bookmark.item->GetId()] = bookmark_list.size();
    bookmark_list.push_back(edit_bookmark);
    dirty = true;
  }
  else if (!shift && !ctrl)
    Clear();
}

const TrackObject::EventList& TimelineView::Edits::GetEditTrack(const QUuid& id)
{
  EditTracks::const_iterator track_iter = tracks.find(id);
  if (track_iter != tracks.end())
    return track_iter->second;

  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(id);
  if (!track)
    return tracks.insert(std::make_pair(id, TrackObject::EventList())).first->second;

  // find all edit items in this track
  std::unordered_set<Time, TimeHasher> exclude;
  for (EditEventItemList::const_iterator item_iter = event_list.begin(); item_iter != event_list.end(); ++item_iter)
  {
    const EditEventItem& edit_item = *item_iter;
    if (edit_item.item->GetTrackId() == id)
      exclude.insert(edit_item.item->GetTime());
  }

  if (exclude.empty())
    return track->GetEventList();  // no edits to this track, so no need to make a copy with edits excluded

  // copy event list
  EditTracks::iterator insert_iter = tracks.insert(std::make_pair(id, TrackObject::EventList())).first;
  insert_iter->second = track->GetEventList();

  // exclude events being edited
  for (std::unordered_set<Time, TimeHasher>::const_iterator exclude_iter = exclude.begin(); exclude_iter != exclude.end(); ++exclude_iter)
    insert_iter->second.erase(*exclude_iter);

  return insert_iter->second;
}

void TimelineView::Edits::OnSelectionChanged(std::shared_ptr<EventItem> item)
{
  // force this track to be regenerated
  if (item)
    tracks.erase(item->GetTrackId());
}

void TimelineView::Edits::InitBounds()
{
  if (bounds.has_value())
    return;

  bounds = EditBounds();

  if (event_list.empty())
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  std::optional<size_t> min_track_index;
  Time min_event_time;
  for (EditEventItemList::iterator i = event_list.begin(); i != event_list.end(); ++i)
  {
    EditEventItem& edit = *i;

    std::optional<size_t> track_index = seq->GetTracks().IndexForKey(ObjectKey(ObjectType::kTrack, edit.item->GetTrackId()));
    if (!track_index.has_value())
      return;

    if (min_track_index.has_value())
    {
      min_track_index = std::min(min_track_index.value(), track_index.value());
      min_event_time = std::min(min_event_time, edit.item->GetTime());
    }
    else
    {
      min_track_index = track_index.value();
      min_event_time = edit.item->GetTime();
    }
  }

  if (!min_track_index.has_value())
    return;

  bounds->min_track_delta = -static_cast<int>(min_track_index.value());
  bounds->max_track_delta = static_cast<int>(seq->GetTracks().values().size()) - static_cast<int>(min_track_index.value());
  bounds->min_time_delta = -min_event_time;
  bounds->valid = true;
}

EditMode TimelineView::Edits::GetEditMode()
{
  if (!keyframe_list.empty())
    return EditMode::kKeyframes;

  if (!event_list.empty())
    return EditMode::kEvents;

  if (!bookmark_list.empty())
    return EditMode::kBookmarks;

  return EditMode::kNone;
}

void TimelineView::Edits::ToInspectorData(InspectorData& inspector_data) const
{
  inspector_data = InspectorData();

  Time::Format format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    format = settings->GetTimeFormat();

  if (!keyframe_list.empty())
  {
    inspector_data.count = keyframe_list.size();

    for (EditKeyframeItemList::const_iterator i = keyframe_list.begin(); i != keyframe_list.end(); ++i)
    {
      if (!inspector_data.HasConflict(PropType::kName))
        inspector_data.Add(PropType::kName, i->edit->GetAnimationOsc());

      inspector_data.Add(PropType::kValueType, static_cast<int>(i->edit->GetData().type));
      inspector_data.Add(PropType::kOsc, i->edit->GetData().osc);
      inspector_data.Add(PropType::kValue, i->edit->GetData().value);
      inspector_data.Add(PropType::kCurve, static_cast<int>(i->edit->GetData().curve));
      inspector_data.Add(PropType::kTime, i->edit->GetTime().ToString(format));

      if (i->item->GetData().type == ValueType::kScript)
        inspector_data.Add(PropType::kScript, i->edit->GetData().script);
    }
  }
  else
  {
    inspector_data.count = event_list.size();

    for (EditEventItemList::const_iterator i = event_list.begin(); i != event_list.end(); ++i)
    {
      inspector_data.Add(PropType::kName, i->edit->GetText());
      inspector_data.Add(PropType::kTime, i->edit->GetTime().ToString(format));
      inspector_data.Add(PropType::kDuration, i->edit->GetDuration().ToString(format));

      if (i->item->GetTarget().GetType() == ObjectType::kSequence)
      {
        inspector_data.Add(PropType::kRepeat, i->item->GetRepeat());

        if ((qRound(i->item->GetFPS() * 100) % 100) == 0)
          inspector_data.Add(PropType::kFPS, QString::number(static_cast<int>(i->item->GetFPS())));
        else
          inspector_data.Add(PropType::kFPS, QString::number(i->item->GetFPS(), 'f', 2));
      }
    }
  }
}

void TimelineView::Edits::ApplyInspectorData(const InspectorData& inspector_data)
{
  if (inspector_data.items.empty())
    return;

  if (!keyframe_list.empty())
    ApplyInspectorDataForKeyframes(inspector_data);
  else
    ApplyInspectorDataForEvents(inspector_data);
}

void TimelineView::Edits::ApplyInspectorDataForEvents(const InspectorData& inspector_data)
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  EditTracks edit_tracks;
  EditKeyframes edit_keyframes;  // only used to scale keyframes when event duration changes
  size_t count = 0;

  for (EditEventItemList::const_iterator sel_iter = event_list.begin(); sel_iter != event_list.end(); ++sel_iter)
  {
    EditTracks::iterator edit_iter = edit_tracks.find(sel_iter->item->GetTrackId());

    if (edit_iter == edit_tracks.end())
    {
      std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(sel_iter->item->GetTrackId());
      if (!track)
        continue;  // no such track

      edit_iter = edit_tracks.insert(std::make_pair(track->GetId(), track->GetEventList())).first;
    }

    for (InspectorItemList::const_iterator data_iter = inspector_data.items.begin(); data_iter != inspector_data.items.end(); ++data_iter)
    {
      float scaled = 1.0f;

      switch (data_iter->first)
      {
        case PropType::kTime:
        {
          Time t = Time::StringToTime(data_iter->second.value.toString());
          TrackObject::MoveEvent(sel_iter->item->GetTime(), t, seq->GetDuration(), edit_iter->second, &scaled);
        }
        break;

        case PropType::kDuration:
        {
          Time t = Time::StringToTime(data_iter->second.value.toString());
          TrackObject::ResizeEvent(sel_iter->item->GetTime(), t, seq->GetDuration(), edit_iter->second, &scaled);
        }
        break;

        case PropType::kRepeat:
        {
          TrackObject::SetRepeat(sel_iter->item->GetTime(), data_iter->second.value.toBool(), edit_iter->second);
        }
        break;

        case PropType::kFPS:
        {
          TrackObject::SetFPS(sel_iter->item->GetTime(), data_iter->second.value.toString().toFloat(), edit_iter->second);
        }
        break;

        default: break;
      }

      if (qFuzzyCompare(scaled, 1.0f))
        continue;

      // event resized, so scale keyframes
      EditKeyframes::iterator keyframe_iter = edit_keyframes.find(sel_iter->item->GetId());
      if (keyframe_iter == edit_keyframes.end())
      {
        std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(sel_iter->item->GetId());
        if (!event)
          continue;  // no such event

        keyframe_iter = edit_keyframes.insert(std::make_pair(event->GetId(), event->GetAnimations())).first;
      }

      EventObject::ScaleAnimations(scaled, keyframe_iter->second);
    }

    ++count;
  }

  CmdGroup group;

  for (EditTracks::const_iterator edit_iter = edit_tracks.begin(); edit_iter != edit_tracks.end(); ++edit_iter)
  {
    std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_iter->first);
    if (!track)
      continue;  // no such track

    if (track->GetEventList() == edit_iter->second)
      continue;  // no change

    Cmd cmd(ObjectKey(ObjectType::kTrack, edit_iter->first));
    TrackObject::WriteEventList(edit_iter->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  for (EditKeyframes::const_iterator edit_iter = edit_keyframes.begin(); edit_iter != edit_keyframes.end(); ++edit_iter)
  {
    std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(edit_iter->first);
    if (!event)
      continue;  // no such event

    if (event->GetAnimations() == edit_iter->second)
      continue;  // no change

    Cmd cmd(ObjectKey(ObjectType::kEvent, edit_iter->first));
    EventObject::WriteAnimations(edit_iter->second, cmd.json());
    group.Add(cmd);
  }

  if (count > 1)
  {
    if (inspector_data.items.empty() || inspector_data.items.size() > 1)
      group.SetText(tr("Edit properties for %1 events").arg(count));
    else
      group.SetText(tr("Edit %1 for %2 events").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated)).arg(count));
  }
  else if (inspector_data.items.empty() || inspector_data.items.size() > 1)
    group.SetText(tr("Edit properties for event").arg(count));
  else
    group.SetText(tr("Edit %1 for event").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated)));

  FLOWDB.Submit(group);
}

void TimelineView::Edits::ApplyInspectorDataForKeyframes(const InspectorData& inspector_data)
{
  EditKeyframes edit_keyframes;
  size_t count = 0;

  for (EditKeyframeItemList::const_iterator sel_iter = keyframe_list.begin(); sel_iter != keyframe_list.end(); ++sel_iter)
  {
    EditKeyframes::iterator edit_iter = edit_keyframes.find(sel_iter->item->GetEventId());

    if (edit_iter == edit_keyframes.end())
    {
      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(sel_iter->item->GetEventId());
      if (!event)
        continue;  // no such event

      edit_iter = edit_keyframes.insert(std::make_pair(event->GetId(), event->GetAnimations())).first;
    }

    EventObject::AnimationList& animations = edit_iter->second;
    Animation* animation = EventObject::FindAnimation(sel_iter->item->GetAnimationId(), animations);
    if (!animation)
      continue;  // no such animation

    Animation::FindResult result = animation->FindKeyframe(sel_iter->item->GetId());
    if (!result.keyframe)
      continue;  // no such keyframe

    for (InspectorItemList::const_iterator data_iter = inspector_data.items.begin(); data_iter != inspector_data.items.end(); ++data_iter)
    {
      switch (data_iter->first)
      {
        case PropType::kValueType: result.keyframe->SetType(static_cast<ValueType>(data_iter->second.value.toInt())); break;
        case PropType::kOsc: result.keyframe->SetOsc(data_iter->second.value.toString()); break;
        case PropType::kValue: result.keyframe->SetValue3(data_iter->second.value.value<QVector3D>()); break;
        case PropType::kCurve: result.keyframe->SetCurve(static_cast<CurveType>(data_iter->second.value.toInt())); break;

        case PropType::kScript:
        {
          if (result.keyframe->GetType() == ValueType::kScript)
            result.keyframe->SetScript(data_iter->second.value.toString());
        }
        break;

        case PropType::kTime:
        {
          EditEventItem* edit_event = EditEventItemForId(sel_iter->item->GetEventId());
          if (!edit_event)
            break;

          Time t = Time::StringToTime(data_iter->second.value.toString());
          animation->MoveKeyframe(result.t, std::clamp(t, Time(0), edit_event->item->GetDuration()));
        }
        break;

        default: break;
      }
    }

    ++count;
  }

  CmdGroup group;

  for (EditKeyframes::const_iterator edit_iter = edit_keyframes.begin(); edit_iter != edit_keyframes.end(); ++edit_iter)
  {
    std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(edit_iter->first);
    if (!event)
      continue;  // no such event

    if (event->GetAnimations() == edit_iter->second)
      continue;  // no change

    Cmd cmd(ObjectKey(ObjectType::kEvent, edit_iter->first));
    EventObject::WriteAnimations(edit_iter->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (count > 1)
  {
    if (inspector_data.items.empty() || inspector_data.items.size() > 1)
      group.SetText(tr("Edit properties for %1 keyframes").arg(count));
    else
      group.SetText(tr("Edit %1 for %2 keyframes").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated)).arg(count));
  }
  else if (inspector_data.items.empty() || inspector_data.items.size() > 1)
    group.SetText(tr("Edit properties for keyframe").arg(count));
  else
    group.SetText(tr("Edit %1 for keyframe").arg(GetPropTypeName(inspector_data.items.begin()->first, TextFormat::kTranslated)));

  FLOWDB.Submit(group);
}

TimelineView::TimelineView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setFocusPolicy(Qt::StrongFocus);
  setAcceptDrops(true);
  setMouseTracking(true);
  setContextMenuPolicy(Qt::CustomContextMenu);
  connect(this, &TimelineView::customContextMenuRequested, this, &TimelineView::onCustomContextMenuRequested);

  v_scroll_ = new QScrollBar(Qt::Vertical, this);
  connect(v_scroll_, &QScrollBar::valueChanged, this, &TimelineView::onScrollValueChanged);
  h_scroll_ = new QScrollBar(Qt::Horizontal, this);
  connect(h_scroll_, &QScrollBar::valueChanged, this, &TimelineView::onScrollValueChanged);

  auto_scroll_.timer = new QTimer(this);
  connect(auto_scroll_.timer, &QTimer::timeout, this, &TimelineView::UpdateAutoScroll);

  connect(&audio_.imager, &AudioImager::finished, this, &TimelineView::onAudioImagerFinished);

  FLOWDB.Subscribe(this, ObjectType::kSelection);
  FLOWDB.Subscribe(this, ObjectType::kSequence);
  FLOWDB.Subscribe(this, ObjectType::kTrack);
  FLOWDB.Subscribe(this, ObjectType::kEvent);
  FLOWDB.Subscribe(this, ObjectType::kSettings);
  FLOWDB.Subscribe(this, ObjectType::kEngine);
  FLOWDB.Subscribe(this, ObjectType::kAudio);

  for (int type = 0; type < static_cast<int>(ObjectType::kCount); ++type)
  {
    if (IsTargetObject(static_cast<ObjectType>(type)))
      FLOWDB.Subscribe(this, static_cast<ObjectType>(type));
  }

  dirty_.set();
  Refresh();
}

TimelineView::~TimelineView()
{
  FLOWDB.Unsubscribe(this);
}

void TimelineView::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}

void TimelineView::resizeEvent(QResizeEvent* /*event*/)
{
  UpdateLayout();
}

void TimelineView::SetTrackHeight(int height)
{
  height = std::max(1, height);
  if (track_height_ == height)
    return;

  track_height_ = height;
  RefreshSequence();
}

void TimelineView::SetTimeFormat(Time::Format format)
{
  if (time_format_ == format)
    return;

  time_format_ = format;
  update();
}

void TimelineView::SetTimeScale(double scale)
{
  if (mouse_.edits.grabbed.has_value())
    return;  // cannot change time scale while editing

  scale = SettingsObject::ClampTimelineScale(scale);
  if (qFuzzyCompare(time_scale_, scale))
    return;

  time_scale_ = scale;
  RefreshSequence();
}

void TimelineView::UpdateLayout()
{
  int v = v_scroll_->sizeHint().width();
  int h = h_scroll_->sizeHint().height();
  v_scroll_->setGeometry(width() - v, 0, v, height() - h);
  h_scroll_->setGeometry(0, height() - h, width() - v, h);
  view_rect_ = QRect(0, 0, width() - v_scroll_->width(), height() - h_scroll_->height());

  int old_h = time_rect_.height();
  h = fontMetrics().height();
  time_rect_ = QRect(view_rect_.x(), view_rect_.y(), view_rect_.width(), h * 3);
  bookmark_rect_ = QRect(time_rect_.x(), time_rect_.y() + h, time_rect_.width(), h);
  playhead_rect_ = QRect(QPoint(bookmark_rect_.x(), bookmark_rect_.bottom() + 1), time_rect_.bottomRight());
  if (time_rect_.height() != old_h)
  {
    RefreshSequence();
  }
  else
  {
    // only adjust horizontal size of tracks to fit view
    for (TrackItems::iterator i = tracks_.begin(); i != tracks_.end(); ++i)
    {
      TrackItem& item = *(i->second);
      item.SetRect(QRect(view_rect_.x(), item.GetRect().y(), view_rect_.width(), item.GetRect().height()));
    }
  }

  UpdateScrollBars();
  update();
}

void TimelineView::onScrollValueChanged(int /*value*/)
{
  update();
  emit scrollChanged();
}

bool ShouldAddUnnamedLayer(const QUuid& trackId, const QUuid& event_id)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(trackId);
  if (!track)
    return false;  // no such track

  std::optional<TrackObject::FindResult> track_event = track->FindEvent(event_id);
  if (!track_event.has_value())
    return false;  // no such track event

  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(event_id);
  if (!event)
    return false;  // no such event

  switch (event->GetTarget().GetType())
  {
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget: break;  // types that default to trigger keyframes in unnamed layers

    default: return false;  // types that default to keyframes in named layers
  }

  EventObject::AnimationList animations = event->GetAnimations();
  if (EventObject::FindAnimationForOsc(QString(), animations))
    return false;  // already exists

  return true;
}

bool TimelineView::ShouldPromptForNewLayerName() const
{
  if (!ShouldAddUnnamedLayer(menu_data_.track_id, menu_data_.event_id))
    return true;

  for (EditEventItemList::const_iterator sel_iter = mouse_.edits.event_list.begin(); sel_iter != mouse_.edits.event_list.end(); ++sel_iter)
  {
    if (sel_iter->item->GetTrackId() == menu_data_.track_id && sel_iter->item->GetId() == menu_data_.event_id)
      continue;  // handled above

    if (!ShouldAddUnnamedLayer(sel_iter->item->GetTrackId(), sel_iter->item->GetId()))
      return true;
  }

  return false;
}

void TimelineView::onAddLayerTriggered(bool /*checked*/)
{
  if (ShouldPromptForNewLayerName())
  {
    AddLayerPopup* popup = new AddLayerPopup(this);
    connect(popup, &AddLayerPopup::addLayer, this, &TimelineView::onAddLayer);
    popup->Popup();
  }
  else
    onAddLayer(QString());
}

void AddLayerCmd(const QUuid& trackId, const QUuid& event_id, const QString& name, CmdGroup& group)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(trackId);
  if (!track)
    return;  // no such track

  std::optional<TrackObject::FindResult> track_event = track->FindEvent(event_id);
  if (!track_event.has_value())
    return;  // no such track event

  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(event_id);
  if (!event)
    return;  // no such event

  EventObject::AnimationList animations = event->GetAnimations();
  if (EventObject::FindAnimationForOsc(name, animations))
    return;  // already exists

  switch (event->GetTarget().GetType())
  {
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget:
    {
      Keyframe keyframe;
      keyframe.SetType(ValueType::kTrigger);
      keyframe.SetOsc(QLatin1String("/fire"));

      Animation animation;
      animation.SetOsc(name);
      animation.InsertKeyframe(track_event->duration / 2, keyframe);
      animations.push_back(animation);
    }
    break;

    default:
    {
      Keyframe keyframe_start;
      keyframe_start.SetValue(0);
      Keyframe keyframe_end;
      keyframe_end.SetValue(1);

      Animation animation;
      animation.SetOsc(name);
      animation.InsertKeyframe(Time(0), keyframe_start);
      animation.InsertKeyframe(track_event->duration, keyframe_end);
      animations.push_back(animation);
    }
    break;
  }

  Cmd cmd(event->GetKey());
  EventObject::WriteAnimations(animations, cmd.json());
  group.Add(cmd);
}

void TimelineView::onAddLayer(const QString& name)
{
  CmdGroup group;

  AddLayerCmd(menu_data_.track_id, menu_data_.event_id, name, group);

  for (EditEventItemList::const_iterator sel_iter = mouse_.edits.event_list.begin(); sel_iter != mouse_.edits.event_list.end(); ++sel_iter)
  {
    if (sel_iter->item->GetTrackId() == menu_data_.track_id && sel_iter->item->GetId() == menu_data_.event_id)
      continue;  // handled above

    AddLayerCmd(sel_iter->item->GetTrackId(), sel_iter->item->GetId(), name, group);
  }

  if (group.empty())
    return;

  group.SetText(tr("Add Layer %1").arg(name));
  FLOWDB.Submit(group);
}

void TimelineView::onAddKeyframeTriggered(bool /*checked*/)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(menu_data_.track_id);
  if (!track)
    return;  // no such track

  std::optional<TrackObject::FindResult> track_event = track->FindEvent(menu_data_.event_id);
  if (!track_event.has_value())
    return;  // no such track event

  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(menu_data_.event_id);
  if (!event)
    return;  // no such event

  EventObject::AnimationList animations = event->GetAnimations();
  Animation* animation = EventObject::FindAnimation(menu_data_.animation_id, animations);
  if (!animation)
  {
    // add new animation
    std::shared_ptr<TrackItem> track_item = TrackItemForId(menu_data_.track_id);
    if (!track_item)
      return;  // no such track item

    const std::optional<AnimationLayers>& layers = track_item->GetAnimationLayers();
    if (!layers)
      return;  // no such layer

    size_t index = 0;
    for (AnimationLayers::const_iterator i = layers->begin(); i != layers->end(); ++i, ++index)
    {
      if (index == menu_data_.animation_index)
      {
        Animation new_animation;
        new_animation.SetOsc(i->first);
        animations.push_back(new_animation);
        animation = &animations.back();
        break;
      }
    }

    if (!animation)
      return;
  }

  Time keyframe_time = qBound(Time(0), menu_data_.t - track_event->t, track_event->duration);
  Keyframe new_keyframe;

  // find next available time slot, and default properties based on the surrounding keyframes
  const Animation::KeyframeList& keyframes = animation->GetKeyframes();
  Animation::KeyframeList::const_iterator keyframe_iter = keyframes.lower_bound(keyframe_time);
  if (keyframe_iter != keyframes.end())
  {
    if (keyframe_iter->first == keyframe_time)
    {
      for (;;)
      {
        new_keyframe = keyframe_iter->second;
        ++keyframe_time;
        ++keyframe_iter;

        if (keyframe_iter == keyframes.end() || keyframe_iter->first > keyframe_time)
          break;
      }

      if (keyframe_time > track_event->duration)
        return;  // no room for a new keyframe
    }
    else
    {
      if (keyframe_iter != keyframes.begin())
        --keyframe_iter;

      new_keyframe = keyframe_iter->second;
    }
  }
  else if (!keyframes.empty())
    new_keyframe = keyframes.rbegin()->second;

  new_keyframe.SetId(QUuid::createUuid());
  animation->InsertKeyframe(keyframe_time, new_keyframe);

  Cmd cmd(event->GetKey());
  EventObject::WriteAnimations(animations, cmd.json());

  CmdGroup group(cmd);
  group.SetText(tr("Add Keyframe"));

  FLOWDB.Submit(group);
}

void TimelineView::onMoveAudioTriggered(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteAudioTime(menu_data_.t, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Move Audio")));
}

void TimelineView::AddBookmark(const Time& t, bool pause)
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  Bookmark bookmark;
  bookmark.SetPause(pause);

  Cmd cmd(seq->GetKey());
  SequenceObject::BookmarkList bookmarks = seq->GetBookmarks();
  SequenceObject::InsertBookmark(t, bookmark, bookmarks);
  SequenceObject::WriteBookmarks(bookmarks, cmd.json());

  CmdGroup group(cmd);
  group.SetText(tr("Add Bookmark"));

  FLOWDB.Submit(group);
}

void TimelineView::ExpandTrack(const QUuid& id, bool expand)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(id);
  if (!track)
    return;  // no such track

  Cmd cmd(ObjectKey(ObjectType::kTrack, id));
  TrackObject::WriteExpanded(expand, cmd.json());
  FLOWDB.Submit(cmd, /*flush*/ true);
}

void TimelineView::ExpandAllTracks(bool expand)
{
  CmdGroup group;

  for (TrackItems::const_iterator i = tracks_.begin(); i != tracks_.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->second->GetId()));
    TrackObject::WriteExpanded(expand, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (expand)
    group.SetText(tr("Open All Tracks"));
  else
    group.SetText(tr("Collapse All Tracks"));

  FLOWDB.Submit(group);
}

void TimelineView::onDeleteTriggered(bool /*checked*/)
{
  DeleteSelected();
}

void TimelineView::onTrimTriggered(bool /*checked*/)
{
  CmdGroup group;

  EditTracks edit_tracks;

  for (EditEventItemList::const_iterator sel_iter = mouse_.edits.event_list.begin(); sel_iter != mouse_.edits.event_list.end(); ++sel_iter)
  {
    const EditEventItem& edit_item = *sel_iter;

    std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_item.item->GetTrackId());
    if (!track)
      continue;  // no such track to edit

    std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(edit_item.item->GetId());
    if (!event)
      continue;  // no such event to edit

    std::optional<TimeRange> range = event->GetTimeRange();
    if (!range.has_value())
      continue;  // no keyframes

    Time trimmed_duration = std::max(snap_, range->end - range->begin);

    bool can_trim = (range->begin > Time(0));

    if (!can_trim)
    {
      std::optional<TrackObject::FindResult> result = TrackObject::FindEvent(event->GetId(), track->GetEventList());
      if (!result.has_value() || result->duration != trimmed_duration)
        can_trim = true;
    }

    if (can_trim)
    {
      EventObject::AnimationList animations = event->GetAnimations();
      EventObject::MoveAnimations(-range->begin, animations);
      Cmd cmd(event->GetKey());
      EventObject::WriteAnimations(animations, cmd.json());
      group.Add(cmd);

      TrackObject::EventList new_event_list;
      EditTracks::iterator edit_tracks_iter = edit_tracks.find(track->GetId());
      if (edit_tracks_iter == edit_tracks.end())
        new_event_list = track->GetEventList();
      else
        new_event_list = edit_tracks_iter->second;

      std::optional<TrackObject::FindResult> result = TrackObject::FindEvent(event->GetId(), new_event_list);
      if (!result.has_value())
        continue;  // no such event

      if (!TrackObject::RemoveEvent(event->GetId(), new_event_list))
        continue;  // could not remove the event

      TrackObject::Event new_event;
      new_event.id = event->GetId();
      new_event.duration = trimmed_duration;
      Time new_event_time = result->t + range->begin;
      if (!TrackObject::InsertEvent(new_event_time, new_event, new_event_list))
        continue;  // could not insert the event

      edit_tracks[track->GetId()] = new_event_list;
    }
  }

  // edit existing tracks
  for (EditTracks::const_iterator i = edit_tracks.begin(); i != edit_tracks.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->first));
    TrackObject::WriteEventList(i->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  group.SetText(tr("Trim"));
  FLOWDB.Submit(group, /*flush*/ true);
}

void TimelineView::onSetTemplateTriggered(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(menu_data_.track_id);
  if (!track)
    return;

  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(menu_data_.event_id);
  if (!event)
    return;

  std::optional<TrackObject::FindResult> result = track->FindEvent(menu_data_.event_id);
  if (!result.has_value())
    return;

  EventTemplate event_template;
  event_template.event = *event;
  event_template.duration = result->duration;

  EventTemplateList templates = settings->GetTemplates();
  if (!templates.Add(event_template))
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteTemplates(templates, cmd.json());
  QString text = tr("Set as %1 Template").arg(GetObjectTypeName(event->GetTarget().GetType(), TextFormat::kTranslated));
  FLOWDB.Submit(CmdGroup(cmd, text));
}

void TimelineView::FillSelected(bool left, bool right)
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  CmdGroup group;
  EditTracks edit_tracks;

  for (int pass = 0; pass < 2; ++pass)
  {
    if (pass == 0 && !left)
      continue;

    if (pass == 1 && !right)
      continue;

    for (EditEventItemList::const_iterator sel_iter = mouse_.edits.event_list.begin(); sel_iter != mouse_.edits.event_list.end(); ++sel_iter)
    {
      const EditEventItem& edit_item = *sel_iter;

      std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_item.item->GetTrackId());
      if (!track)
        continue;  // no such track to edit

      TrackObject::EventList new_event_list;
      EditTracks::iterator edit_tracks_iter = edit_tracks.find(track->GetId());
      if (edit_tracks_iter == edit_tracks.end())
        new_event_list = track->GetEventList();
      else
        new_event_list = edit_tracks_iter->second;

      if (pass == 0)
      {
        if (!TrackObject::FillLeft(edit_item.item->GetId(), new_event_list))
          continue;
      }
      else if (!TrackObject::FillRight(edit_item.item->GetId(), seq->GetDuration(), new_event_list))
        continue;

      edit_tracks[track->GetId()] = new_event_list;
    }
  }

  // edit existing tracks
  for (EditTracks::const_iterator i = edit_tracks.begin(); i != edit_tracks.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->first));
    TrackObject::WriteEventList(i->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  group.SetText(tr("Expand"));
  FLOWDB.Submit(group, /*flush*/ true);
}

void TimelineView::onLoadNestedSequenceTriggered(bool /*checked*/)
{
  if (menu_data_.target.GetType() == ObjectType::kSequence)
    SetSelectedSequence(menu_data_.target.GetId());
}

void TimelineView::onSeekTriggered(bool /*checked*/)
{
  PlaybackSeek(menu_data_.t);
}

void TimelineView::onCustomContextMenuRequested(const QPoint& pos)
{
  QMenu* menu = new QMenu(this);
  menu->setAttribute(Qt::WA_DeleteOnClose);

  menu_data_.t = TimeForPos(pos.x(), /*scroll*/ true, /*snap*/ true);
  menu->addAction(tr("Seek") + QLatin1Char(' ') + menu_data_.t.ToString(time_format_), this, &TimelineView::onSeekTriggered);
  menu->addSeparator();

  if (mouse_.item_cursor.keyframe)
  {
    menu->addAction(tr("Add &Layer"), this, &TimelineView::onAddLayerTriggered);
    menu->addAction(tr("Add &Keyframe"), this, &TimelineView::onAddKeyframeTriggered);

    if (mouse_.item_cursor.keyframe->TestFlag(TimelineItem::Flag::kEditing))
    {
      if (mouse_.edits.keyframe_list.size() > 1)
        menu->addAction(tr("&Delete %1 Keyframes").arg(mouse_.edits.keyframe_list.size()), this, &TimelineView::onDeleteTriggered);
      else
        menu->addAction(tr("&Delete Keyframe"), this, &TimelineView::onDeleteTriggered);
    }

    if (mouse_.item_cursor.event)
    {
      if (mouse_.item_cursor.event->TestFlag(TimelineItem::Flag::kEditing))
      {
        menu->addAction(tr("&Trim"), this, &TimelineView::onTrimTriggered);
        menu->addAction(tr("Expand Right"), this, &TimelineView::onFillRightTriggered);
        menu->addAction(tr("Expand Left"), this, &TimelineView::onFillLeftTriggered);
        menu->addAction(tr("Expand All"), this, &TimelineView::onFillAllTriggered);
      }

      if (mouse_.item_cursor.event->GetTarget().GetType() == ObjectType::kSequence)
      {
        menu->addAction(tr("&Load"), this, &TimelineView::onLoadNestedSequenceTriggered);
        menu_data_.target = mouse_.item_cursor.event->GetTarget();
      }
    }

    menu->addSeparator();
    menu->addAction(tr("Add &Bookmark"), this, &TimelineView::onAddBookmarkTriggered);
    menu->addAction(tr("Add &Stop"), this, &TimelineView::onAddPauseBookmarkTriggered);

    if (FLOWDB.FindAudio())
    {
      menu->addSeparator();
      menu->addAction(tr("&Move Audio Here"), this, &TimelineView::onMoveAudioTriggered);
    }

    menu_data_.track_id = mouse_.item_cursor.keyframe->GetTrackId();
    menu_data_.event_id = mouse_.item_cursor.keyframe->GetEventId();
    menu_data_.animation_id = mouse_.item_cursor.keyframe->GetAnimationId();
  }
  else if (mouse_.item_cursor.animation)
  {
    std::shared_ptr<TrackItem> track = TrackItemForId(mouse_.item_cursor.event->GetTrackId());
    if (track)
    {
      const std::optional<AnimationLayers>& layers = track->GetAnimationLayers();
      if (layers.has_value())
      {
        if (layers->empty())
          menu->addAction(tr("&Open"), this, &TimelineView::onExpandTrackTriggered);
        else
          menu->addAction(tr("&Collapse"), this, &TimelineView::onCollapseTrackTriggered);

        menu->addSeparator();
      }
    }

    menu->addAction(tr("Add &Layer"), this, &TimelineView::onAddLayerTriggered);
    menu->addAction(tr("Add &Keyframe"), this, &TimelineView::onAddKeyframeTriggered);

    if (mouse_.item_cursor.event)
    {
      if (mouse_.item_cursor.event->TestFlag(TimelineItem::Flag::kEditing))
      {
        menu->addAction(tr("&Trim"), this, &TimelineView::onTrimTriggered);
        menu->addAction(tr("Expand Right"), this, &TimelineView::onFillRightTriggered);
        menu->addAction(tr("Expand Left"), this, &TimelineView::onFillLeftTriggered);
        menu->addAction(tr("Expand All"), this, &TimelineView::onFillAllTriggered);
      }

      if (mouse_.item_cursor.event->GetTarget().GetType() == ObjectType::kSequence)
      {
        menu->addAction(tr("&Load"), this, &TimelineView::onLoadNestedSequenceTriggered);
        menu_data_.target = mouse_.item_cursor.event->GetTarget();
      }

      if (IsTargetObject(mouse_.item_cursor.event->GetTarget().GetType()))
      {
        menu->addSeparator();
        menu->addAction(tr("Set as %1 Template").arg(GetObjectTypeName(mouse_.item_cursor.event->GetTarget().GetType(), TextFormat::kTranslated)), this, &TimelineView::onSetTemplateTriggered);
      }
    }

    menu->addSeparator();
    menu->addAction(tr("Add &Bookmark"), this, &TimelineView::onAddBookmarkTriggered);
    menu->addAction(tr("Add &Stop"), this, &TimelineView::onAddPauseBookmarkTriggered);

    if (FLOWDB.FindAudio())
    {
      menu->addSeparator();
      menu->addAction(tr("&Move Audio Here"), this, &TimelineView::onMoveAudioTriggered);
    }

    menu_data_.track_id = mouse_.item_cursor.animation->GetTrackId();
    menu_data_.event_id = mouse_.item_cursor.animation->GetEventId();
    menu_data_.animation_id = mouse_.item_cursor.animation->GetId();
    menu_data_.animation_index = mouse_.item_cursor.animation->GetIndex();
  }
  else if (mouse_.item_cursor.event)
  {
    std::shared_ptr<TrackItem> track = TrackItemForId(mouse_.item_cursor.event->GetTrackId());
    if (track)
    {
      const std::optional<AnimationLayers>& layers = track->GetAnimationLayers();
      if (layers.has_value())
      {
        if (layers->empty())
          menu->addAction(tr("&Open"), this, &TimelineView::onExpandTrackTriggered);
        else
          menu->addAction(tr("&Collapse"), this, &TimelineView::onCollapseTrackTriggered);

        menu->addSeparator();
      }
    }

    menu->addAction(tr("Add &Layer"), this, &TimelineView::onAddLayerTriggered);

    if (mouse_.item_cursor.event->TestFlag(TimelineItem::Flag::kEditing))
    {
      if (mouse_.edits.event_list.size() > 1)
        menu->addAction(tr("&Delete %1 Events").arg(mouse_.edits.event_list.size()), this, &TimelineView::onDeleteTriggered);
      else
        menu->addAction(tr("&Delete Event"), this, &TimelineView::onDeleteTriggered);

      menu->addAction(tr("&Trim"), this, &TimelineView::onTrimTriggered);
      menu->addAction(tr("Expand Right"), this, &TimelineView::onFillRightTriggered);
      menu->addAction(tr("Expand Left"), this, &TimelineView::onFillLeftTriggered);
      menu->addAction(tr("Expand All"), this, &TimelineView::onFillAllTriggered);
    }

    if (mouse_.item_cursor.event->GetTarget().GetType() == ObjectType::kSequence)
    {
      menu->addAction(tr("&Load"), this, &TimelineView::onLoadNestedSequenceTriggered);
      menu_data_.target = mouse_.item_cursor.event->GetTarget();
    }

    if (IsTargetObject(mouse_.item_cursor.event->GetTarget().GetType()))
    {
      menu->addSeparator();
      menu->addAction(tr("Set as %1 Template").arg(GetObjectTypeName(mouse_.item_cursor.event->GetTarget().GetType(), TextFormat::kTranslated)), this, &TimelineView::onSetTemplateTriggered);
    }

    menu->addSeparator();
    menu->addAction(tr("Add &Bookmark"), this, &TimelineView::onAddBookmarkTriggered);
    menu->addAction(tr("Add &Stop"), this, &TimelineView::onAddPauseBookmarkTriggered);

    if (FLOWDB.FindAudio())
    {
      menu->addSeparator();
      menu->addAction(tr("&Move Audio Here"), this, &TimelineView::onMoveAudioTriggered);
    }

    menu_data_.track_id = mouse_.item_cursor.event->GetTrackId();
    menu_data_.event_id = mouse_.item_cursor.event->GetId();
  }
  else if (mouse_.item_cursor.bookmark && mouse_.item_cursor.bookmark->TestFlag(TimelineItem::Flag::kEditing))
  {
    if (mouse_.edits.bookmark_list.size() > 1)
      menu->addAction(tr("&Delete %1 Stops/Bookmarks").arg(mouse_.edits.bookmark_list.size()), this, &TimelineView::onDeleteTriggered);
    else
      menu->addAction(tr("&Delete Stop/Bookmark"), this, &TimelineView::onDeleteTriggered);
  }
  else
  {
    std::shared_ptr<TrackItem> track = TrackItemForPos(pos.y());
    if (track)
    {
      const std::optional<AnimationLayers>& layers = track->GetAnimationLayers();
      if (layers.has_value())
      {
        if (layers->empty())
          menu->addAction(tr("&Open"), this, &TimelineView::onExpandTrackTriggered);
        else
          menu->addAction(tr("&Collapse"), this, &TimelineView::onCollapseTrackTriggered);

        menu_data_.track_id = track->GetId();
        menu->addSeparator();
      }
    }
    else
    {
      bool can_expand_or_collapse = false;
      std::optional<bool> all_expanded;

      for (TrackItems::const_iterator i = tracks_.begin(); i != tracks_.end(); ++i)
      {
        const std::optional<AnimationLayers>& layers = i->second->GetAnimationLayers();
        if (!layers.has_value())
          continue;

        can_expand_or_collapse = true;

        bool expanded = !layers->empty();
        if (!all_expanded.has_value())
        {
          all_expanded = expanded;
        }
        else if (all_expanded.value() != expanded)
        {
          all_expanded.reset();  // have both expanded & collapsed tracks
          break;
        }
      }

      if (can_expand_or_collapse)
      {
        if (all_expanded.has_value())
        {
          if (all_expanded.value())
            menu->addAction(tr("&Collapse All Tracks"), this, &TimelineView::onCollapseAllTriggered);
          else
            menu->addAction(tr("&Expand All Tracks"), this, &TimelineView::onExpandAllTriggered);
        }
        else
        {
          menu->addAction(tr("&Expand All Tracks"), this, &TimelineView::onExpandAllTriggered);
          menu->addAction(tr("&Collapse All Tracks"), this, &TimelineView::onCollapseAllTriggered);
        }

        menu->addSeparator();
      }
    }

    menu->addAction(tr("Add &Bookmark"), this, &TimelineView::onAddBookmarkTriggered);
    menu->addAction(tr("Add &Stop"), this, &TimelineView::onAddPauseBookmarkTriggered);

    if (FLOWDB.FindAudio())
    {
      menu->addSeparator();
      menu->addAction(tr("&Move Audio Here"), this, &TimelineView::onMoveAudioTriggered);
    }
  }

  menu->popup(mapToGlobal(pos));
}

void TimelineView::paintEvent(QPaintEvent* /*event*/)
{
  QStyleOption opt;
  opt.initFrom(this);

  QPainter painter(this);
  painter.fillRect(rect(), opt.palette.color(QPalette::Window));
  painter.setClipRect(view_rect_.adjusted(0, 0, -1, -1));

  QPoint offset(-h_scroll_->value(), -v_scroll_->value());

  PaintTracks(painter, offset);
  PaintOutOfBounds(painter, opt, offset);
  PaintAudio(painter, opt, offset);
  PaintTime(painter, opt, offset);
  PaintDragRect(painter, opt);
  PaintMouse(painter, opt);
  PaintPlayhead(painter, opt);
  PaintDrag(painter, opt);
}

void TimelineView::PaintOutOfBounds(QPainter& painter, const QStyleOption& opt, const QPoint& offset)
{
  int end_x = sequence_end_x_ + offset.x() + 1;
  if (end_x > view_rect_.right())
    return;

  QRect end_rect = view_rect_;
  end_rect.setLeft(end_x);
  IconKey icon(IconType::kOutOfBounds, QSize(256, 256), devicePixelRatio(), opt.palette.color(QPalette::Window).lighter(200));
  painter.fillRect(end_rect, FLOWICONS.Get(icon));
}

void TimelineView::PaintDragRect(QPainter& painter, const QStyleOption& opt)
{
  if (!mouse_.drag_rect.active)
    return;

  QColor color = opt.palette.color(QPalette::WindowText);
  painter.setPen(QPen(color.darker(), 2, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
  color.setAlpha(15);
  painter.setBrush(color);
  painter.drawRect(mouse_.drag_rect.rect.translated(QPoint(-h_scroll_->value(), -v_scroll_->value())));
}

void TimelineView::PaintBookmarks(QPainter& painter, const QPoint& offset)
{
  if (!bookmarks_.empty())
  {
    // skip to 1st visible bookmark
    int vl = view_rect_.left() - offset.x();
    BookmarkItems::const_iterator i = bookmarks_.upper_bound(vl);
    if (i == bookmarks_.end() || i != bookmarks_.begin())
      --i;

    if (i->second->GetRect().right() < vl)
      ++i;  // skip past first non-visible bookmark

    painter.setRenderHint(QPainter::Antialiasing, true);
    int vr = view_rect_.right() - offset.x();
    for (; i != bookmarks_.end(); ++i)
    {
      if (i->second->GetRect().x() > vr)
        break;  // beyond last visible bookmark

      i->second->Paint(painter, QPoint(offset.x(), 0));
    }
  }

  for (EditBookmarkItemList::const_iterator edit_iter = mouse_.edits.bookmark_list.begin(); edit_iter != mouse_.edits.bookmark_list.end(); ++edit_iter)
    edit_iter->edit->Paint(painter, QPoint(offset.x(), 0));
}

void TimelineView::PaintAudio(QPainter& painter, const QStyleOption& opt, const QPoint& offset)
{
  painter.fillRect(time_rect_, opt.palette.color(QPalette::Window));

  qreal dpr = devicePixelRatioF();
  if (dpr <= 0)
    dpr = 1;

  qreal pixelsPerSecond = PosForTime(Time::ForSeconds(1), /*scroll*/ false) * audio_.time_scale_for_fps;

  if (!audio_.dirty && (!qFuzzyCompare(audio_.dpr, dpr) || !qFuzzyCompare(audio_.pixelsPerSecond, pixelsPerSecond)))
    audio_.dirty = true;

  if (audio_.dirty)
  {
    audio_.dpr = dpr;
    audio_.pixelsPerSecond = pixelsPerSecond;
    audio_.dirty = false;

    std::shared_ptr<const AudioObject> audio = FLOWDB.FindAudio();
    if (audio && !audio->GetFileData().isEmpty())
    {
      AudioImager::Options options;
      options.pixelsPerSecond = audio_.pixelsPerSecond;
      options.size = QSize(0, time_rect_.height());
      options.devicePixelRatio = audio_.dpr;

      std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
      if (runtime)
      {
        Cmd cmd(runtime->GetKey());
        RuntimeObject::WriteStatus(BusyStatus::kLoadingAudio, cmd.json());
        FLOWDB.Submit(cmd);
      }

      audio_.generating = true;
      audio_.imager.Generate(audio->GetFileData(), audio->GetClip(), audio->GetLTCChannel(), options);
    }
    else if (!audio_.img.isNull())
    {
      audio_.img = QImage();
      audio_.generating = false;
    }
  }

  if (audio_.img.isNull())
    return;

  QSize layout_size(qRound(audio_.seconds * audio_.pixelsPerSecond), qRound(audio_.img.height() / dpr));
  int x = time_rect_.x() + offset.x() + PosForTime(audio_.t, /*scroll*/ false);
  if (x > time_rect_.right() || (x + layout_size.width()) <= time_rect_.left())
    return;  // not visible

  painter.drawImage(QRect(QPoint(x, time_rect_.y()), layout_size), audio_.img);
}

void TimelineView::PaintTime(QPainter& painter, const QStyleOption& opt, const QPoint& offset)
{
  painter.setFont(font());

  PaintBookmarks(painter, offset);

  painter.setPen(QPen(opt.palette.color(QPalette::WindowText), 2));

  int y0 = playhead_rect_.y();
  int y2 = playhead_rect_.bottom();
  int y1 = qRound((y0 + y2) / 2.0);

  // draw first time
  const int kMinGap = 40;
  int x = time_rect_.x();
  Time t = TimeForPos(x);
  QString str = t.ToString(time_format_);
  QRect br;
  painter.drawText(QRect(x, time_rect_.y(), time_rect_.width(), time_rect_.height()), Qt::AlignLeft | Qt::AlignTop | Qt::TextDontClip, str, &br);
  painter.drawLine(QPoint(x + 1, y0), QPoint(x + 1, y2));

  // determine time step size if time format or scale has changed
  if (time_step_.time_data.format != time_format_ || !qFuzzyCompare(time_step_.time_data.scale, time_scale_))
  {
    int min_width = br.width() + kMinGap;
    int max_width = br.width() * 10;
    Time time_for_width = TimeForPos(min_width, /*scroll*/ false);
    time_step_.major = time_for_width + Time(1);
    for (int p = 1;; ++p)
    {
      Time step = SnapNext(time_for_width, Time(pow(10, p)));
      if (PosForTime(step, /*scroll*/ false) > max_width)
        break;

      time_step_.major = step;
    }

    time_step_.minor = time_step_.major / 10;
    time_step_.time_data.format = time_format_;
    time_step_.time_data.scale = time_scale_;
  }

  // draw minor lines
  std::optional<int> prev_x;
  if (time_step_.minor > Time(0) && time_step_.minor < time_step_.major)
  {
    painter.setPen(QPen(opt.palette.color(QPalette::Disabled, QPalette::WindowText), 2));

    Time t_minor = t;
    for (;;)
    {
      t_minor = SnapNext(t_minor, time_step_.minor);
      x = PosForTime(t_minor);
      if (x > time_rect_.right() || (prev_x.has_value() && x <= prev_x.value()))
        break;

      painter.drawLine(QPoint(x, y1), QPoint(x, y2));
      prev_x = x;
    }

    painter.setPen(QPen(opt.palette.color(QPalette::WindowText), 2));
  }

  // draw remaining times
  int min_x = br.right() + kMinGap / 2 + 1;
  prev_x.reset();
  for (;;)
  {
    t = SnapNext(t, time_step_.major);
    str = t.ToString(time_format_);
    int w = fontMetrics().horizontalAdvance(str);
    x = PosForTime(t);
    int str_x = x - qRound(w / 2.0);
    if (str_x > time_rect_.right() || (prev_x.has_value() && x <= prev_x.value()))
      break;  // done

    if (str_x <= min_x)
      continue;  // overlaps with first time

    painter.drawText(QRect(str_x, time_rect_.y(), w, time_rect_.height()), Qt::AlignHCenter | Qt::AlignTop | Qt::TextDontClip, str);
    painter.drawLine(QPoint(x, y0), QPoint(x, y2));
    prev_x = x;
  }
}

void TimelineView::PaintPlayhead(QPainter& painter, const QStyleOption& opt)
{
  int s = playhead_rect_.height();
  int half_s = qRound(s / 2.0);
  int x = qMax(1, PosForTime(playhead_.t));
  playhead_.rect = QRect(x - half_s, playhead_rect_.y() - 1, s, s);

  IconKey key(IconType::kPlayhead, QSize(s, s), devicePixelRatioF());
  if (mouse_.edits.grabbed.has_value() ? mouse_.edits.grabbed->playhead : mouse_.item_cursor.playhead)
    key.brush = key.brush.lighter(135);
  const QImage& icon = FLOWICONS.Get(key);
  painter.drawImage(playhead_.rect.topLeft(), icon);

  if (mouse_.edits.grabbed.has_value() && mouse_.edits.grabbed->playhead)
  {
    PaintMouse(painter, opt, QPoint(x, mouse_.pos.y()), key.brush);
  }
  else
  {
    painter.setPen(QPen(key.brush, 2));
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.drawLine(x, playhead_.rect.y() + half_s, x, view_rect_.bottom());
  }
}

void TimelineView::PaintTracks(QPainter& painter, const QPoint& offset)
{
  if (!tracks_.empty())
  {
    // skip to 1st visible track
    TrackItems::const_iterator track_iter = tracks_.upper_bound(-offset.y());
    if (track_iter == tracks_.end() || track_iter != tracks_.begin())
      --track_iter;

    if ((track_iter->second->GetRect().bottom() + offset.y()) < view_rect_.top())
      ++track_iter;

    std::shared_ptr<TrackItem> highlight_track;
    if (drag_.has_value())
      highlight_track = TrackItemForPos(drag_->y());

    for (; track_iter != tracks_.end(); ++track_iter)
    {
      if ((track_iter->second->GetRect().y() + offset.y()) > view_rect_.bottom())
        break;  // beyond last visible track

      track_iter->second->Paint(painter, view_rect_, offset, highlight_track);
    }
  }

  const EditKeyframeItemLookup* keyframes = nullptr;
  if (!mouse_.edits.keyframe_lookup.empty())
    keyframes = &mouse_.edits.keyframe_lookup;

  for (EditEventItemList::const_iterator edit_iter = mouse_.edits.event_list.begin(); edit_iter != mouse_.edits.event_list.end(); ++edit_iter)
    edit_iter->edit->Paint(painter, view_rect_, /*sorted*/ false, offset, keyframes);
}

void TimelineView::PaintDrag(QPainter& painter, const QStyleOption& opt)
{
  if (!drag_.has_value())
    return;

  PaintMouse(painter, opt, *drag_, QColor(235, 74, 69));
}

void TimelineView::PaintMouse(QPainter& painter, const QStyleOption& opt)
{
  if (drag_.has_value() || !mouse_.over || (mouse_.edits.grabbed.has_value() && mouse_.edits.grabbed->playhead))
    return;

  QPoint pos = mouse_.pos;

  // snap to grabbed item
  if (mouse_.edits.grabbed.has_value() && mouse_.edits.grabbed->cursor.type == TimelineItem::CursorType::kDefault)
  {
    EditEventItem* edit_event = mouse_.edits.GetGrabbedEvent();
    if (edit_event)
    {
      EditKeyframeItem* edit_keyframe = mouse_.edits.GetGrabbedKeyframe();
      if (edit_keyframe)
        pos.setX(PosForTime(edit_event->edit->GetTime() + edit_keyframe->edit->GetTime()));
      else
        pos.setX(PosForTime(edit_event->edit->GetTime()));
    }
    else
    {
      EditBookmarkItem* edit_bookmark = mouse_.edits.GetGrabbedBookmark();
      if (edit_bookmark)
        pos.setX(PosForTime(edit_bookmark->edit->GetTime()));
    }
  }

  PaintMouse(painter, opt, pos, opt.palette.color(QPalette::WindowText).darker());
}

void TimelineView::PaintMouse(QPainter& painter, const QStyleOption& opt, const QPoint& pos, const QColor& color)
{
  Time t = std::max(Time(0), TimeForPos(pos.x(), /*scroll*/ true, /*snap*/ true));
  int x = std::max(1, PosForTime(t));

  const int kMargin = 6;
  const int kViewMargin = 3;
  QString str = t.ToString(time_format_);
  QSize str_size = painter.fontMetrics().boundingRect(str).size() + QSize(kMargin * 2, kMargin * 2);
  int sx = std::clamp(x - qRound(str_size.width() / 2.0), view_rect_.x() + kViewMargin, view_rect_.right() - str_size.width() - kViewMargin);
  int sy = std::clamp(pos.y() + 40, time_rect_.bottom() + 1 + kViewMargin, view_rect_.bottom() - str_size.height() - kViewMargin);
  QRect str_rect(sx, sy, str_size.width(), str_size.height());

  painter.setPen(QPen(color, 2));
  painter.setRenderHint(QPainter::Antialiasing, false);
  painter.drawLine(QPoint(x, playhead_rect_.y()), QPoint(x, view_rect_.bottom()));
  painter.setPen(Qt::NoPen);
  painter.setBrush(color);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.drawRoundedRect(str_rect, TimelineItem::kRoundedRectCorner, TimelineItem::kRoundedRectCorner);
  painter.setPen(opt.palette.color(QPalette::Window));
  painter.drawText(str_rect, Qt::AlignCenter, str);
}

void TimelineView::dragEnterEvent(QDragEnterEvent* event)
{
  const QMimeData* q = event->mimeData();
  if (!q)
  {
    event->ignore();
    return;
  }

  if (q->hasUrls())
  {
    event->ignore();
    return;
  }

  MimeData mime(q);
  if (mime.GetObjectList().IsEmpty())
  {
    event->ignore();
    return;
  }

  drag_ = event->position().toPoint();
  UpdateAutoScroll();
  event->accept();
  update();
}

void TimelineView::dragLeaveEvent(QDragLeaveEvent* event)
{
  if (!drag_.has_value())
  {
    event->ignore();
    return;
  }

  drag_.reset();
  UpdateAutoScroll();
  event->accept();
  update();
}

void TimelineView::dragMoveEvent(QDragMoveEvent* event)
{
  const QMimeData* q = event->mimeData();
  if (!q)
  {
    event->ignore();
    return;
  }

  if (q->hasUrls())
  {
    event->ignore();
    return;
  }

  MimeData mime(q);
  if (mime.GetObjectList().IsEmpty())
  {
    event->ignore();
    return;
  }

  drag_ = event->position().toPoint();
  UpdateAutoScroll();
  event->accept();
  update();
}

void TimelineView::dropEvent(QDropEvent* event)
{
  const QMimeData* q = event->mimeData();
  if (!q)
    return;

  if (q->hasUrls())
    return;

  event->setDropAction(Qt::CopyAction);  // so it is not "moved" out from the library view

  if (!drag_.has_value())
    return;

  QPoint pos = drag_.value();

  drag_.reset();
  UpdateAutoScroll();
  update();

  MimeData mime(q);

  const ObjectKeyList::Values& keys = mime.GetObjectList().values();
  if (keys.empty())
    return;

  event->accept();
  setFocus();

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  std::shared_ptr<const TrackObject> track;
  std::shared_ptr<TrackItem> item = TrackItemForPos(pos.y());
  if (item)
    track = FLOWDB.FindTrack(item->GetId());

  Time t = TimeForPos(pos.x(), /*scroll*/ true, /*snap*/ true);

  CmdGroup group;
  int count = 0;

  ObjectKeyList new_tracks;
  EditEventItemList selection;
  for (ObjectKeyList::Values::const_iterator i = keys.begin(); i != keys.end(); ++i)
  {
    if (!DropObjectKey(*seq, track, t, *i, new_tracks, group, selection))
      continue;

    if (track)
    {
      std::optional<size_t> index = seq->GetTracks().IndexForKey(track->GetKey());
      if (index.has_value() && (index.value() + 1) < seq->GetTracks().values().size())
        track = FLOWDB.FindTrack(seq->GetTracks().values()[index.value() + 1].GetId());
      else
        track.reset();
    }

    ++count;
  }

  if (!new_tracks.IsEmpty())
  {
    Cmd cmd(seq->GetKey());
    ObjectKeyList tracks = seq->GetTracks();
    tracks.Add(new_tracks);
    SequenceObject::WriteTracks(tracks, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (count > 1)
    group.SetText(tr("Add %1 New Events").arg(count));
  else
    group.SetText(tr("Add New Event"));

  FLOWDB.Submit(group, /*flush*/ true);

  if (!selection.empty())
  {
    SetSelection(selection, EditKeyframeItemList(), EditBookmarkItemList());
    UpdateInspectorData();
  }
}

bool TimelineView::DropObjectKey(const SequenceObject& seq, std::shared_ptr<const TrackObject> track, const Time& t, const ObjectKey& key, ObjectKeyList& new_tracks, CmdGroup& group,
                                 EditEventItemList& selection)
{
  switch (key.GetType())
  {
    case ObjectType::kSequence:
    {
      if (key.GetId() == seq.GetId())
        return false;  // cannot drop sequence onto itself
    }
    break;

    case ObjectType::kTrack:
    {
      if (seq.GetTracks().Contains(key))
        return false;  // sequence already contains this track
    }
    break;

    case ObjectType::kChannelTarget:
    case ObjectType::kGroupTarget:
    case ObjectType::kSubTarget:
    case ObjectType::kMacroTarget:
    case ObjectType::kCueTarget:
    case ObjectType::kCustomTarget: break;

    default: return false;  // object type not allowed
  }

  const EventTemplate* event_template = nullptr;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    event_template = settings->GetTemplates().Find(key.GetType());

  // create a new event
  EventObject new_event;
  TrackObject::Event new_track_event;
  new_track_event.id = new_event.GetId();

  if (event_template)
  {
    new_event = event_template->event;
    new_event.MakeUnique();
    new_event.SetId(new_track_event.id);
    new_track_event.duration = event_template->duration;
  }
  else
    new_track_event.duration = new_event_duration_;

  new_event.SetTarget(key);

  Time new_event_time = t;

  if (track)
  {
    // add new event to existing track
    TrackObject::EventList events = track->GetEventList();
    if (!TrackObject::InsertEvent(new_event_time, new_track_event, events))
      return false;

    // add new event
    group.Add(Cmd(new_event));

    // add new event to track
    Cmd cmd(track->GetKey());
    TrackObject::WriteEventList(events, cmd.json());
    group.Add(cmd);

    // select new event
    EditEventItem selection_item;
    selection_item.edit = std::make_shared<EventItem>();
    selection_item.edit->SetId(new_event.GetId());
    selection_item.edit->SetTrackId(track->GetId());
    selection.push_back(selection_item);
  }
  else
  {
    // add new event to new track
    TrackObject::EventList events;
    if (!TrackObject::InsertEvent(new_event_time, new_track_event, events))
      return false;

    // add default animations
    if (!event_template)
    {
      switch (key.GetType())
      {
        case ObjectType::kChannelTarget:
        case ObjectType::kGroupTarget:
        {
          EventObject::AnimationList animations;

          // intensity
          {
            Keyframe keyframe_start;
            keyframe_start.SetValue(0);
            Keyframe keyframe_end;
            keyframe_end.SetValue(100);

            Animation animation;
            animation.SetOsc(QLatin1String("/param/intensity"));
            animation.InsertKeyframe(Time(0), keyframe_start);
            animation.InsertKeyframe(new_event_duration_, keyframe_end);
            animations.push_back(animation);
          }

          // color
          {
            Keyframe keyframe_start;
            keyframe_start.SetValue3(QVector3D(1, 0, 0));
            keyframe_start.SetType(ValueType::kColor);
            Keyframe keyframe_end;
            keyframe_end.SetValue3(QVector3D(0, 0, 1));
            keyframe_end.SetType(ValueType::kColor);

            Animation animation;
            animation.SetOsc(QLatin1String("/color/rgb"));
            animation.InsertKeyframe(Time(0), keyframe_start);
            animation.InsertKeyframe(new_event_duration_, keyframe_end);
            animations.push_back(animation);
          }

          new_event.SetAnimations(animations);
        }
        break;

        case ObjectType::kSubTarget:
        case ObjectType::kMacroTarget:
        case ObjectType::kCueTarget:
        {
          Keyframe keyframe;
          keyframe.SetType(ValueType::kTrigger);
          keyframe.SetOsc(QLatin1String("/fire"));

          Animation animation;
          animation.SetOsc(QString());
          animation.InsertKeyframe(new_event_duration_ / 2, keyframe);

          EventObject::AnimationList animations;
          animations.push_back(animation);

          new_event.SetAnimations(animations);
        }
        break;

        case ObjectType::kCustomTarget:
        {
          Keyframe keyframe_start;
          keyframe_start.SetValue(0);
          Keyframe keyframe_end;
          keyframe_end.SetValue(100);

          Animation animation;
          animation.SetOsc(QLatin1String("/value"));
          animation.InsertKeyframe(Time(0), keyframe_start);
          animation.InsertKeyframe(new_event_duration_, keyframe_end);

          EventObject::AnimationList animations;
          animations.push_back(animation);

          new_event.SetAnimations(animations);
        }
        break;

        default: break;
      }
    }

    // add new event
    group.Add(Cmd(new_event));

    // add new track
    TrackObject new_track;
    InitNewTrack(new_track);
    new_track.SetEventList(events);
    group.Add(Cmd(new_track));

    // add track to sequence
    new_tracks.Add(new_track.GetKey());

    // select new event
    EditEventItem selection_item;
    selection_item.edit = std::make_shared<EventItem>();
    selection_item.edit->SetId(new_event.GetId());
    selection_item.edit->SetTrackId(new_track.GetId());
    selection.push_back(selection_item);
  }

  return true;
}

void TimelineView::ZoomTimeScale(QWheelEvent* event)
{
  double delta = event->angleDelta().y() * 0.02 / 120.0;

  if (!qFuzzyIsNull(delta))
  {
    std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
    if (settings)
    {
      Cmd cmd(settings->GetKey());
      SettingsObject::WriteTimelineScale(time_scale_ + delta, cmd.json());
      FLOWDB.Submit(CmdGroup(cmd, tr("Zoom")), /*flush*/ true);
    }
  }

  event->accept();
}

void TimelineView::wheelEvent(QWheelEvent* event)
{
  if (!time_rect_.contains(event->position().toPoint()))
  {
    event->ignore();
    return;
  }

  ZoomTimeScale(event);
}

void TimelineView::HandleWheel(QWheelEvent* event)
{
  if (event->modifiers().testFlag(Qt::ControlModifier))
  {
    ZoomTimeScale(event);
    return;
  }

  QPoint pixels = event->pixelDelta();
  if (pixels.isNull())
    pixels = event->angleDelta() / 15;

  if (h_scroll_->isEnabled())
    h_scroll_->setValue(h_scroll_->value() - pixels.x());

  if (v_scroll_->isEnabled())
    v_scroll_->setValue(v_scroll_->value() - pixels.y());

  event->accept();
}

void TimelineView::mouseMoveEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TimelineView::mousePressEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TimelineView::mouseReleaseEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TimelineView::mouseDoubleClickEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TimelineView::HandleMouseEvent(QMouseEvent* event)
{
  if (mouse_.delta.has_value())
    mouse_.delta = event->pos() - mouse_.pos;
  else
    mouse_.delta = QPoint();

  mouse_.pos = event->pos();
  mouse_.over = true;

  if (mouse_.item_cursor.event)
    mouse_.item_cursor.event->SetFlag(TimelineItem::Flag::kHover, false);

  if (mouse_.item_cursor.keyframe)
    mouse_.item_cursor.keyframe->SetFlag(TimelineItem::Flag::kHover, false);

  if (mouse_.item_cursor.bookmark)
    mouse_.item_cursor.bookmark->SetFlag(TimelineItem::Flag::kHover, false);

  if (mouse_.drag_rect.active)
  {
    mouse_.item_cursor = TimelineItem::ItemCursor();
  }
  else
  {
    mouse_.item_cursor = CursorForPos(event->pos());

    if (mouse_.item_cursor.keyframe)
    {
      mouse_.item_cursor.keyframe->SetFlag(TimelineItem::Flag::kHover, true);
    }
    else if (mouse_.item_cursor.event && !mouse_.item_cursor.animation)
    {
      if (mouse_.edits.keyframe_list.empty())
        mouse_.item_cursor.event->SetFlag(TimelineItem::Flag::kHover, true);
    }
    else if (mouse_.item_cursor.bookmark)
    {
      mouse_.item_cursor.bookmark->SetFlag(TimelineItem::Flag::kHover, true);
    }
  }

  switch (event->type())
  {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: HandleMousePress(event); break;
    case QEvent::MouseButtonRelease: HandleMouseRelease(event); break;
    case QEvent::MouseMove: HandleMouseMove(event); break;
    default: break;
  }

  if (mouse_.drag_rect.active)
  {
    unsetCursor();
  }
  else if (mouse_.edits.grabbed.has_value())
  {
    HandleMouseGrabbed(event);
  }
  else if (mouse_.item_cursor.keyframe)
  {
    if (!event->buttons().testFlag(Qt::LeftButton) && mouse_.item_cursor.keyframe->TestFlag(TimelineItem::Flag::kEditing))
      setCursor(Qt::OpenHandCursor);
    else
      unsetCursor();
  }
  else if (mouse_.item_cursor.bookmark)
  {
    if (!event->buttons().testFlag(Qt::LeftButton) && mouse_.item_cursor.bookmark->TestFlag(TimelineItem::Flag::kEditing))
      setCursor(Qt::OpenHandCursor);
    else
      unsetCursor();
  }
  else if (mouse_.item_cursor.playhead)
  {
    setCursor(Qt::OpenHandCursor);
  }
  else if (!event->buttons().testFlag(Qt::LeftButton) && mouse_.item_cursor.event && mouse_.item_cursor.event->TestFlag(TimelineItem::Flag::kEditing) &&
           mouse_.edits.GetEditMode() == EditMode::kEvents)
  {
    BEGIN_SWITCH_ENUM_ERROR_CHECK;

    switch (mouse_.item_cursor.cursor.type)
    {
      case TimelineItem::CursorType::kDefault: setCursor(Qt::OpenHandCursor); break;

      case TimelineItem::CursorType::kLeftResize:
      case TimelineItem::CursorType::kRightResize: setCursor(Qt::SizeHorCursor); break;
    }

    END_SWITCH_ENUM_ERROR_CHECK;
  }
  else if (event->buttons().testFlag(Qt::MiddleButton))
  {
    setCursor(Qt::ClosedHandCursor);
  }
  else
    unsetCursor();

  UpdateAutoScroll();
  update();
}

void TimelineView::HandleMousePress(QMouseEvent* event)
{
  mouse_.drag_rect = DragRect();
  mouse_.drag_rect.anchor = event->pos() + QPoint(h_scroll_->value(), v_scroll_->value());

  if (event->button() == Qt::LeftButton)
    mouse_.edits.Select(mouse_.item_cursor, event->modifiers());

  UpdateInspectorData();
}

void TimelineView::HandleMouseRelease(QMouseEvent* event)
{
  mouse_.drag_rect = DragRect();

  if (mouse_.edits.grabbed.has_value() && event->button() == Qt::LeftButton)
  {
    FinishMouseEdits();
    mouse_.edits.grabbed.reset();
  }

  UpdateInspectorData();
}

void TimelineView::HandleMouseMove(QMouseEvent* event)
{
  if (event->buttons().testFlag(Qt::MiddleButton))
  {
    if (mouse_.delta.has_value())
    {
      if (h_scroll_->isEnabled())
        h_scroll_->setValue(h_scroll_->value() - mouse_.delta->x());

      if (v_scroll_->isEnabled())
        v_scroll_->setValue(v_scroll_->value() - mouse_.delta->y());
    }

    return;
  }

  if (mouse_.edits.grabbed.has_value() || !mouse_.drag_rect.anchor.has_value())
    return;

  QPoint p = event->pos() + QPoint(h_scroll_->value(), v_scroll_->value());
  QPoint tl(std::min(p.x(), mouse_.drag_rect.anchor->x()), std::min(p.y(), mouse_.drag_rect.anchor->y()));
  QPoint br(std::max(p.x(), mouse_.drag_rect.anchor->x()), std::max(p.y(), mouse_.drag_rect.anchor->y()));
  mouse_.drag_rect.rect = QRect(tl, br);

  if (mouse_.drag_rect.active)
  {
    mouse_.drag_rect.query.mode = mouse_.edits.GetEditMode();
    ItemsForRect(mouse_.drag_rect.rect, mouse_.drag_rect.query);

    // select items in drag rect
    TimelineItem::ItemCursor item_cursor;

    if (mouse_.drag_rect.query.mode == EditMode::kEvents)
    {
      for (EventSet::const_iterator i = mouse_.drag_rect.query.events.begin(); i != mouse_.drag_rect.query.events.end(); ++i)
      {
        item_cursor.event = *i;
        mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
      }

      EventSet deselect;
      for (EditEventItemList::const_iterator i = mouse_.edits.event_list.begin(); i != mouse_.edits.event_list.end(); ++i)
      {
        if (mouse_.drag_rect.query.events.find(i->item) == mouse_.drag_rect.query.events.end() &&
            mouse_.drag_rect.query.event_ignore_list.find(i->item) == mouse_.drag_rect.query.event_ignore_list.end())
          deselect.insert(i->item);
      }

      for (EventSet::const_iterator i = deselect.begin(); i != deselect.end(); ++i)
      {
        item_cursor.event = *i;
        mouse_.edits.Select(item_cursor, Qt::ControlModifier);
      }
    }
    else if (mouse_.drag_rect.query.mode == EditMode::kKeyframes)
    {
      for (KeyframeSet::const_iterator i = mouse_.drag_rect.query.keyframes.begin(); i != mouse_.drag_rect.query.keyframes.end(); ++i)
      {
        item_cursor.keyframe = *i;
        item_cursor.event = EventItemForKeyframeItem(item_cursor.keyframe);
        mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
      }

      KeyframeSet deselect;
      for (EditKeyframeItemList::const_iterator i = mouse_.edits.keyframe_list.begin(); i != mouse_.edits.keyframe_list.end(); ++i)
      {
        if (mouse_.drag_rect.query.keyframes.find(i->item) == mouse_.drag_rect.query.keyframes.end() &&
            mouse_.drag_rect.query.keyframe_ignore_list.find(i->item) == mouse_.drag_rect.query.keyframe_ignore_list.end())
          deselect.insert(i->item);
      }

      for (KeyframeSet::const_iterator i = deselect.begin(); i != deselect.end(); ++i)
      {
        item_cursor.keyframe = *i;
        item_cursor.event = EventItemForKeyframeItem(item_cursor.keyframe);
        mouse_.edits.Select(item_cursor, Qt::ControlModifier);
      }
    }
    else if (mouse_.drag_rect.query.mode == EditMode::kBookmarks)
    {
      for (BookmarkSet::const_iterator i = mouse_.drag_rect.query.bookmarks.begin(); i != mouse_.drag_rect.query.bookmarks.end(); ++i)
      {
        item_cursor.bookmark = *i;
        mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
      }

      BookmarkSet deselect;
      for (EditBookmarkItemList::const_iterator i = mouse_.edits.bookmark_list.begin(); i != mouse_.edits.bookmark_list.end(); ++i)
      {
        if (mouse_.drag_rect.query.bookmarks.find(i->item) == mouse_.drag_rect.query.bookmarks.end() &&
            mouse_.drag_rect.query.bookmark_ignore_list.find(i->item) == mouse_.drag_rect.query.bookmark_ignore_list.end())
          deselect.insert(i->item);
      }

      for (BookmarkSet::const_iterator i = deselect.begin(); i != deselect.end(); ++i)
      {
        item_cursor.bookmark = *i;
        mouse_.edits.Select(item_cursor, Qt::ControlModifier);
      }
    }

    UpdateInspectorData();
  }
  else
  {
    QPoint delta = mouse_.drag_rect.rect.bottomRight() - mouse_.drag_rect.rect.topLeft();
    if (delta.manhattanLength() >= QApplication::startDragDistance())
    {
      // activate drag rect
      for (const EditEventItem& edit : mouse_.edits.event_list)
        mouse_.drag_rect.query.event_ignore_list.insert(edit.item);

      for (const EditKeyframeItem& edit : mouse_.edits.keyframe_list)
        mouse_.drag_rect.query.keyframe_ignore_list.insert(edit.item);

      for (const EditBookmarkItem& edit : mouse_.edits.bookmark_list)
        mouse_.drag_rect.query.bookmark_ignore_list.insert(edit.item);

      mouse_.drag_rect.active = true;
    }
  }
}

void TimelineView::ScaleKeyframesForEventResize()
{
  for (EditEventItemList::iterator event_iter = mouse_.edits.event_list.begin(); event_iter != mouse_.edits.event_list.end(); ++event_iter)
  {
    EditEventItem& edit_event = *event_iter;

    const AnimationItems& animations = edit_event.item->GetAnimations();
    for (AnimationItems::const_iterator anim_iter = animations.begin(); anim_iter != animations.end(); ++anim_iter)
    {
      const std::shared_ptr<AnimationItem> animation = anim_iter->second;

      const KeyframeItems& keyframes = animation->GetKeyframes();
      for (KeyframeItems::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
      {
        const std::shared_ptr<KeyframeItem> keyframe = keyframe_iter->second;

        float percent = 0;
        if (edit_event.item->GetDuration().GetMs() > 0)
          percent = static_cast<float>(keyframe->GetTime().GetMs() / edit_event.item->GetDuration().GetMs());

        // find matching edit items
        std::shared_ptr<AnimationItem> edit_animation = edit_event.edit->AnimationItemForId(animation->GetId());
        if (!edit_animation)
          continue;  // no such animation

        std::shared_ptr<KeyframeItem> edit_keyframe = edit_animation->KeyframeItemForId(keyframe->GetId());
        if (!edit_keyframe)
          continue;  // no such keyframe

        if (edit_event.edit->GetDuration() != edit_event.item->GetDuration())
          edit_keyframe->SetTime(Time::Rounded(edit_event.edit->GetDuration().GetMs() * percent));
        else
          edit_keyframe->SetTime(keyframe->GetTime());

        int x = PosForTime(edit_keyframe->GetTime(), /*scroll*/ false);
        QRect r = edit_keyframe->GetRect();
        int half_w = qRound(r.width() / 2.0);
        r.moveTo(x - half_w, r.y());
        edit_keyframe->SetRect(r);
      }
    }
  }
}

void TimelineView::ResizeItem(std::shared_ptr<EventItem> item, Time t, bool left)
{
  if (left)
  {
    Time max_t = item->GetTime() + item->GetDuration() - snap_;

    Time min_t = Time(0);
    if (item->GetResizeMin().has_value() && t < item->GetResizeMin().value())
      min_t = item->GetResizeMin().value();

    if (t > max_t)
      t = max_t;
    else if (t < min_t)
      t = min_t;

    Time delta = t - item->GetTime();
    item->SetTime(t);
    item->SetDuration(item->GetDuration() - delta);
    QRect r = item->GetRect();
    r.setLeft(PosForTime(t, /*scroll*/ false));
    item->SetRect(r);
  }
  else
  {
    Time min_t = item->GetTime() + snap_;

    if (t < min_t)
      t = min_t;
    else if (item->GetResizeMax().has_value() && t > item->GetResizeMax().value())
      t = item->GetResizeMax().value();

    item->SetDuration(t - item->GetTime());
    QRect r = item->GetRect();
    r.setRight(PosForTime(t, /*scroll*/ false));
    item->SetRect(r);
  }
}

void TimelineView::HandleMouseResize(QMouseEvent* event, bool left)
{
  setCursor(Qt::SizeHorCursor);

  if (event->type() != QEvent::MouseMove)
    return;

  EditEventItem* edit_item = mouse_.edits.GetGrabbedEvent();
  if (!edit_item)
    return;

  Time t = TimeForPos(event->pos().x(), /*scroll*/ true, /*snap*/ true);
  ResizeItem(edit_item->edit, t, left);

  Time delta;
  if (left)
    delta = edit_item->edit->GetTime() - edit_item->item->GetTime();
  else
    delta = edit_item->edit->GetDuration() - edit_item->item->GetDuration();

  for (EditEventItemList::iterator i = mouse_.edits.event_list.begin(); i != mouse_.edits.event_list.end(); ++i)
  {
    EditEventItem& other_item = *i;
    if (&other_item == edit_item)
      continue;

    if (left)
      ResizeItem(other_item.edit, other_item.item->GetTime() + delta, left);
    else
      ResizeItem(other_item.edit, other_item.item->GetTime() + other_item.item->GetDuration() + delta, left);
  }

  mouse_.edits.dirty = true;
  ScaleKeyframesForEventResize();
  UpdateInspectorData();
}

void TimelineView::HandleMouseGrabbed(QMouseEvent* event)
{
  if (mouse_.edits.grabbed->playhead)
  {
    HandleMouseTranslate(event);
  }
  else
  {
    BEGIN_SWITCH_ENUM_ERROR_CHECK;

    switch (mouse_.edits.grabbed->cursor.type)
    {
      case TimelineItem::CursorType::kDefault: HandleMouseTranslate(event); break;

      case TimelineItem::CursorType::kLeftResize:
      case TimelineItem::CursorType::kRightResize: HandleMouseResize(event, mouse_.edits.grabbed->cursor.type == TimelineItem::CursorType::kLeftResize); break;
    }

    END_SWITCH_ENUM_ERROR_CHECK;
  }
}

void TimelineView::HandleMouseTranslate(QMouseEvent* event)
{
  if (mouse_.edits.grabbed->playhead)
    HandleMousePlayheadTranslate(event);
  else if (mouse_.edits.GetGrabbedKeyframe())
    HandleMouseKeyframeTranslate(event);
  else if (mouse_.edits.GetGrabbedEvent())
    HandleMouseEventTranslate(event);
  else if (mouse_.edits.GetGrabbedBookmark())
    HandleMouseBookmarkTranslate(event);
}

void TimelineView::HandleMousePlayheadTranslate(QMouseEvent* event)
{
  setCursor(Qt::ClosedHandCursor);

  if (event->type() != QEvent::MouseMove)
    return;

  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  int x = event->pos().x() - mouse_.edits.grabbed->cursor.offset.x();
  Time t = std::max(Time(0), TimeForPos(x, /*scroll*/ true, /*snap*/ true));

  Cmd cmd(engine->GetKey());
  EngineObject::WritePlayhead(t, cmd.json());
  FLOWDB.Submit(cmd);
}

void TimelineView::HandleMouseEventTranslate(QMouseEvent* event)
{
  setCursor(Qt::ClosedHandCursor);

  if (event->type() != QEvent::MouseMove)
    return;

  EditEventItem* edit_item = mouse_.edits.GetGrabbedEvent();
  if (!edit_item)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  std::optional<size_t> old_track_index = seq->GetTracks().IndexForKey(ObjectKey(ObjectType::kTrack, edit_item->item->GetTrackId()));
  if (!old_track_index.has_value())
    return;

  mouse_.edits.InitBounds();
  if (!mouse_.edits.bounds.has_value() || !mouse_.edits.bounds->valid)
    return;

  // determine vertical movements (moving the event to a different track, or does it remain in the same track?)
  int new_track_index = 0;
  std::shared_ptr<TrackItem> edit_track = TrackItemForPos(event->pos().y());
  if (edit_track)
  {
    std::optional<size_t> track_index = seq->GetTracks().IndexForKey(ObjectKey(ObjectType::kTrack, edit_track->GetId()));
    if (!track_index.has_value())
      return;

    new_track_index = static_cast<int>(track_index.value());
  }
  else
  {
    int tracks_bottom = tracks_.empty() ? time_rect_.bottom() : tracks_.rbegin()->second->GetRect().bottom();
    int dist = event->pos().y() - tracks_bottom;
    new_track_index = static_cast<int>(tracks_.size()) + dist / track_height_;
  }

  int track_delta = new_track_index - static_cast<int>(old_track_index.value());
  track_delta = std::clamp(track_delta, mouse_.edits.bounds->min_track_delta, mouse_.edits.bounds->max_track_delta);

  // determine horizontal movement
  int x = event->pos().x() - mouse_.edits.grabbed->cursor.offset.x();
  Time time_delta = std::max(Time(0), TimeForPos(x, /*scroll*/ true, /*snap*/ true)) - edit_item->item->GetTime();
  time_delta = std::max(time_delta, mouse_.edits.bounds->min_time_delta);

  for (EditEventItemList::iterator i = mouse_.edits.event_list.begin(); i != mouse_.edits.event_list.end(); ++i)
  {
    EditEventItem& edit = *i;

    old_track_index = seq->GetTracks().IndexForKey(ObjectKey(ObjectType::kTrack, edit.item->GetTrackId()));
    if (!old_track_index.has_value())
      continue;

    int track_index = static_cast<int>(old_track_index.value()) + track_delta;
    if (track_index < 0)
      continue;

    TrackObject::Event edit_event;
    edit_event.duration = edit.item->GetDuration();

    Time t = edit.item->GetTime() + time_delta;
    QRect r = edit.item->GetRect();

    std::optional<ObjectKey> new_track_key = seq->GetTracks().KeyForIndex(static_cast<size_t>(track_index));
    if (new_track_key.has_value())
    {
      std::shared_ptr<TrackItem> new_track_item = TrackItemForId(new_track_key->GetId());
      if (!new_track_item)
        continue;

      if (!TrackObject::CanInsertEvent(t, edit_event, mouse_.edits.GetEditTrack(new_track_key->GetId())))
        continue;

      r.moveTo(r.x(), new_track_item->GetRect().y());
      edit.edit->SetTrackId(new_track_key->GetId());
      edit.edit->SetEditTrackIndex(std::nullopt);
    }
    else
    {
      int new_track_offset = track_index - static_cast<int>(tracks_.size());
      if (new_track_offset < 0)
        continue;

      int tracks_bottom = tracks_.empty() ? time_rect_.bottom() : tracks_.rbegin()->second->GetRect().bottom();
      int y = tracks_bottom + 1 + new_track_offset * track_height_;
      r.moveTo(r.x(), y);
      edit.edit->SetTrackId(QUuid());
      edit.edit->SetEditTrackIndex(static_cast<size_t>(track_index));
    }

    r.setLeft(PosForTime(t, /*scroll*/ false));
    r.setRight(PosForTime(t + edit_event.duration, /*scroll*/ false));
    edit.edit->SetRect(r);
    edit.edit->SetTime(t);
    edit.edit->SetDuration(edit_event.duration);
  }

  mouse_.edits.dirty = true;
  ScaleKeyframesForEventResize();
  UpdateInspectorData();
}

void TimelineView::TranslateKeyframeItem(EditKeyframeItem& edit_keyframe, Time t, bool delta)
{
  // find the corresponding event item
  EditEventItem* edit_event = mouse_.edits.EditEventItemForId(edit_keyframe.edit->GetEventId());
  if (!edit_event)
    return;

  if (delta)
    t += edit_event->item->GetTime() + edit_keyframe.item->GetTime();

  Time min_t = Time(0);
  if (edit_event->item->GetResizeMin().has_value() && t < edit_event->item->GetResizeMin().value())
    min_t = edit_event->item->GetResizeMin().value();

  if (t < min_t)
    t = min_t;
  else if (edit_event->item->GetResizeMax().has_value() && t > edit_event->item->GetResizeMax().value())
    t = edit_event->item->GetResizeMax().value();

  int x = PosForTime(t, /*scroll*/ false) - PosForTime(edit_event->edit->GetTime(), /*scroll*/ false);

  edit_keyframe.edit->SetTime(t - edit_event->edit->GetTime());
  QRect r = edit_keyframe.edit->GetRect();
  int half_w = qRound(r.width() / 2.0);
  r.moveTo(x - half_w, r.y());
  edit_keyframe.edit->SetRect(r);
}

void TimelineView::HandleMouseKeyframeTranslate(QMouseEvent* event)
{
  setCursor(Qt::ClosedHandCursor);

  if (event->type() != QEvent::MouseMove)
    return;

  EditKeyframeItem* edit_item = mouse_.edits.GetGrabbedKeyframe();
  if (!edit_item)
    return;

  int x = event->pos().x() - mouse_.edits.grabbed->cursor.offset.x();
  Time t = std::max(Time(0), TimeForPos(x, /*scroll*/ true, /*snap*/ true));
  TranslateKeyframeItem(*edit_item, t, /*delta*/ false);

  Time delta = edit_item->edit->GetTime() - edit_item->item->GetTime();

  for (EditKeyframeItemList::iterator i = mouse_.edits.keyframe_list.begin(); i != mouse_.edits.keyframe_list.end(); ++i)
  {
    EditKeyframeItem& other_item = *i;
    if (&other_item == edit_item)
      continue;

    TranslateKeyframeItem(other_item, delta, /*delta*/ true);
  }

  mouse_.edits.dirty = true;
  UpdateInspectorData();
}

void TimelineView::TranslateBookmarkItem(EditBookmarkItem& edit_bookmark, Time t, bool delta)
{
  if (delta)
    t += edit_bookmark.item->GetTime();

  int x = PosForTime(std::max(Time(0), t), /*scroll*/ false);

  edit_bookmark.edit->SetTime(t);
  QRect r = edit_bookmark.edit->GetRect();
  int half_w = qRound(r.width() / 2.0);
  r.moveTo(x - half_w, r.y());
  edit_bookmark.edit->SetRect(r);
}

void TimelineView::HandleMouseBookmarkTranslate(QMouseEvent* event)
{
  setCursor(Qt::ClosedHandCursor);

  if (event->type() != QEvent::MouseMove)
    return;

  EditBookmarkItem* edit_item = mouse_.edits.GetGrabbedBookmark();
  if (!edit_item)
    return;

  int x = event->pos().x() - mouse_.edits.grabbed->cursor.offset.x();
  Time t = std::max(Time(0), TimeForPos(x, /*scroll*/ true, /*snap*/ true));
  TranslateBookmarkItem(*edit_item, t, /*delta*/ false);

  Time delta = edit_item->edit->GetTime() - edit_item->item->GetTime();

  for (EditBookmarkItemList::iterator i = mouse_.edits.bookmark_list.begin(); i != mouse_.edits.bookmark_list.end(); ++i)
  {
    EditBookmarkItem& other_item = *i;
    if (&other_item == edit_item)
      continue;

    TranslateBookmarkItem(other_item, delta, /*delta*/ true);
  }
}

void TimelineView::FinishMouseEdits()
{
  if (mouse_.edits.GetGrabbedKeyframe())
    FinishMouseKeyframeEdits();
  else if (mouse_.edits.GetGrabbedEvent())
    FinishMouseEventEdits();
  else if (mouse_.edits.GetGrabbedBookmark())
    FinishMouseBookmarkEdits();
}

void TimelineView::FinishMouseEventEdits()
{
  EditTracks edit_tracks;
  NewTracks new_tracks;
  EditEvents edit_events;

  for (EditEventItemList::iterator item_iter = mouse_.edits.event_list.begin(); item_iter != mouse_.edits.event_list.end(); ++item_iter)
  {
    EditEventItem& edit_item = *item_iter;

    Time t0 = edit_item.edit->GetTime();
    Time t1 = edit_item.edit->GetTime() + edit_item.edit->GetDuration();
    if (t1 <= t0)
      continue;  // invalid duration

    // find/add edit track
    EditTracks::iterator edit_iter = edit_tracks.find(edit_item.item->GetTrackId());
    if (edit_iter == edit_tracks.end())
    {
      std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_item.item->GetTrackId());
      if (!track)
        continue;  // no such track

      edit_iter = edit_tracks.insert(std::make_pair(track->GetId(), track->GetEventList())).first;

      // remove selected events, so they can be re-added below
      for (EditEventItemList::iterator remove_iter = mouse_.edits.event_list.begin(); remove_iter != mouse_.edits.event_list.end(); ++remove_iter)
      {
        if (remove_iter->item->GetTrackId() == track->GetId())
          edit_iter->second.erase(remove_iter->item->GetTime());
      }
    }

    TrackObject::EventList& events = edit_iter->second;

    TrackObject::Event new_event;
    new_event.id = edit_item.item->GetId();
    new_event.duration = t1 - t0;

    if (edit_item.edit->GetEditTrackIndex().has_value())
    {
      // event moved to a new track
      NewTracks::iterator new_iter = new_tracks.find(edit_item.edit->GetEditTrackIndex().value());
      if (new_iter == new_tracks.end())
      {
        new_iter = new_tracks.insert(std::make_pair(edit_item.edit->GetEditTrackIndex().value(), TrackObject())).first;
        InitNewTrack(new_iter->second);
      }

      new_iter->second.InsertEvent(t0, new_event);
      edit_item.edit->SetTrackId(new_iter->second.GetId());
      edit_item.edit->SetEditTrackIndex(std::nullopt);
    }
    else if (edit_item.edit->GetTrackId() != edit_iter->first)
    {
      // event moved to a different track
      edit_iter = edit_tracks.find(edit_item.edit->GetTrackId());
      if (edit_iter == edit_tracks.end())
      {
        std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_item.edit->GetTrackId());
        if (!track)
          continue;

        edit_iter = edit_tracks.insert(std::make_pair(track->GetId(), track->GetEventList())).first;

        // remove selected events, so they can be re-added below
        for (EditEventItemList::iterator remove_iter = mouse_.edits.event_list.begin(); remove_iter != mouse_.edits.event_list.end(); ++remove_iter)
        {
          if (remove_iter->item->GetTrackId() == track->GetId())
            edit_iter->second.erase(remove_iter->item->GetTime());
        }
      }

      TrackObject::InsertEvent(t0, new_event, edit_iter->second);
    }
    else
      TrackObject::InsertEvent(t0, new_event, events);

    // scale keyframes if event duration changed
    Time prev_duration = edit_item.item->GetDuration();
    if (new_event.duration == prev_duration)
      continue;

    std::shared_ptr<const EventObject> event_obj = FLOWDB.FindEvent(new_event.id);
    if (!event_obj)
      return;  // no such event, edit failed

    EventObject::AnimationList new_animations;
    const EventObject::AnimationList& animations = event_obj->GetAnimations();
    new_animations.reserve(animations.size());
    for (EventObject::AnimationList::const_iterator anim_iter = animations.begin(); anim_iter != animations.end(); ++anim_iter)
    {
      const Animation& animation = *anim_iter;
      Animation::KeyframeList new_keyframes;
      const Animation::KeyframeList& keyframes = animation.GetKeyframes();
      for (Animation::KeyframeList::const_iterator keyframe_iter = keyframes.begin(); keyframe_iter != keyframes.end(); ++keyframe_iter)
      {
        Time t = keyframe_iter->first;
        const Keyframe& keyframe = keyframe_iter->second;

        float percent = 0;
        if (prev_duration.GetMs() > 0)
          percent = static_cast<float>(t.GetMs() / prev_duration.GetMs());

        t = Time::Rounded(new_event.duration.GetMs() * percent);

        new_keyframes[t] = keyframe;
      }

      Animation new_animation(animation);
      new_animation.SetKeyframes(new_keyframes);
      new_animations.push_back(new_animation);
    }

    EventObject new_event_obj;
    new_event_obj.SetId(new_event.id);
    new_event_obj.SetAnimations(new_animations);
    edit_events.push_back(new_event_obj);
  }

  CmdGroup group;

  // edit existing tracks
  for (EditTracks::const_iterator i = edit_tracks.begin(); i != edit_tracks.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->first));
    TrackObject::WriteEventList(i->second, cmd.json());
    group.Add(cmd);
  }

  // add new tracks
  if (!new_tracks.empty())
  {
    std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
    if (seq)
    {
      ObjectKeyList tracks = seq->GetTracks();

      for (NewTracks::const_iterator i = new_tracks.begin(); i != new_tracks.end(); ++i)
      {
        // add new track
        group.Add(Cmd(i->second));

        // add track to sequence
        tracks.Add(i->second.GetKey());
      }

      Cmd cmd(seq->GetKey());
      SequenceObject::WriteTracks(tracks, cmd.json());
      group.Add(cmd);
    }
  }

  // edit keyframes
  for (EditEvents::const_iterator i = edit_events.begin(); i != edit_events.end(); ++i)
  {
    const EventObject& event = *i;
    Cmd cmd(event.GetKey());
    EventObject::WriteAnimations(event.GetAnimations(), cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (mouse_.edits.event_list.size() > 1)
    group.SetText(tr("Edit %1 Events").arg(mouse_.edits.event_list.size()));
  else
    group.SetText(tr("Edit Event"));

  FLOWDB.Submit(group, /*flush*/ true);
}

void TimelineView::FinishMouseKeyframeEdits()
{
  CmdGroup group;
  EditTracks edit_tracks;

  for (EditEventItemList::iterator item_iter = mouse_.edits.event_list.begin(); item_iter != mouse_.edits.event_list.end(); ++item_iter)
  {
    EditEventItem& edit_item = *item_iter;

    std::shared_ptr<const TrackObject> track_obj = FLOWDB.FindTrack(edit_item.item->GetTrackId());
    if (!track_obj)
      continue;  // no such track to edit

    Time event_time = edit_item.item->GetTime();
    const TrackObject::Event* track_event = track_obj->GetEvent(event_time);
    if (!track_event)
      continue;  // no such track event to edit

    std::shared_ptr<const EventObject> event_obj = FLOWDB.FindEvent(edit_item.item->GetId());
    if (!event_obj)
      continue;  // no such event to edit

    EventObject::AnimationList animations;

    const AnimationItems& animation_items = edit_item.edit->GetAnimations();
    animations.reserve(animation_items.size());

    for (AnimationItems::const_iterator anim_iter = animation_items.begin(); anim_iter != animation_items.end(); ++anim_iter)
    {
      const std::shared_ptr<AnimationItem>& animation_item = anim_iter->second;

      const Animation* animation = event_obj->FindAnimation(animation_item->GetId());
      if (!animation)
        continue;  // no such animation to edit

      Animation new_animation = *animation;
      new_animation.SetKeyframes(Animation::KeyframeList());

      const KeyframeItems& keyframe_items = animation_item->GetKeyframes();
      for (KeyframeItems::const_iterator keyframe_iter = keyframe_items.begin(); keyframe_iter != keyframe_items.end(); ++keyframe_iter)
      {
        const std::shared_ptr<KeyframeItem>& keyframe_item = keyframe_iter->second;

        Animation::FindResultConst result = animation->FindKeyframeConst(keyframe_item->GetId());
        if (!result.keyframe)
          continue;  // no such keyframe to edit

        new_animation.InsertKeyframe(keyframe_item->GetTime(), *result.keyframe);
      }

      animations.push_back(new_animation);
    }

    std::optional<TimeRange> range = EventObject::GetTimeRange(animations);
    if (range.has_value())
    {
      Time new_event_time = event_time;
      Time new_duration = track_event->duration;

      if (range->begin < Time(0))
      {
        EventObject::MoveAnimations(-range->begin, animations);
        new_event_time = std::max(Time(0), new_event_time + range->begin);
        new_duration -= range->begin;
        range->end -= range->begin;
      }

      new_duration = std::max(snap_, std::max(new_duration, range->end));

      if (event_time != new_event_time || track_event->duration != new_duration)
      {
        TrackObject::EventList new_event_list;
        EditTracks::iterator edit_tracks_iter = edit_tracks.find(track_obj->GetId());
        if (edit_tracks_iter == edit_tracks.end())
          new_event_list = track_obj->GetEventList();
        else
          new_event_list = edit_tracks_iter->second;

        if (!TrackObject::RemoveEvent(event_obj->GetId(), new_event_list))
          continue;  // failed to edit this event

        TrackObject::Event new_event = *track_event;
        new_event.duration = new_duration;
        if (!TrackObject::InsertEvent(new_event_time, new_event, new_event_list))
          continue;  // failed to edit this event

        edit_tracks[track_obj->GetId()] = new_event_list;
      }
    }

    // edit the keyframes
    Cmd cmd(event_obj->GetKey());
    EventObject::WriteAnimations(animations, cmd.json());
    group.Add(cmd);
  }

  // edit any track events that expanded
  for (EditTracks::const_iterator i = edit_tracks.begin(); i != edit_tracks.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->first));
    TrackObject::WriteEventList(i->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  group.SetText(tr("Move Keyframe"));
  FLOWDB.Submit(group, /*flush*/ true);
}

void TimelineView::FinishMouseBookmarkEdits()
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;  // no such sequence to edit

  bool changed = false;
  SequenceObject::BookmarkList bookmarks = seq->GetBookmarks();
  for (EditBookmarkItemList::iterator item_iter = mouse_.edits.bookmark_list.begin(); item_iter != mouse_.edits.bookmark_list.end(); ++item_iter)
  {
    EditBookmarkItem& edit_item = *item_iter;

    if (SequenceObject::MoveBookmark(edit_item.edit->GetId(), edit_item.edit->GetTime(), bookmarks))
      changed = true;
  }

  if (!changed)
    return;

  Cmd cmd(seq->GetKey());
  SequenceObject::WriteBookmarks(bookmarks, cmd.json());

  CmdGroup group(cmd);
  group.SetText(tr("Move Bookmark"));
  FLOWDB.Submit(group, /*flush*/ true);
}

void TimelineView::UpdateAutoScroll()
{
  std::optional<QPoint> pos;

  if (drag_.has_value())
    pos = drag_.value();
  else if (mouse_.drag_rect.active || mouse_.edits.grabbed.has_value())
    pos = mouse_.pos;

  auto_scroll_.direction = QPoint(0, 0);

  if (pos.has_value())
  {
    const int kMargin = track_height_;

    QRect r = view_rect_;
    r.setTop(time_rect_.bottom() + 1);
    r.adjust(kMargin, kMargin, -kMargin, -kMargin);

    if (h_scroll_->isEnabled())
    {
      if (pos->x() <= r.left())
        auto_scroll_.direction.setX(-1);
      else if (pos->x() >= r.right())
        auto_scroll_.direction.setX(1);
    }

    if (v_scroll_->isEnabled())
    {
      if (pos->y() > time_rect_.bottom() && pos->y() <= r.top())
        auto_scroll_.direction.setY(-1);
      else if (pos->y() >= r.bottom())
        auto_scroll_.direction.setY(1);
    }
  }

  if (auto_scroll_.direction.x() == 0 && auto_scroll_.direction.y() == 0)
  {
    auto_scroll_.timer->stop();
    auto_scroll_.active = false;
    return;  // stop auto scroll
  }

  if (auto_scroll_.timer->isActive())
  {
    if (auto_scroll_.active)
    {
      // update auto scroll
      const qreal kSpeed = 0.5;
      qint64 elapsed = auto_scroll_.elapsed_timer.restart();
      auto_scroll_.delta += auto_scroll_.direction * (kSpeed * elapsed);

      QPoint pixels(static_cast<int>(auto_scroll_.delta.x()), static_cast<int>(auto_scroll_.delta.y()));
      auto_scroll_.delta -= pixels;

      h_scroll_->setValue(h_scroll_->value() + pixels.x());
      v_scroll_->setValue(v_scroll_->value() + pixels.y());

      QMouseEvent event(QEvent::MouseMove, mouse_.pos, /*globalPos*/ QPointF(), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);

      if (mouse_.edits.grabbed.has_value())
        HandleMouseGrabbed(&event);
      else
        HandleMouseMove(&event);
    }
    else if (auto_scroll_.elapsed_timer.elapsed() >= 100)  // small delay before auto scroll activates, mainly for draggin new items into the timeline
      auto_scroll_.active = true;
  }
  else
  {
    // start auto scroll
    auto_scroll_.elapsed_timer.start();
    auto_scroll_.delta = QPointF(0, 0);
    auto_scroll_.timer->start(10);
  }
}

void TimelineView::onAudioImagerFinished(const QImage& image, const QAudioFormat& /*format*/, double seconds)
{
  if (audio_.generating)
  {
    audio_.generating = false;
    audio_.img = image;
    audio_.img.detach();
    audio_.seconds = seconds;
    update();
  }

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (!runtime)
    return;

  Cmd cmd(runtime->GetKey());
  RuntimeObject::WriteStatus(BusyStatus::kNone, cmd.json());
  FLOWDB.Submit(cmd);
}

void TimelineView::leaveEvent(QEvent* /*event*/)
{
  mouse_.over = false;
  update();
}

void TimelineView::keyPressEvent(QKeyEvent* event)
{
  switch (event->key())
  {
    case Qt::Key_Delete:
#if defined(Q_OS_MAC)
    case Qt::Key_Backspace:
#endif
      DeleteSelected();
      event->accept();
      break;

    default: event->ignore(); break;
  }
}

void TimelineView::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  if (!dirty_.test(static_cast<size_t>(ObjectType::kSequence)))
  {
    if (keys.ContainsType(ObjectType::kSequence) || keys.ContainsType(ObjectType::kTrack) || keys.ContainsType(ObjectType::kEvent) || keys.ContainsType(ObjectType::kSelection))
    {
      dirty_.set(static_cast<size_t>(ObjectType::kSequence));
    }
    else
    {
      for (ObjectKeyList::TypeLookup::const_iterator type_iter = keys.typeLookup().begin(); type_iter != keys.typeLookup().end(); ++type_iter)
      {
        if (IsTargetObject(type_iter->first))
        {
          dirty_.set(static_cast<size_t>(ObjectType::kSequence));
          break;
        }
      }
    }
  }

  if (keys.ContainsType(ObjectType::kSettings))
    dirty_.set(static_cast<size_t>(ObjectType::kSettings));

  if (keys.ContainsType(ObjectType::kEngine))
    dirty_.set(static_cast<size_t>(ObjectType::kEngine));

  if (keys.ContainsType(ObjectType::kAudio))
    dirty_.set(static_cast<size_t>(ObjectType::kAudio));

  if (isVisible())
    Refresh();
}

void TimelineView::Refresh()
{
  if (dirty_.test(static_cast<size_t>(ObjectType::kSequence)))
    RefreshSequence();

  if (dirty_.test(static_cast<size_t>(ObjectType::kSettings)))
    RefreshSettings();

  if (dirty_.test(static_cast<size_t>(ObjectType::kEngine)))
    RefreshEngine();

  if (dirty_.test(static_cast<size_t>(ObjectType::kAudio)))
    RefreshAudio();

  dirty_.reset();
}

void TimelineView::RefreshSequence()
{
  // store & clear selection
  EditEventItemList event_selection = mouse_.edits.event_list;
  EditKeyframeItemList keyframe_selection = mouse_.edits.keyframe_list;
  EditBookmarkItemList bookmark_selection = mouse_.edits.bookmark_list;
  mouse_.edits.Clear();

  // move existing items to pools
  pools_.tracks.reserve(tracks_.size());
  pools_.tracks.clear();
  for (TrackItems::iterator i = tracks_.begin(); i != tracks_.end(); ++i)
    pools_.tracks.push_back(i->second);
  tracks_.clear();

  scroll_content_.setWidth(0);
  int y = time_rect_.bottom() + 1;
  sequence_end_x_ = 0;
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (seq)
  {
    // rebuild tracks, sorted by position
    size_t pool_index = 0;
    const ObjectKeyList::Values& obj_list = seq->GetTracks().values();
    for (ObjectKeyList::Values::const_iterator obj_iter = obj_list.begin(); obj_iter != obj_list.end(); ++obj_iter)
    {
      const ObjectKey& key = *obj_iter;
      if (key.GetType() != ObjectType::kTrack)
        continue;

      std::shared_ptr<const TrackObject> obj = FLOWDB.FindTrack(key.GetId());
      if (!obj)
        continue;

      std::shared_ptr<TrackItem> item;
      if (pool_index < pools_.tracks.size())
        item = pools_.tracks[pool_index++];
      else
        item = std::make_shared<TrackItem>();

      tracks_[y] = item;

      item->SetId(obj->GetId());
      item->SetRect(QRect(view_rect_.x(), y, view_rect_.width(), track_height_));
      item->RefreshEvents(*this, *obj, pools_);
      y = item->GetRect().bottom() + 1;

      scroll_content_.setWidth(std::max(scroll_content_.width(), item->GetEventListWidth()));
    }

    sequence_end_x_ = PosForTime(seq->GetDuration(), /*scroll*/ false);
    scroll_content_.setWidth(std::max(scroll_content_.width(), sequence_end_x_));
  }

  RefreshBookmarks();

  // clear pool
  pools_.tracks.clear();

  // restore selection
  SetSelection(event_selection, keyframe_selection, bookmark_selection);

  // update scroll content size
  scroll_content_.rwidth() += track_height_;     // extra room for event insertion at end
  scroll_content_.setHeight(y + track_height_);  // extra room for track insertion at end
  UpdateScrollBars();

  update();

  emit tracksChanged();

  UpdateInspectorData();
}

void TimelineView::RefreshBookmarks()
{
  pools_.bookmarks.reserve(bookmarks_.size());
  pools_.bookmarks.clear();
  for (BookmarkItems::iterator i = bookmarks_.begin(); i != bookmarks_.end(); ++i)
    pools_.bookmarks.push_back(i->second);
  bookmarks_.clear();

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (seq)
  {
    // rebuild bookmarks, sorted by position
    int half_w = 8;
    int w = half_w * 2;
    size_t pool_index = 0;
    const SequenceObject::BookmarkList& bookmarks = seq->GetBookmarks();
    for (SequenceObject::BookmarkList::const_iterator bookmark_iter = bookmarks.begin(); bookmark_iter != bookmarks.end(); ++bookmark_iter)
    {
      Time t = bookmark_iter->first;
      const Bookmark& bookmark = bookmark_iter->second;

      std::shared_ptr<BookmarkItem> item;
      if (pool_index < pools_.bookmarks.size())
        item = pools_.bookmarks[pool_index++];
      else
        item = std::make_shared<BookmarkItem>();

      int x = PosForTime(t, /*scroll*/ false);
      x -= half_w;
      bookmarks_[x] = item;

      item->SetId(bookmark.GetId());
      item->SetTime(t);
      item->SetRect(QRect(x, bookmark_rect_.y(), w, bookmark_rect_.height() - 2));
      item->SetIcon(bookmark.GetPause() ? IconType::kBookmarkPause : IconType::kBookmark);
      item->SetFlags(0);
    }
  }

  pools_.bookmarks.clear();
}

void TimelineView::UpdateInspectorData()
{
  if (!mouse_.edits.dirty)
    return;

  InspectorData inspector_data;
  mouse_.edits.ToInspectorData(inspector_data);

  if (inspector_data_ != inspector_data)
  {
    inspector_data_ = inspector_data;
    emit inspectorDataChanged(inspector_data_);
  }

  mouse_.edits.dirty = false;
}

void TimelineView::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  SetTimeFormat(settings->GetTimeFormat());
  SetTimeScale(settings->GetTimelineScale());
  snap_ = settings->GetSnapOn() ? std::max(Time(1), settings->GetSnap()) : Time(1);

  if (audio_.t != settings->GetAudioTime())
  {
    audio_.t = settings->GetAudioTime();
    update();
  }
}

void TimelineView::RefreshEngine()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  if (playhead_.t != engine->GetPlayhead())
  {
    playhead_.t = engine->GetPlayhead();

    // keep playhead visible
    if (h_scroll_->isEnabled() && !mouse_.edits.grabbed.has_value())
      h_scroll_->setValue(PosForTime(playhead_.t, /*scroll*/ false) - view_rect_.center().x());

    update();
  }

  float time_scale_for_fps = engine->GetTimeScaleForFPS();
  if (!qFuzzyCompare(audio_.time_scale_for_fps, time_scale_for_fps))
  {
    audio_.time_scale_for_fps = time_scale_for_fps;
    update();
  }
}

void TimelineView::RefreshAudio()
{
  audio_.dirty = true;
  update();
}

void TimelineView::SetSelection(const EditEventItemList& event_selection, const EditKeyframeItemList& keyframe_selection, const EditBookmarkItemList& bookmark_selection)
{
  mouse_.edits.Clear();

  if (!keyframe_selection.empty())
  {
    TimelineItem::ItemCursor item_cursor;
    for (EditKeyframeItemList::const_iterator sel_iter = keyframe_selection.begin(); sel_iter != keyframe_selection.end(); ++sel_iter)
    {
      const std::shared_ptr<KeyframeItem>& sel_item = sel_iter->edit;

      std::shared_ptr<TrackItem> track = TrackItemForId(sel_item->GetTrackId());
      if (!track)
        continue;

      item_cursor.event = track->EventItemForId(sel_item->GetEventId());
      if (!item_cursor.event)
        continue;

      std::shared_ptr<AnimationItem> animation = item_cursor.event->AnimationItemForId(sel_item->GetAnimationId());
      if (!animation)
        continue;

      item_cursor.keyframe = animation->KeyframeItemForId(sel_item->GetId());
      if (!item_cursor.keyframe)
        continue;

      mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
    }
  }
  else if (!event_selection.empty())
  {
    TimelineItem::ItemCursor item_cursor;
    for (EditEventItemList::const_iterator sel_iter = event_selection.begin(); sel_iter != event_selection.end(); ++sel_iter)
    {
      const std::shared_ptr<EventItem>& sel_item = sel_iter->edit;

      std::shared_ptr<TrackItem> track = TrackItemForId(sel_item->GetTrackId());
      if (!track)
        continue;

      item_cursor.event = track->EventItemForId(sel_item->GetId());
      if (!item_cursor.event)
        continue;

      mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
    }
  }
  else if (!bookmark_selection.empty())
  {
    TimelineItem::ItemCursor item_cursor;
    for (EditBookmarkItemList::const_iterator sel_iter = bookmark_selection.begin(); sel_iter != bookmark_selection.end(); ++sel_iter)
    {
      const std::shared_ptr<BookmarkItem>& sel_item = sel_iter->edit;

      item_cursor.bookmark = BookmarkItemForId(sel_item->GetId());
      if (!item_cursor.bookmark)
        continue;

      mouse_.edits.Select(item_cursor, Qt::ShiftModifier);
    }
  }

  mouse_.edits.grabbed.reset();
}

void TimelineView::DeleteSelected()
{
  switch (mouse_.edits.GetEditMode())
  {
    case EditMode::kEvents: DeleteSelectedEvents(); break;
    case EditMode::kKeyframes: DeleteSelectedKeyframes(); break;
    case EditMode::kBookmarks: DeleteSelectedBookmarks(); break;
    default: break;
  }
}

void TimelineView::DeleteSelectedEvents()
{
  IdSet remove;

  EditTracks edit_tracks;
  for (EditEventItemList::const_iterator sel_iter = mouse_.edits.event_list.begin(); sel_iter != mouse_.edits.event_list.end(); ++sel_iter)
  {
    const EditEventItem& edit_item = *sel_iter;

    // have we edited this track yet?
    EditTracks::iterator edit_iter = edit_tracks.find(edit_item.item->GetTrackId());
    if (edit_iter == edit_tracks.end())
    {
      std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(edit_item.item->GetTrackId());
      if (!track)
        continue;  // no such track

      TrackObject::EventList events = track->GetEventList();
      if (!TrackObject::RemoveEvent(edit_item.item->GetId(), events))
        continue;  // could not remove the event

      edit_tracks.insert(std::make_pair(edit_item.item->GetTrackId(), events));
    }
    else
      TrackObject::RemoveEvent(edit_item.item->GetId(), edit_iter->second);

    remove.insert(edit_item.item->GetId());
  }

  CmdGroup group;

  // remove events from tracks
  for (EditTracks::const_iterator edit_iter = edit_tracks.begin(); edit_iter != edit_tracks.end(); ++edit_iter)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, edit_iter->first));
    TrackObject::WriteEventList(edit_iter->second, cmd.json());
    group.Add(cmd);
  }

  // delete the events
  for (IdSet::const_iterator remove_iter = remove.begin(); remove_iter != remove.end(); ++remove_iter)
    group.Add(Cmd(ObjectKey(ObjectType::kEvent, *remove_iter)));

  if (group.empty())
    return;

  if (remove.size() > 1)
    group.SetText(tr("Delete %1 Events").arg(remove.size()));
  else
    group.SetText(tr("Delete Event"));

  FLOWDB.Submit(group);
}

void TimelineView::DeleteSelectedKeyframes()
{
  size_t count = 0;

  EditKeyframes edit_keyframes;
  for (EditKeyframeItemList::const_iterator sel_iter = mouse_.edits.keyframe_list.begin(); sel_iter != mouse_.edits.keyframe_list.end(); ++sel_iter)
  {
    const EditKeyframeItem& edit_item = *sel_iter;

    // have we edited this event yet?
    EditKeyframes::iterator edit_iter = edit_keyframes.find(edit_item.item->GetEventId());
    if (edit_iter == edit_keyframes.end())
    {
      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(edit_item.item->GetEventId());
      if (!event)
        continue;  // no such event

      EventObject::AnimationList animations = event->GetAnimations();
      if (!EventObject::RemoveKeyframe(edit_item.item->GetAnimationId(), edit_item.item->GetId(), animations))
        continue;  // could not remove the keyframe

      edit_keyframes.insert(std::make_pair(edit_item.item->GetEventId(), animations));
    }
    else
      EventObject::RemoveKeyframe(edit_item.item->GetAnimationId(), edit_item.item->GetId(), edit_iter->second);

    ++count;
  }

  CmdGroup group;
  for (EditKeyframes::const_iterator edit_iter = edit_keyframes.begin(); edit_iter != edit_keyframes.end(); ++edit_iter)
  {
    Cmd cmd(ObjectKey(ObjectType::kEvent, edit_iter->first));
    EventObject::WriteAnimations(edit_iter->second, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (count > 1)
    group.SetText(tr("Delete %1 Keyframes").arg(count));
  else
    group.SetText(tr("Delete Keyframe"));

  FLOWDB.Submit(group);
}

void TimelineView::DeleteSelectedBookmarks()
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;  // no such sequence to edit

  size_t count = 0;
  SequenceObject::BookmarkList bookmarks = seq->GetBookmarks();
  for (EditBookmarkItemList::iterator item_iter = mouse_.edits.bookmark_list.begin(); item_iter != mouse_.edits.bookmark_list.end(); ++item_iter)
  {
    EditBookmarkItem& edit_item = *item_iter;

    if (SequenceObject::RemoveBookmark(edit_item.edit->GetId(), bookmarks))
      ++count;
  }

  if (count == 0)
    return;

  Cmd cmd(seq->GetKey());
  SequenceObject::WriteBookmarks(bookmarks, cmd.json());

  CmdGroup group(cmd);

  if (count > 1)
    group.SetText(tr("Delete %1 Bookmarks").arg(count));
  else
    group.SetText(tr("Delete Bookmark"));

  FLOWDB.Submit(group, /*flush*/ true);
}

Time TimelineView::TimeForPos(int x, bool scroll /*= true*/, bool snap /*= false*/) const
{
  if (scroll)
    x += h_scroll_->value();
  double ms = x / (time_scale_ / 4.0);
  if (snap)
    return Snap(Time(ms), snap_);
  return Time::Rounded(ms);
}

int TimelineView::PosForTime(const Time& t, bool scroll /*= true*/) const
{
  int x = static_cast<int>(qRound64(t.GetMs() * time_scale_ / 4.0));
  if (scroll)
    x -= h_scroll_->value();
  return x;
}

std::shared_ptr<TrackItem> TimelineView::TrackItemForId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (TrackItems::const_iterator i = tracks_.begin(); i != tracks_.end(); ++i)
  {
    if (i->second->GetId() == id)
      return i->second;
  }

  return nullptr;
}

std::shared_ptr<BookmarkItem> TimelineView::BookmarkItemForId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (BookmarkItems::const_iterator i = bookmarks_.begin(); i != bookmarks_.end(); ++i)
  {
    if (i->second->GetId() == id)
      return i->second;
  }

  return nullptr;
}

std::shared_ptr<BookmarkItem> TimelineView::BookmarkItemForPos(const QPoint& pos)
{
  if (bookmarks_.empty())
    return nullptr;

  QRect r = bookmarks_.begin()->second->GetRect();
  if (pos.y() < r.y() || pos.y() > r.bottom())
    return nullptr;

  int x = pos.x() + h_scroll_->value();

  std::shared_ptr<BookmarkItem> item;
  BookmarkItems::const_iterator i = bookmarks_.upper_bound(x);
  if (i == bookmarks_.end())
    item = bookmarks_.rbegin()->second;
  else if (i != bookmarks_.begin())
    item = (--i)->second;

  if (item && (x < item->GetRect().left() || x > item->GetRect().right()))
    return nullptr;

  return item;
}

std::shared_ptr<TrackItem> TimelineView::TrackItemForPos(int y)
{
  if (tracks_.empty())
    return nullptr;

  y += v_scroll_->value();
  std::shared_ptr<TrackItem> item;
  TrackItems::const_iterator i = tracks_.upper_bound(y);
  if (i == tracks_.end())
    item = tracks_.rbegin()->second;
  else if (i != tracks_.begin())
    item = (--i)->second;

  if (item && (y < item->GetRect().top() || y > item->GetRect().bottom()))
    return nullptr;

  return item;
}

std::shared_ptr<EventItem> TimelineView::EventItemForKeyframeItem(const std::shared_ptr<KeyframeItem>& keyframe)
{
  if (!keyframe)
    return nullptr;

  std::shared_ptr<TrackItem> track = TrackItemForId(keyframe->GetTrackId());
  if (!track)
    return nullptr;

  return track->EventItemForId(keyframe->GetEventId());
}

TimelineItem::ItemCursor TimelineView::CursorForPos(const QPoint& pos)
{
  if (playhead_.rect.contains(pos))
  {
    TimelineItem::ItemCursor item_cursor;
    item_cursor.playhead = true;
    item_cursor.cursor.offset = pos - playhead_.rect.center();
    return item_cursor;
  }

  std::shared_ptr<BookmarkItem> bookmark = BookmarkItemForPos(pos);
  if (bookmark)
  {
    TimelineItem::ItemCursor item_cursor;
    item_cursor.bookmark = bookmark;
    item_cursor.cursor.offset = pos + QPoint(h_scroll_->value(), v_scroll_->value()) - bookmark->GetRect().center();
    return item_cursor;
  }

  std::shared_ptr<TrackItem> track = TrackItemForPos(pos.y());
  if (!track)
    return TimelineItem::ItemCursor();

  return track->CursorForPos(pos + QPoint(h_scroll_->value(), v_scroll_->value()));
}

void TimelineView::ItemsForRect(const QRect& r, TimelineItem::RectQuery& query)
{
  query.events.clear();
  query.keyframes.clear();
  query.bookmarks.clear();

  if (r.isEmpty())
    return;

  if (query.mode != EditMode::kBookmarks && !tracks_.empty())
  {
    TrackItems::const_iterator i = tracks_.upper_bound(r.top());
    if (i == tracks_.end())
    {
      const std::shared_ptr<TrackItem>& track = tracks_.rbegin()->second;
      if (r.top() <= track->GetRect().bottom() && r.bottom() >= track->GetRect().top())
        track->AddItemsForRect(r, query);
    }
    else
    {
      if (i != tracks_.begin())
        --i;

      for (; i != tracks_.end(); ++i)
      {
        const std::shared_ptr<TrackItem>& track = i->second;
        if (r.top() > track->GetRect().bottom())
          continue;  // track is above the rect

        if (r.bottom() < track->GetRect().top())
          break;  // remaining tracks are below the rect

        track->AddItemsForRect(r, query);
      }
    }
  }

  AddBookmarksForRect(r.translated(QPoint(-h_scroll_->value(), -v_scroll_->value())), query);
}

void TimelineView::AddBookmarksForRect(const QRect& r, TimelineItem::RectQuery& query)
{
  if (query.mode != EditMode::kNone && query.mode != EditMode::kBookmarks)
    return;

  QRect r_offset = r.translated(QPoint(h_scroll_->value(), 0));
  for (BookmarkItems::const_iterator i = bookmarks_.lower_bound(r_offset.left()); i != bookmarks_.end(); ++i)
  {
    const std::shared_ptr<BookmarkItem>& bookmark = i->second;
    if (r_offset.right() < bookmark->GetRect().left())
      break;  // remaining bookmarks are right of the rect

    if (r_offset.right() < bookmark->GetRect().right() || r_offset.top() > bookmark->GetRect().top() || r_offset.bottom() < bookmark->GetRect().bottom())
      continue;  // not fully contained

    if (query.bookmark_ignore_list.find(bookmark) != query.bookmark_ignore_list.end())
      continue;  // ignore this keyframe

    query.bookmarks.insert(bookmark);
    query.mode = EditMode::kBookmarks;
  }
}

void TimelineView::InitNewTrack(TrackObject& track)
{
  track.SetName(tr("New Track"));
  track.SetColor(track.DefaultColor());
}

void TimelineView::UpdateScrollBars()
{
  // horizontal
  int extra = scroll_content_.width() - view_rect_.width();
  if (extra > 0)
  {
    h_scroll_->setRange(0, extra);
    h_scroll_->setEnabled(true);
  }
  else
  {
    h_scroll_->setEnabled(false);
    h_scroll_->setRange(0, 100);
    h_scroll_->setValue(0);
  }

  // vertical scroll
  extra = scroll_content_.height() - view_rect_.height();
  if (extra > 0)
  {
    v_scroll_->setRange(0, extra);
    v_scroll_->setEnabled(true);
  }
  else
  {
    v_scroll_->setEnabled(false);
    v_scroll_->setRange(0, 100);
    v_scroll_->setValue(0);
  }
}

void TimelineView::onInspectorDataEdited(const InspectorData& inspector_data)
{
  mouse_.edits.ApplyInspectorData(inspector_data);
}
}  // namespace flow
