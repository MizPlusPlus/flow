#include "flow_ui_track_view.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_track_object.h"
#include "flow_sequence_object.h"

#include "flow_leak_detector.h"

namespace flow
{
LineEditPopup::LineEditPopup(const QUuid& id, int layer, const QString& text, QWidget* parent /*= nullptr*/)
  : QWidget(parent, Qt::Popup | Qt::NoDropShadowWindowHint)
  , id_(id)
  , layer_(layer)
  , old_text_(text)
{
  setAttribute(Qt::WA_DeleteOnClose);

  QGridLayout* grid = new QGridLayout(this);
  grid->setSpacing(0);
  grid->setContentsMargins(0, 0, 0, 0);

  edit_ = new QLineEdit(this);
  edit_->setText(text);
  edit_->selectAll();
  connect(edit_, &QLineEdit::returnPressed, this, &LineEditPopup::onReturnPressed);
  grid->addWidget(edit_);
}

void LineEditPopup::onReturnPressed()
{
  emit editingFinished(id_, layer_, old_text_, edit_->text());
  close();
}

void HeaderItem::Paint(QPainter& painter, const QPoint& offset, const QColor& color, bool focus, bool hover, bool hover_branch, int hover_layer)
{
  QRect hr = rect_.translated(0, offset.y());
  QColor a_color = (hover ? QColor(30, 30, 30) : QColor(25, 25, 25));
  QColor b_color = a_color.darker(120);
  painter.fillRect(hr, a_color);

  if (layers_.has_value())
  {
    QRect br = GetBranchRect().translated(offset);
    IconKey key(layers_->empty() ? IconType::kBranchClosed : IconType::kBranchOpen, br.size(), painter.device()->devicePixelRatioF());
    if (hover && hover_branch)
      key.brush = QColor(213, 213, 213);
    const QImage& icon = FLOWICONS.Get(key);
    if (!icon.isNull())
      painter.drawImage(br.topLeft(), icon);
  }

  QRect r = GetNameRect().adjusted(offset.x(), 0, 0, 0).translated(0, offset.y());

  QRect tr = r.adjusted(TimelineItem::kEventMargin, TimelineItem::kEventMargin, -TimelineItem::kEventMargin, -TimelineItem::kEventMargin);

  if (HasShortcut())
  {
    QSize icon_size(tr.height(), tr.height());
    IconKey key(IconType::kLetter, icon_size, painter.device()->devicePixelRatioF(), QColor::fromHsvF(index_ / 12.0f, 0.5f, 1.0f), Qt::transparent, /*pen_width*/ -1, static_cast<int>('1' + index_));
    const QImage& icon = FLOWICONS.Get(key);
    if (!icon.isNull())
    {
      painter.drawImage(tr.right() - icon_size.width() + 1, tr.top(), icon);
      tr.adjust(0, 0, -icon_size.width() - TimelineItem::kEventMargin, 0);
    }
  }

  painter.setPen(color);
  QString elided = painter.fontMetrics().elidedText(name_, Qt::ElideRight, tr.width());
  painter.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, elided);

  if (layers_.has_value() && !layers_->empty())
  {
    QColor layer_color = color.darker();
    for (size_t i = 0; i < layers_->size(); ++i)
    {
      const Layer& layer = (*layers_)[i];

      r.translate(0, row_height_);
      if (focus && layer.selected)
      {
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(QColor(150, 150, 150), 2));
        painter.drawRoundedRect(r.adjusted(1, 1, -2, -2), TimelineItem::kRoundedRectCorner, TimelineItem::kRoundedRectCorner);
      }
      else if ((i % 2) == 0)
      {
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(r.adjusted(-TimelineItem::kEventMargin - TimelineItem::kIconSize, 0, 0, 0), b_color);
      }
      tr = r.adjusted(TimelineItem::kEventMargin, TimelineItem::kEventMargin, -TimelineItem::kEventMargin, -TimelineItem::kEventMargin);
      elided = painter.fontMetrics().elidedText(layer.name, Qt::ElideRight, tr.width());
      painter.setPen((hover && i == hover_layer) ? color : layer_color);
      painter.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, elided);
    }
  }

  if (focus && TestFlag(TimelineItem::Flag::kSelected))
  {
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(QColor(150, 150, 150), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(hr.adjusted(1, 1, -2, -2), TimelineItem::kRoundedRectCorner, TimelineItem::kRoundedRectCorner);
  }
  else
  {
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(QPen(QColor(50, 50, 50), 2));
    painter.drawLine(hr.bottomLeft(), hr.bottomRight());
  }
}

