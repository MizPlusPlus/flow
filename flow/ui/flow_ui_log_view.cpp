#include "flow_ui_log_view.h"
#include "flow_utils.h"
#include "flow_lib.h"

#include "flow_leak_detector.h"

namespace flow
{
bool ListWidget::ExportPath::isValid() const
{
  return (!name.isEmpty() && !path.isEmpty());
}

QVariant ListWidget::ExportPath::toVariant() const
{
  QVariantList variant_list;
  variant_list.reserve(2);
  variant_list.push_back(static_cast<int>(mode));
  variant_list.push_back(name);
  variant_list.push_back(path);
  return variant_list;
}

void ListWidget::ExportPath::fromVariant(const QVariant& variant)
{
  *this = ExportPath();

  QVariantList variant_list = variant.toList();
  if (variant_list.size() < 3)
    return;

  mode = static_cast<ExportMode>(variant_list[0].toInt());
  name = variant_list[1].toString();
  path = variant_list[2].toString();
}

void ListWidget::Msg::Filter(const QString& filter)
{
  visible = filter.isEmpty() || text.contains(filter, Qt::CaseInsensitive);
}

ListWidget::ListWidget(size_t max_line_count, QWidget* parent)
  : QWidget(parent)
  , q_(max_line_count)
{
  lines_.reserve(max_line_count);

  setFocusPolicy(Qt::StrongFocus);

  ResetSelection();

  setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

  v_scroll_bar_ = new QScrollBar(Qt::Vertical, this);
  connect(v_scroll_bar_, &QScrollBar::valueChanged, this, &ListWidget::onScroll);

  h_scroll_bar_ = new QScrollBar(Qt::Horizontal, this);
  connect(h_scroll_bar_, &QScrollBar::valueChanged, this, &ListWidget::onScroll);

  setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);

  UpdateFontPrivate();

  FLOWLOG.Subscribe(this);
}

ListWidget::~ListWidget()
{
  FLOWLOG.Unsubscribe(this);
}

void ListWidget::Clear()
{
  if (!q_.empty())
  {
    q_.clear();
    UpdateLines();
  }

  if (line_width_ != 0)
  {
    line_width_ = 0;
    UpdateHScrollBar();
  }

  ResetSelection();
  update();
}

void ListWidget::ResetSelection()
{
  selection_start_ = selection_end_ = lines_.size();
}

void ListWidget::SelectAll(bool b)
{
  for (size_t i = 0; i < q_.size(); ++i)
    q_[i].selected = b;

  if (!b)
    ResetSelection();

  update();
}

void ListWidget::AddMessages(const Log::Q& messages)
{
  bool dirty = false;

  for (const Log::Msg& log : messages)
  {
    Msg msg;
    msg.text = Log::MsgToText(log);
    msg.color = QColor::fromRgba(log.color);
    msg.Filter(filter_);

    q_.push_back(msg);

    if (msg.visible)
      dirty = true;
  }

  if (dirty)
    UpdateLines();
}

void ListWidget::UpdateLines()
{
  size_t old_size = lines_.size();

  lines_.clear();

  for (size_t i = 0; i < q_.size(); ++i)
  {
    if (q_[i].visible)
      lines_.push_back(i);
  }

  if (lines_.size() != old_size)
    UpdateVScrollBar();

  update();
}

size_t ListWidget::GetFirstVisibleIndex() const
{
  if (v_scroll_bar_->isEnabled())
  {
    int scrollOffset = v_scroll_bar_->value();
    if (scrollOffset >= 0)
      return static_cast<size_t>(scrollOffset);
  }

  return 0;
}

void ListWidget::GetContentsRect(QRect& r) const
{
  r = rect().adjusted(0, 0, -v_scroll_bar_->width(), -h_scroll_bar_->height());
}

void ListWidget::UpdateFont()
{
  UpdateFontPrivate();
}

void ListWidget::UpdateFontPrivate()
{
  line_height_ = QFontMetrics(font()).height();
}