QRect HeaderItem::GetBranchRect() const
{
  return QRect(rect_.x() + TimelineItem::kEventMargin, rect_.y() + qRound((row_height_ - TimelineItem::kIconSize) / 2.0), TimelineItem::kIconSize, TimelineItem::kIconSize);
}

QRect HeaderItem::GetNameRect() const
{
  QRect r = rect_;
  r.adjust(TimelineItem::kEventMargin + TimelineItem::kIconSize, 0, 0, 0);
  r.setHeight(row_height_);
  return r;
}

QRect HeaderItem::GetShortcutRect() const
{
  QRect r = GetNameRect();
  r.setLeft(r.right() - r.height() + 1);
  r.adjust(TimelineItem::kEventMargin, TimelineItem::kEventMargin, -TimelineItem::kEventMargin, -TimelineItem::kEventMargin);
  return r;
}

QRect HeaderItem::GetLayerRect(int index) const
{
  QRect r = rect_;
  r.adjust(TimelineItem::kEventMargin + TimelineItem::kIconSize, row_height_ * (1 + index), 0, 0);
  r.setHeight(row_height_);
  return r;
}

int HeaderItem::GetLayerForPos(const QPoint& pos) const
{
  if (!layers_.has_value() || layers_->empty())
    return -1;

  QRect r = rect_.adjusted(TimelineItem::kEventMargin + TimelineItem::kIconSize, row_height_, 0, 0);
  if (pos.x() < r.x() || pos.y() < r.y())
    return -1;

  int index = static_cast<int>((pos.y() - r.y()) / static_cast<float>(row_height_));
  if (static_cast<size_t>(index) >= layers_->size())
    return -1;

  return index;
}

int HeaderItem::sizeHint(QWidget& widget) const
{
  int max_text_width = widget.fontMetrics().horizontalAdvance(name_);

  if (layers_.has_value())
  {
    for (LayerList::const_iterator i = layers_->begin(); i != layers_->end(); ++i)
      max_text_width = std::max(max_text_width, widget.fontMetrics().horizontalAdvance(i->name));
  }

  return (TimelineItem::kIconSize + max_text_width + TimelineItem::kEventMargin * 3);
}

void HeaderItem::UpdateLayout()
{
  size_t layer_count = 0;
  if (layers_.has_value())
    layer_count = layers_->size();
  int rows = static_cast<int>(layer_count + 1);
  row_height_ = rect_.height() / rows;
}

QString HeaderItem::GetLayerName(int index) const
{
  if (!layers_.has_value() || index < 0 || static_cast<size_t>(index) >= layers_->size())
    return QString();

  return (*layers_)[static_cast<size_t>(index)].name;
}

bool HeaderItem::GetLayerSelected(int index) const
{
  return (layers_.has_value() && index >= 0 && static_cast<size_t>(index) < layers_->size() && (*layers_)[static_cast<size_t>(index)].selected);
}

void HeaderItem::SetLayerSelected(int index, bool selected)
{
  if (!layers_.has_value() || index < 0 || static_cast<size_t>(index) >= layers_->size())
    return;

  (*layers_)[static_cast<size_t>(index)].selected = selected;
}

void HeaderItem::ClearSelection()
{
  SetFlag(TimelineItem::Flag::kSelected, false);

  if (!layers_.has_value())
    return;

  for (size_t i = 0; i < layers_->size(); ++i)
    (*layers_)[i].selected = false;
}

std::size_t TrackView::SelectionKeyHasher::operator()(const SelectionKey& key) const
{
  size_t result = 0;
  hash_combine(result, key.item, key.layer);
  return result;
}

void TrackView::Selection::Clear()
{
  for (SelectionItemList::iterator i = items.begin(); i != items.end(); ++i)
    i->item->ClearSelection();

  operator=(Selection());
}