void ListWidget::UpdateVScrollBar()
{
  bool was_at_bottom = (!v_scroll_bar_->isEnabled() || v_scroll_bar_->value() == v_scroll_bar_->maximum());

  if (lines_.empty() || line_height_ < 1)
  {
    v_scroll_bar_->setEnabled(false);
  }
  else
  {
    QRect r;
    GetContentsRect(r);
    if (r.height() < 1)
    {
      v_scroll_bar_->setEnabled(false);
    }
    else
    {
      size_t lines_per_page = static_cast<size_t>(r.height() / line_height_);
      if (lines_per_page >= lines_.size())
      {
        v_scroll_bar_->setEnabled(false);
      }
      else
      {
        size_t range = (lines_.size() - lines_per_page);
        v_scroll_bar_->setMinimum(0);
        v_scroll_bar_->setMaximum(static_cast<int>(range));
        v_scroll_bar_->setEnabled(true);
      }
    }
  }

  if (auto_scroll_ && was_at_bottom && v_scroll_bar_->isEnabled())
    v_scroll_bar_->setValue(v_scroll_bar_->maximum());
}

void ListWidget::UpdateHScrollBar()
{
  QRect r;
  GetContentsRect(r);
  if (line_width_ > r.width())
  {
    h_scroll_bar_->setMinimum(0);
    h_scroll_bar_->setMaximum(line_width_ - r.width());
    h_scroll_bar_->setEnabled(true);
  }
  else
    h_scroll_bar_->setEnabled(false);
}

bool ListWidget::event(QEvent* event)
{
  switch (event->type())
  {
    case QEvent::FontChange: UpdateFont(); break;
    default: break;
  }

  return QWidget::event(event);
}

void ListWidget::resizeEvent(QResizeEvent* /*event*/)
{
  QSize vsh(v_scroll_bar_->sizeHint());
  QSize hsh(h_scroll_bar_->sizeHint());
  v_scroll_bar_->setGeometry(width() - vsh.width(), 0, vsh.width(), height() - hsh.height());
  h_scroll_bar_->setGeometry(0, height() - hsh.height(), width() - vsh.width(), hsh.height());
  UpdateVScrollBar();
  UpdateHScrollBar();
}

void ListWidget::paintEvent(QPaintEvent* /*event*/)
{
  QPainter painter(this);

  QStyleOption style_opt;
  style_opt.initFrom(this);
  QColor highlight_color = style_opt.palette.color(QPalette::Highlight);

  QRect r(rect());
  r.adjust(0, 0, -1, -1);

  int x = 0;
  int y = 0;
  int bottom = h_scroll_bar_->y();
  int max_line_width = 0;
  QRect bounds;

  if (h_scroll_bar_->isEnabled())
    x -= h_scroll_bar_->value();

  GetContentsRect(r);
  painter.setClipRect(r);

  for (size_t i = GetFirstVisibleIndex(); i < lines_.size(); ++i)
  {
    QRect textRect(x, y, width() - x, line_height_);
    if (y > bottom)
      break;

    const Msg& msg = GetMsg(lines_[i]);

    if (msg.selected)
      painter.fillRect(textRect, highlight_color);

    painter.setPen(msg.color);
    painter.drawText(textRect, Qt::AlignLeft, msg.text, &bounds);
    y += line_height_;

    if (bounds.width() > max_line_width)
      max_line_width = bounds.width();
  }

  if (line_width_ < max_line_width)
  {
    line_width_ = max_line_width;
    UpdateHScrollBar();
  }
}

void ListWidget::wheelEvent(QWheelEvent* event)
{
  if (!forwarding_wheel_event_ && v_scroll_bar_->isEnabled())
  {
    forwarding_wheel_event_ = true;
    QApplication::sendEvent(v_scroll_bar_, event);
    forwarding_wheel_event_ = false;
  }

  event->accept();
}

void ListWidget::mousePressEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void ListWidget::mouseMoveEvent(QMouseEvent* event)
{
  HandleMouseEvent(event);
}

void ListWidget::mouseReleaseEvent(QMouseEvent* event)
{
  event->accept();
}

int ListWidget::GetIndexForMousePos(int y) const
{
  if (line_height_ < 1)
    return 0;

  int delta = static_cast<int>(floorf(y / static_cast<float>(line_height_)));
  return (static_cast<int>(GetFirstVisibleIndex()) + delta);
}