void TrackView::Selection::Select(const std::shared_ptr<HeaderItem>& item, int layer, Qt::KeyboardModifiers mods)
{
  bool shift = mods.testFlag(Qt::ShiftModifier);
  bool ctrl = mods.testFlag(Qt::ControlModifier);

  if (!item)
  {
    if (!shift && !ctrl)
      Clear();
    return;
  }

  if (!items.empty())
  {
    if (layer >= 0)
    {
      // is a track already selected? (can't mix tracks & layers)
      if (!layers)
      {
        if (shift || ctrl)
          return;  // ignore layers, during track selection

        Clear();
      }
    }
    else if (layers)  // is a layer already selected? (can't mix layers & tracks)
    {
      if (shift || ctrl)
        return;  // ignore layers, during track selection

      Clear();
    }
  }

  // already selected?
  SelectionKey key(item, layer);
  SelectionItemLookup::iterator lookup_iter = lookup.find(key);
  if (lookup_iter != lookup.end())
  {
    // yes
    size_t index = lookup_iter->second;
    if (!shift)
    {
      if (ctrl)
      {
        // remove selected
        lookup.erase(lookup_iter);

        if (index < items.size())
        {
          if (layer >= 0)
            items[index].item->SetLayerSelected(layer, false);
          else
            items[index].item->SetFlag(TimelineItem::Flag::kSelected, false);

          items.erase(items.begin() + index);

          // fixup lookup indicies
          for (lookup_iter = lookup.begin(); lookup_iter != lookup.end(); ++lookup_iter)
          {
            if (lookup_iter->second >= index)
              --(lookup_iter->second);
          }
        }
      }
    }

    return;
  }

  if (!shift && !ctrl)
    Clear();

  layers = (layer >= 0);

  if (layers)
    item->SetLayerSelected(layer, true);
  else
    item->SetFlag(TimelineItem::Flag::kSelected, true);

  lookup[key] = items.size();
  items.push_back(key);
}

void TrackView::Selection::Save(SavedSelection& save) const
{
  save.resize(items.size());
  for (size_t i = 0; i < save.size(); ++i)
  {
    SavedSelectionKey& key = save[i];
    const SelectionKey& sel = items[i];

    key.id = sel.item->GetTrackId();
    key.layer.reset();

    if (sel.layer < 0)
      continue;

    const std::optional<HeaderItem::LayerList>& item_layers = sel.item->GetLayers();
    if (!item_layers.has_value())
      continue;

    if (static_cast<size_t>(sel.layer) >= item_layers->size())
      continue;

    key.layer = (*item_layers)[static_cast<size_t>(sel.layer)].name;
  }
}

void TrackView::Mouse::Reset()
{
  header.reset();
  grabbed.reset();
  insert_after.reset();
  branch = false;
  layer = -1;
  selection.Clear();
}

TrackView::TrackView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setFocusPolicy(Qt::StrongFocus);
  setMouseTracking(true);

  h_scroll_ = new QScrollBar(Qt::Horizontal, this);
  connect(h_scroll_, &QScrollBar::valueChanged, this, &TrackView::onScrollValueChanged);

  UpdateLayout();
}

void TrackView::SyncTracks(TimelineView& timeline)
{
  // store & clear selection
  SavedSelection selection;
  mouse_.selection.Save(selection);
  mouse_.Reset();
  unsetCursor();

  // move existing items to pool
  pool_.reserve(headers_.size());
  pool_.clear();
  for (HeaderItems::iterator i = headers_.begin(); i != headers_.end(); ++i)
    pool_.push_back(i->second);
  headers_.clear();

  scroll_content_ = 0;

  size_t track_index = 0;
  size_t pool_index = 0;
  const TrackItems& tracks = timeline.GetTrackItems();
  for (TrackItems::const_iterator track_iter = tracks.begin(); track_iter != tracks.end(); ++track_iter)
  {
    const std::shared_ptr<TrackItem>& track_item = track_iter->second;

    std::shared_ptr<HeaderItem> item;
    if (pool_index < pool_.size())
      item = pool_[pool_index++];
    else
      item = std::make_shared<HeaderItem>();

    item->SetIndex(track_index++);
    item->SetTrackId(track_item->GetId());

    std::shared_ptr<const TrackObject> obj = FLOWDB.FindTrack(track_item->GetId());
    if (obj)
      item->SetName(obj->GetName());

    QRect r = track_item->GetRect();
    int y = r.y();

    headers_[y] = item;

    r.setLeft(view_rect_.left());
    r.setRight(view_rect_.right());
    item->SetRect(r);
    item->ClearSelection();

    const std::optional<AnimationLayers>& animation_layers = track_item->GetAnimationLayers();
    if (animation_layers.has_value())
    {
      HeaderItem::LayerList layers;
      layers.resize(static_cast<int>(animation_layers->size()));
      size_t layer_index = 0;
      for (AnimationLayers::const_iterator anim_iter = animation_layers->begin(); anim_iter != animation_layers->end(); ++anim_iter, ++layer_index)
        layers[layer_index].name = anim_iter->first;

      item->SetLayers(layers);
    }
    else
      item->SetLayers(std::nullopt);

    item->UpdateLayout();

    scroll_content_ = std::max(scroll_content_, item->sizeHint(*this));
  }

  // clear pool
  pool_.clear();

  // restore selection
  SetSelection(selection);

  UpdateScrollBar();

  update();
}

void TrackView::SyncScroll(TimelineView& timeline)
{
  int offset = timeline.GetScrollOffset().y();
  if (track_scroll_offset_ == offset)
    return;

  track_scroll_offset_ = offset;
  update();
}

void TrackView::UpdateLayout()
{
  int h = h_scroll_->sizeHint().height();
  h_scroll_->setGeometry(0, height() - h, width(), h);
  view_rect_ = QRect(0, 0, width(), height() - h_scroll_->height());

  // only adjust horizontal size of headers to fit view
  for (HeaderItems::iterator i = headers_.begin(); i != headers_.end(); ++i)
  {
    HeaderItem& item = *(i->second);
    item.SetRect(QRect(view_rect_.x(), item.GetRect().y(), view_rect_.width(), item.GetRect().height()));
  }

  UpdateScrollBar();
}

void TrackView::UpdateScrollBar()
{
  int extra = scroll_content_ - view_rect_.width();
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
}

void TrackView::PaintHeaders(QPainter& painter, const QPoint& offset, const QStyleOption& opt)
{
  if (headers_.empty())
    return;

  // skip to 1st visible header
  HeaderItems::const_iterator header_iter = headers_.upper_bound(-offset.y());
  if (header_iter == headers_.end() || header_iter != headers_.begin())
    --header_iter;

  if ((header_iter->second->GetRect().bottom() + offset.y()) < view_rect_.top())
    ++header_iter;

  QColor color = opt.palette.color(QPalette::WindowText);

  for (; header_iter != headers_.end(); ++header_iter)
  {
    const std::shared_ptr<HeaderItem>& item = header_iter->second;
    if ((item->GetRect().y() + offset.y()) > view_rect_.bottom())
      break;  // beyond last visible track

    item->Paint(painter, offset, color, hasFocus(), item == mouse_.header, mouse_.branch, mouse_.layer);
  }
}

void TrackView::PaintDrag(QPainter& painter, const QPoint& offset)
{
  if (!mouse_.grabbed)
    return;

  painter.setRenderHint(QPainter::Antialiasing, false);
  painter.setPen(QPen(QColor(235, 74, 69), 3));

  if (mouse_.insert_after)
  {
    QRect r = mouse_.insert_after->GetRect().translated(0, offset.y());
    painter.drawLine(r.bottomLeft(), r.bottomRight());
  }
  else if (!headers_.empty())
  {
    const std::shared_ptr<HeaderItem> item = headers_.begin()->second;
    QRect r = item->GetRect().translated(0, offset.y());
    painter.drawLine(r.topLeft(), r.topRight());
  }
}

std::shared_ptr<HeaderItem> TrackView::HeaderForPos(int y)
{
  if (headers_.empty())
    return nullptr;

  y += track_scroll_offset_;
  std::shared_ptr<HeaderItem> item;
  HeaderItems::const_iterator i = headers_.upper_bound(y);
  if (i == headers_.end())
    item = headers_.rbegin()->second;
  else if (i != headers_.begin())
    item = (--i)->second;

  if (item && (y < item->GetRect().top() || y > item->GetRect().bottom()))
    return nullptr;

  return item;
}

std::shared_ptr<HeaderItem> TrackView::HeaderForTrackId(const QUuid& id)
{
  // NOTE: maybe replace linear search with lookup table
  for (HeaderItems::const_iterator i = headers_.begin(); i != headers_.end(); ++i)
  {
    const std::shared_ptr<HeaderItem>& item = i->second;
    if (item->GetTrackId() == id)
      return item;
  }

  return nullptr;
}

std::shared_ptr<HeaderItem> TrackView::InsertAfterForPos(int y)
{
  if (headers_.empty())
    return nullptr;

  y += track_scroll_offset_;
  HeaderItems::const_iterator i = headers_.upper_bound(y);
  if (i == headers_.end())
  {
    // last item
    HeaderItems::const_reverse_iterator ri = headers_.rbegin();
    std::shared_ptr<HeaderItem> item = ri->second;
    int top_dist = std::abs(y - item->GetRect().top());
    int bot_dist = std::abs(y - item->GetRect().bottom());
    if (top_dist < bot_dist)
    {
      if (++ri == headers_.rend())
        return nullptr;

      return ri->second;
    }

    return item;
  }
  else
  {
    if (i != headers_.begin())
      --i;

    std::shared_ptr<HeaderItem> item = i->second;
    int top_dist = std::abs(y - item->GetRect().top());
    int bot_dist = std::abs(y - item->GetRect().bottom());
    if (top_dist < bot_dist)
    {
      if (i == headers_.begin())
        return nullptr;

      return (--i)->second;
    }

    return item;
  }
}