void ListWidget::HandleMouseEvent(QMouseEvent* event)
{
  if (event->type() != QEvent::MouseMove && event->button() == Qt::RightButton)
  {
    emit updateExportPathsForContextMenu();

    QMenu* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    //: Copy selected text to clipboard
    menu->addAction(tr("Copy"), this, &ListWidget::CopyToClipboard);
    menu->addAction(tr("Clear"), this, &ListWidget::Clear);
#if defined(Q_OS_WIN)
    menu->addAction(tr("Show in Explorer"), this, &ListWidget::Open);
#else
    menu->addAction(tr("Reveal in Finder"), this, &ListWidget::Open);
#endif
    QMenu* export_menu = nullptr;
    QMenu* export_text_menu = nullptr;
    QMenu* export_screenshot_menu = nullptr;
    for (size_t i = 0; i < export_path_list_.size(); ++i)
    {
      const ExportPath& ep = export_path_list_[i];
      if (!ep.isValid())
        continue;

      if (export_menu == nullptr)
      {
        export_menu = menu->addMenu(tr("Export"));
        if (export_menu == nullptr)
          break;

        connect(menu, &QMenu::triggered, this, &ListWidget::onTriggered);
      }

      switch (ep.mode)
      {
        case ExportMode::kText:
        default:
        {
          if (export_text_menu == nullptr)
          {
            export_text_menu = export_menu->addMenu(tr("Text"));
            if (export_text_menu == nullptr)
              break;
          }

          QAction* action = new QAction(ep.name, this);
          action->setData(ep.toVariant());
          export_text_menu->addAction(action);
        }
        break;

        case ExportMode::kScreenshot:
        {
          if (export_screenshot_menu == nullptr)
          {
            export_screenshot_menu = export_menu->addMenu(tr("Screenshot"));
            if (export_screenshot_menu == nullptr)
              break;
          }

          QAction* action = new QAction(ep.name, this);
          action->setData(ep.toVariant());
          export_screenshot_menu->addAction(action);
        }
        break;
      }
    }

    menu->popup(event->globalPosition().toPoint());
  }
  else if (event->modifiers().testFlag(Qt::ControlModifier))
  {
    if (event->type() != QEvent::MouseMove)
    {
      int index = GetIndexForMousePos(event->pos().y());
      if (index >= 0 && static_cast<size_t>(index) < lines_.size())
      {
        const Msg& msg = GetMsg(lines_[static_cast<size_t>(index)]);
        SetSelected(static_cast<size_t>(index), !msg.selected, /*clear_selection*/ false, /*ensure_visible*/ false);
      }
    }
  }
  else if (selection_start_ < lines_.size() && event->modifiers().testFlag(Qt::ShiftModifier))
  {
    if (!lines_.empty())
    {
      int index = GetIndexForMousePos(event->pos().y());

      size_t select_to_index = static_cast<size_t>(index);
      if (index < 0)
        select_to_index = 0;
      else if (select_to_index >= lines_.size())
        select_to_index = (lines_.size() - 1);

      SelectToIndex(select_to_index, /*ensure_visible*/ false);
    }
  }
  else
  {
    int index = GetIndexForMousePos(event->pos().y());
    SetSelected(static_cast<size_t>(index), true, /*clear_selection*/ true, /*ensure_visible*/ false);
  }

  event->accept();
}

void ListWidget::SetSelected(size_t index, bool selected, bool clear_selection, bool ensure_visible)
{
  if (clear_selection)
    SelectAll(false);

  if (index >= lines_.size())
    return;

  size_t q_index = lines_[index];
  if (q_index >= q_.size())
    return;

  if (ensure_visible)
    EnsureVisible(index);

  q_[q_index].selected = selected;
  update();

  if (selected)
    selection_start_ = selection_end_ = index;
}