bool TrackView::BranchForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos)
{
  if (!header)
    return false;

  std::optional<QRect> r = header->GetBranchRect();
  if (!r)
    return false;

  return r->translated(-h_scroll_->value(), -track_scroll_offset_).contains(pos);
}

bool TrackView::ShortcutForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos)
{
  if (!header)
    return false;

  std::optional<QRect> r = header->GetShortcutRect();
  if (!r)
    return false;

  return r->translated(-h_scroll_->value(), -track_scroll_offset_).contains(pos);
}

int TrackView::LayerForPos(const std::shared_ptr<HeaderItem>& header, const QPoint& pos)
{
  if (!header)
    return -1;

  QPoint offset(h_scroll_->value(), track_scroll_offset_);
  return header->GetLayerForPos(pos + offset);
}

bool TrackView::event(QEvent* event)
{
  if (event && event->type() == QEvent::ToolTip)
  {
    QPoint pos = static_cast<QHelpEvent*>(event)->pos();

    std::shared_ptr<HeaderItem> header = HeaderForPos(pos.y());
    if (!header || !header->HasShortcut() || !ShortcutForPos(header, pos))
      return false;

    setToolTip(tr("Tap [%1] to add Trigger keyframes while the playhead is within an event on this track").arg(header->GetIndex() + 1));
  }

  return QWidget::event(event);
}

void TrackView::resizeEvent(QResizeEvent* /*event*/)
{
  UpdateLayout();
}

void TrackView::paintEvent(QPaintEvent* /*event*/)
{
  QStyleOption opt;
  opt.initFrom(this);

  QPainter painter(this);
  painter.fillRect(rect(), opt.palette.color(QPalette::Window));
  painter.setClipRect(view_rect_.adjusted(0, 0, -1, -1));

  QPoint offset(-h_scroll_->value(), -track_scroll_offset_);

  PaintHeaders(painter, offset, opt);
  PaintDrag(painter, offset);
}

void TrackView::onScrollValueChanged(int /*value*/)
{
  update();
}

void TrackView::onEditingFinished(const QUuid& id, int layer, const QString& old_text, const QString& new_text)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(id);
  if (!track)
    return;  // no such track

  if (layer >= 0)
  {
    TrackObject::EventList events = track->GetEventList();

    CmdGroup group;

    for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
    {
      const QUuid& event_id = event_iter->second.id;

      std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(event_id);
      if (!event)
        continue;  // no such event

      EventObject::AnimationList animations = event->GetAnimations();
      if (!EventObject::RenameAnimationOsc(old_text, new_text, animations))
        continue;  // no change

      Cmd cmd(event->GetKey());
      EventObject::WriteAnimations(animations, cmd.json());
      group.Add(cmd);
    }

    if (group.empty())
      return;

    group.SetText(tr("Rename Layer %1 to %2").arg(old_text).arg(new_text));
    FLOWDB.Submit(group);
  }
  else
  {
    if (track->GetName() == new_text)
      return;  // no change

    Cmd cmd(track->GetKey());
    Object::WriteName(new_text, cmd.json());
    FLOWDB.Submit(CmdGroup(cmd, tr("Rename Track %1 to %2").arg(old_text).arg(new_text)), /*flush*/ true);
  }
}

void TrackView::mouseMoveEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TrackView::mousePressEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TrackView::mouseReleaseEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TrackView::mouseDoubleClickEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void TrackView::leaveEvent(QEvent* /*event*/)
{
  if (!mouse_.over)
    return;

  mouse_.over = false;
  mouse_.header.reset();
  mouse_.branch = false;
  mouse_.layer = -1;
  update();
}

void TrackView::keyPressEvent(QKeyEvent* event)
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

void TrackView::HandleMouseEvent(QMouseEvent* event)
{
  mouse_.pos = event->pos();
  mouse_.over = true;
  mouse_.header = HeaderForPos(mouse_.pos.y());
  mouse_.branch = BranchForPos(mouse_.header, mouse_.pos);
  mouse_.layer = LayerForPos(mouse_.header, mouse_.pos);

  switch (event->type())
  {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    {
      if (!mouse_.grabbed && event->button() == Qt::LeftButton)
      {
        if (mouse_.header)
        {
          if (mouse_.branch)
          {
            ToggleTrackExpanded(mouse_.header->GetTrackId());
          }
          else if (event->type() == QEvent::MouseButtonPress || event->modifiers() != Qt::NoModifier)
          {
            mouse_.selection.Select(mouse_.header, mouse_.layer, event->modifiers());
          }
          else
          {
            QRect r;
            QString name;
            if (mouse_.layer >= 0)
            {
              r = mouse_.header->GetLayerRect(mouse_.layer);
              name = mouse_.header->GetLayerName(mouse_.layer);
            }
            else
            {
              r = mouse_.header->GetNameRect();
              name = mouse_.header->GetName();
            }
            r.adjust(3, 2, -3, -3);
            r.translate(-h_scroll_->value(), -track_scroll_offset_);
            QPoint gp = mapToGlobal(r.topLeft());
            LineEditPopup* popup = new LineEditPopup(mouse_.header->GetTrackId(), mouse_.layer, name, this);
            int h = popup->sizeHint().height();
            popup->setGeometry(gp.x(), gp.y() + qRound((r.height() - h) / 2.0), r.width(), h);
            connect(popup, &LineEditPopup::editingFinished, this, &TrackView::onEditingFinished);
            popup->show();
            popup->GetEdit().setFocus();
          }
        }
        else
          mouse_.selection.Select(mouse_.header, mouse_.layer, event->modifiers());
      }
      else if (event->button() == Qt::RightButton && mouse_.header && (mouse_.header->TestFlag(TimelineItem::Flag::kSelected) || mouse_.header->GetLayerSelected(mouse_.layer)))
      {
        QMenu* menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        if (mouse_.selection.layers)
        {
          if (mouse_.selection.items.size() > 1)
            menu->addAction(tr("&Delete %1 Layers").arg(mouse_.selection.items.size()), this, &TrackView::onDeleteTriggered);
          else
            menu->addAction(tr("&Delete Layer"), this, &TrackView::onDeleteTriggered);
        }
        else
        {
          if (mouse_.selection.items.size() > 1)
          {
            bool can_expand_or_collapse = false;
            std::optional<bool> all_expanded;

            for (SelectionItemList::const_iterator i = mouse_.selection.items.begin(); i != mouse_.selection.items.end(); ++i)
            {
              const std::optional<HeaderItem::LayerList>& layers = i->item->GetLayers();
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
                  menu->addAction(tr("&Collapse %1 Tracks").arg(mouse_.selection.items.size()), this, &TrackView::onCollapseTriggered);
                else
                  menu->addAction(tr("&Expand %1 Tracks").arg(mouse_.selection.items.size()), this, &TrackView::onExpandTriggered);
              }
              else
              {
                menu->addAction(tr("&Expand %1 Tracks").arg(mouse_.selection.items.size()), this, &TrackView::onExpandTriggered);
                menu->addAction(tr("&Collapse %1 Tracks").arg(mouse_.selection.items.size()), this, &TrackView::onCollapseTriggered);
              }

              menu->addSeparator();
            }

            menu->addAction(tr("&Delete %1 Tracks").arg(mouse_.selection.items.size()), this, &TrackView::onDeleteTriggered);
          }
          else
          {
            if (!mouse_.selection.items.empty())
            {
              const std::optional<HeaderItem::LayerList>& layers = mouse_.selection.items.front().item->GetLayers();
              if (layers.has_value())
              {
                if (layers->empty())
                  menu->addAction(tr("&Expand Track"), this, &TrackView::onExpandTriggered);
                else
                  menu->addAction(tr("&Collapse Track"), this, &TrackView::onCollapseTriggered);

                menu->addSeparator();
              }
            }

            menu->addAction(tr("&Delete Track"), this, &TrackView::onDeleteTriggered);
          }
        }
        menu->popup(mapToGlobal(mouse_.pos));
      }
      else
      {
        bool can_expand_or_collapse = false;
        std::optional<bool> all_expanded;

        for (HeaderItems::const_iterator i = headers_.begin(); i != headers_.end(); ++i)
        {
          const std::optional<HeaderItem::LayerList>& layers = i->second->GetLayers();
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

        QMenu* menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        if (can_expand_or_collapse)
        {
          if (all_expanded.has_value())
          {
            if (all_expanded.value())
              menu->addAction(tr("&Collapse All Tracks"), this, &TrackView::onCollapseAllTriggered);
            else
              menu->addAction(tr("&Open All Tracks"), this, &TrackView::onExpandAllTriggered);
          }
          else
          {
            menu->addAction(tr("&Open All Tracks"), this, &TrackView::onExpandAllTriggered);
            menu->addAction(tr("&Collapse All Tracks"), this, &TrackView::onCollapseAllTriggered);
          }
        }
        menu->addAction(tr("&Add Track"), this, &TrackView::onAddTrackTriggered);
        menu->popup(mapToGlobal(mouse_.pos));
      }
    }
    break;

    case QEvent::MouseMove:
    {
      if (event->buttons().testFlag(Qt::LeftButton))
      {
        if (!mouse_.grabbed && mouse_.layer < 0 && mouse_.header && !mouse_.branch)
        {
          mouse_.grabbed = mouse_.header;
          setCursor(Qt::ClosedHandCursor);
        }

        if (mouse_.grabbed)
          mouse_.insert_after = InsertAfterForPos(mouse_.pos.y());
      }
    }
    break;

    case QEvent::MouseButtonRelease:
    {
      if (event->button() == Qt::LeftButton && mouse_.grabbed)
      {
        ReorderSelected();
        mouse_.grabbed.reset();
        unsetCursor();
      }
    }
    break;

    default: break;
  }

  update();
}