void ListWidget::CopyToClipboard()
{
  QClipboard* clipboard = QApplication::clipboard();
  if (clipboard == nullptr)
    return;

  QString text;
  for (size_t i = 0; i < lines_.size(); ++i)
  {
    const Msg& msg = GetMsg(lines_[i]);
    if (!msg.selected || msg.text.isEmpty())
      continue;

    if (!text.isEmpty())
      text.append(QLatin1Char('\n'));

    text.append(msg.text);
  }

  clipboard->setText(text);
}

void ListWidget::Open()
{
  const QString& path = FLOWLIB.GetLogPath();

  QFileInfo fi(path);
  if (!fi.exists() || !fi.isFile())
    return;

#if defined(Q_OS_WIN)
  QStringList args;
  args << QLatin1String("/select,") << NativePath(path);
  if (QProcess::startDetached(QLatin1String("explorer.exe"), args))
    return;
#elif defined(Q_OS_MAC)
  QStringList args;
  args << QLatin1String("-e") << QStringLiteral("tell applicaiton \"Finder\" to reveal POSIX file \"%1\"").arg(NativePath(path));
  if (QProcess::execute(QLatin1String("/usr/bin/osascript"), args) == 0)
  {
    args.clear();
    args << QLatin1String("-e") << QLatin1String("tell applicaiton \"Finder\" to activate");
    QProcess::execute(QLatin1String("/usr/bin/osascript"), args);
    return;
  }
#endif

  QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void ListWidget::EnsureVisible(size_t index)
{
  if (lines_.empty() || !v_scroll_bar_->isEnabled())
    return;

  QRect r;
  GetContentsRect(r);

  size_t start_index = GetFirstVisibleIndex();
  if (index < start_index)
  {
    v_scroll_bar_->setValue(static_cast<int>(index));
  }
  else
  {
    int end_index = GetIndexForMousePos(r.bottom());
    if (end_index >= 0 && index >= static_cast<size_t>(end_index))
    {
      int page_size = (end_index - static_cast<int>(start_index) - 1);
      v_scroll_bar_->setValue(static_cast<int>(index) - page_size);
    }
  }
}

void ListWidget::SelectToIndex(size_t index, bool ensure_visible)
{
  if (selection_end_ >= lines_.size() || index >= lines_.size())
    return;

  if (ensure_visible)
    EnsureVisible(index);

  selection_start_ = index;

  size_t start_index = qMin(selection_start_, selection_end_);
  size_t end_index = qMax(selection_start_, selection_end_);
  for (size_t i = 0; i < lines_.size(); ++i)
  {
    size_t q_index = lines_[i];
    if (q_index < q_.size())
      q_[q_index].selected = (i >= start_index && i <= end_index);
  }

  update();
}

void ListWidget::keyPressEvent(QKeyEvent* event)
{
  HandleKeyEvent(event);
}

void ListWidget::keyReleaseEvent(QKeyEvent* event)
{
  HandleKeyEvent(event);
}

void ListWidget::HandleKeyEvent(QKeyEvent* event)
{
  switch (event->key())
  {
    case Qt::Key_A:
    {
      if (event->modifiers().testFlag(Qt::ControlModifier))
      {
        if (event->type() == QEvent::KeyPress)
          SelectAll(true);

        event->accept();
      }
    }
    break;

    case Qt::Key_C:
    {
      if (event->modifiers().testFlag(Qt::ControlModifier))
      {
        if (event->type() == QEvent::KeyPress)
          CopyToClipboard();

        event->accept();
      }
    }
    break;

    case Qt::Key_Home:
    {
      if (event->type() == QEvent::KeyPress)
      {
        if (event->modifiers().testFlag(Qt::ControlModifier))
        {
          if (!lines_.empty())
          {
            if (event->modifiers().testFlag(Qt::ShiftModifier))
              SelectToIndex(0, /*ensure_visible*/ true);
            else
              SetSelected(0, true, /*clear_selection*/ true, /*ensure_visible*/ true);
          }
        }
        else if (h_scroll_bar_->isEnabled())
          h_scroll_bar_->setValue(h_scroll_bar_->minimum());
      }

      event->accept();
    }
    break;

    case Qt::Key_End:
    {
      if (event->type() == QEvent::KeyPress)
      {
        if (event->modifiers().testFlag(Qt::ControlModifier))
        {
          if (!lines_.empty())
          {
            size_t last_index = (lines_.size() - 1);
            if (event->modifiers().testFlag(Qt::ShiftModifier))
              SelectToIndex(last_index, /*ensure_visible*/ true);
            else
              SetSelected(last_index, true, /*clear_selection*/ true, /*ensure_visible*/ true);
          }
        }
        else if (h_scroll_bar_->isEnabled())
          h_scroll_bar_->setValue(h_scroll_bar_->maximum());
      }

      event->accept();
    }
    break;

    case Qt::Key_Up:
    case Qt::Key_Down:
    {
      if (!lines_.empty() && event->type() == QEvent::KeyPress)
      {
        if (selection_start_ >= lines_.size())
        {
          SetSelected(0, true, /*clear_selection*/ true, /*ensure_visible*/ true);
        }
        else if (event->modifiers().testFlag(Qt::ShiftModifier))
        {
          if (event->key() == Qt::Key_Up)
          {
            if (selection_start_ != 0)
              SelectToIndex(selection_start_ - 1, /*ensure_visible*/ true);
          }
          else if (selection_start_ < (lines_.size() - 1))
            SelectToIndex(selection_start_ + 1, /*ensure_visible*/ true);
        }
        else if (event->key() == Qt::Key_Up)
        {
          if (selection_start_ != 0)
            SetSelected(selection_start_ - 1, true, /*clear_selection*/ true, /*ensure_visible*/ true);
        }
        else if (selection_start_ < (lines_.size() - 1))
          SetSelected(selection_start_ + 1, true, /*clear_selection*/ true, /*ensure_visible*/ true);
      }

      event->accept();
    }
    break;

    default: event->ignore(); break;
  }
}

void ListWidget::onScroll(int /*value*/)
{
  update();
}

void ListWidget::onTriggered(QAction* action)
{
  if (action == nullptr)
    return;

  ExportPath ep;
  ep.fromVariant(action->data());
  if (!ep.isValid())
    return;

  if (ep.mode == ExportMode::kScreenshot)
  {
    QList<QScreen*> screen_list = QGuiApplication::screens();
    int screenIndex = 0;
    for (QList<QScreen*>::const_iterator i = screen_list.begin(); i != screen_list.end(); ++i, ++screenIndex)
    {
      QScreen* screen = *i;
      if (screen == nullptr)
        continue;

      QPixmap pm = screen->grabWindow(0);
      if (pm.isNull())
        continue;

      QFileInfo fi(ep.path);
      QString path = QDir(fi.path()).filePath(QStringLiteral("%1 %2.%3").arg(fi.completeBaseName()).arg(screenIndex + 1).arg(fi.suffix()));
      pm.save(path);
    }
  }
  else
  {
    QFile text_file(ep.path);
    QTextStream text_stream(&text_file);
    for (size_t i = 0; i < lines_.size(); ++i)
    {
      const Msg& msg = GetMsg(lines_[i]);
      if (!msg.selected || msg.text.isEmpty())
        continue;

      if (!text_file.isOpen())
      {
        if (!text_file.open(QIODevice::ReadWrite | QFile::Append | QIODevice::Text))
          return;

        text_stream.setEncoding(QStringConverter::Utf8);
        text_stream << msg.text;
      }
      else
      {
        text_stream << QLatin1Char('\n') << msg.text;
      }
    }
  }
}

const ListWidget::Msg& ListWidget::GetMsg(size_t index) const
{
  if (q_.empty())
  {
    static const Msg EmptyMsg;
    return EmptyMsg;
  }

  return q_[index];
}

void ListWidget::SetFilter(const QString& filter)
{
  if (filter_ == filter)
    return;

  filter_ = filter;

  for (size_t i = 0; i < q_.size(); ++i)
    q_[i].Filter(filter_);

  UpdateLines();
}

void ListWidget::LogCallback_Messages(const Log::Q& q)
{
  AddMessages(q);
}

LogView::LogView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  list_ = new ListWidget(/*max_line_count*/ 5000, this);
  grid->addWidget(list_, 0, 0);
}
}  // namespace flow