void TrackView::ReorderSelected()
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;  // no seq

  ObjectKeyList reordered;

  if (!mouse_.insert_after)
  {
    // move selected items to the top
    for (HeaderItems::const_iterator item_iter = headers_.begin(); item_iter != headers_.end(); ++item_iter)
    {
      const std::shared_ptr<HeaderItem> item = item_iter->second;
      if (item->TestFlag(TimelineItem::Flag::kSelected))
        reordered.Add(ObjectKey(ObjectType::kTrack, item->GetTrackId()));
    }
  }

  for (HeaderItems::const_iterator item_iter = headers_.begin(); item_iter != headers_.end(); ++item_iter)
  {
    const std::shared_ptr<HeaderItem> item = item_iter->second;
    if (!item->TestFlag(TimelineItem::Flag::kSelected))
      reordered.Add(ObjectKey(ObjectType::kTrack, item->GetTrackId()));

    if (item == mouse_.insert_after)
    {
      // move selected items
      for (HeaderItems::const_iterator sel_iter = headers_.begin(); sel_iter != headers_.end(); ++sel_iter)
      {
        const std::shared_ptr<HeaderItem> sel_item = sel_iter->second;
        if (sel_item->TestFlag(TimelineItem::Flag::kSelected))
          reordered.Add(ObjectKey(ObjectType::kTrack, sel_item->GetTrackId()));
      }
    }
  }

  if (reordered == seq->GetTracks())
    return;  // no change

  Cmd cmd(seq->GetKey());
  SequenceObject::WriteTracks(reordered, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Reorder Tracks")), /*flush*/ true);
}

void TrackView::DeleteSelected()
{
  if (mouse_.selection.items.empty())
    return;

  CmdGroup group;

  if (mouse_.selection.layers)
  {
    // build list of layers to remove per track
    TrackLayers remove;
    for (SelectionItemList::const_iterator sel_iter = mouse_.selection.items.begin(); sel_iter != mouse_.selection.items.end(); ++sel_iter)
    {
      int index = sel_iter->layer;
      if (index < 0)
        continue;  // bad layer index

      const std::optional<HeaderItem::LayerList>& layers = sel_iter->item->GetLayers();
      if (!layers.has_value())
        continue;  // no layers

      if (static_cast<size_t>(index) >= layers->size())
        continue;  // bad layer index

      const QString& name = (*layers)[static_cast<size_t>(index)].name;
      remove.insert(std::make_pair(sel_iter->item->GetTrackId(), LayerSet())).first->second.insert(name);
    }

    // remove animations from all events in each track
    for (TrackLayers::const_iterator remove_iter = remove.begin(); remove_iter != remove.end(); ++remove_iter)
    {
      std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(remove_iter->first);
      if (!track)
        continue;  // no such track

      const LayerSet& layers = remove_iter->second;

      const TrackObject::EventList& events = track->GetEventList();
      for (TrackObject::EventList::const_iterator event_iter = events.begin(); event_iter != events.end(); ++event_iter)
      {
        std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(event_iter->second.id);
        if (!event)
          continue;  // no such event

        bool changed = false;
        EventObject::AnimationList animations = event->GetAnimations();
        for (LayerSet::const_iterator layer_iter = layers.begin(); layer_iter != layers.end(); ++layer_iter)
        {
          if (EventObject::RemoveAnimationByOsc(*layer_iter, animations))
            changed = true;
        }

        if (!changed)
          continue;

        Cmd cmd(event->GetKey());
        EventObject::WriteAnimations(animations, cmd.json());
        group.Add(cmd);
      }
    }

    if (mouse_.selection.items.size() == 1)
      group.SetText(tr("Delete Layer"));
    else
      group.SetText(tr("Delete %1 Layers").arg(mouse_.selection.items.size()));
  }
  else
  {
    std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
    if (!seq)
      return;

    ObjectKeyList tracks = seq->GetTracks();
    for (SelectionItemList::const_iterator sel_iter = mouse_.selection.items.begin(); sel_iter != mouse_.selection.items.end(); ++sel_iter)
      tracks.Remove(ObjectKey(ObjectType::kTrack, sel_iter->item->GetTrackId()));

    if (tracks == seq->GetTracks())
      return;

    Cmd cmd(seq->GetKey());
    SequenceObject::WriteTracks(tracks, cmd.json());
    group.Add(cmd);

    if (mouse_.selection.items.size() == 1)
      group.SetText(tr("Remove Track"));
    else
      group.SetText(tr("Remove %1 Tracks").arg(mouse_.selection.items.size()));
  }

  if (!group.empty())
    FLOWDB.Submit(group);
}

void TrackView::ExpandSelected(bool expand)
{
  CmdGroup group;

  for (SelectionItemList::const_iterator sel_iter = mouse_.selection.items.begin(); sel_iter != mouse_.selection.items.end(); ++sel_iter)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, sel_iter->item->GetTrackId()));
    TrackObject::WriteExpanded(expand, cmd.json());
    group.Add(cmd);
  }

  if (group.empty())
    return;

  if (mouse_.selection.items.size() == 1)
  {
    if (expand)
      group.SetText(tr("Expand Track"));
    else
      group.SetText(tr("Collapse Track"));
  }
  else if (expand)
    group.SetText(tr("Expand %1 Tracks").arg(mouse_.selection.items.size()));
  else
    group.SetText(tr("Collapse %1 Tracks").arg(mouse_.selection.items.size()));

  FLOWDB.Submit(group);
}

void TrackView::ToggleTrackExpanded(const QUuid& id)
{
  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(id);
  if (!track)
    return;  // no such track

  Cmd cmd(ObjectKey(ObjectType::kTrack, id));
  TrackObject::WriteExpanded(!track->GetExpanded(), cmd.json());
  FLOWDB.Submit(cmd, /*flush*/ true);
}

void TrackView::ExpandAll(bool expand)
{
  CmdGroup group;

  for (HeaderItems::const_iterator i = headers_.begin(); i != headers_.end(); ++i)
  {
    Cmd cmd(ObjectKey(ObjectType::kTrack, i->second->GetTrackId()));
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

void TrackView::SetSelection(const SavedSelection& selection)
{
  mouse_.selection.Clear();

  for (SavedSelection::const_iterator sel_iter = selection.begin(); sel_iter != selection.end(); ++sel_iter)
  {
    const SavedSelectionKey& sel = *sel_iter;

    std::shared_ptr<HeaderItem> header = HeaderForTrackId(sel.id);
    if (!header)
      continue;

    if (!sel.layer.has_value())
    {
      mouse_.selection.Select(header, -1, Qt::ShiftModifier);
      continue;  // track selection only
    }

    const std::optional<HeaderItem::LayerList>& layers = header->GetLayers();
    if (!layers.has_value())
      continue;  // no layers to select

    for (size_t layer_index = 0; layer_index < layers->size(); ++layer_index)
    {
      const HeaderItem::Layer& layer = (*layers)[layer_index];

      if (layer.name == sel.layer.value())
        mouse_.selection.Select(header, static_cast<int>(layer_index), Qt::ShiftModifier);
    }
  }
}

void TrackView::AddTrack()
{
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  TrackObject new_track;
  new_track.SetName(tr("New Track"));
  new_track.SetColor(new_track.DefaultColor());

  CmdGroup group(Cmd(new_track), tr("Add Track"));

  ObjectKeyList tracks = seq->GetTracks();
  tracks.Add(new_track.GetKey());

  Cmd cmd(seq->GetKey());
  SequenceObject::WriteTracks(tracks, cmd.json());
  group.Add(cmd);

  FLOWDB.Submit(group);
}
}  // namespace flow
