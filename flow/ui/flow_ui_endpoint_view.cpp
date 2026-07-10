#include "flow_ui_endpoint_view.h"
#include "flow_lib.h"
#include "flow_settings_object.h"
#include "flow_engine_object.h"

#include "flow_leak_detector.h"

namespace flow
{
ActivityIndicator::ActivityIndicator(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  update_ = new QTimer(this);
  connect(update_, &QTimer::timeout, this, qOverload<>(&ActivityIndicator::update));
}

void ActivityIndicator::Start()
{
  timer_.start();
  update_->start(16);
  update();
}

void ActivityIndicator::Stop()
{
  update_->stop();
  timer_.invalidate();
  update();
}

QSize ActivityIndicator::sizeHint() const
{
  int h = fontMetrics().height();
  return QSize(h, h);
}

void ActivityIndicator::paintEvent(QPaintEvent* /*event*/)
{
  const int kFadeDuration = 200;

  float percent = 1.0f;

  if (timer_.isValid())
  {
    percent = std::max(0.0f, timer_.elapsed() / static_cast<float>(kFadeDuration));
    if (percent >= 1.0f)
    {
      percent = 1.0f;
      update_->stop();
      timer_.invalidate();
    }
  }

  QStyleOption opt;
  opt.initFrom(this);

  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);

  QColor color(opt.palette.color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
  painter.setPen(color);

  color.setAlphaF(1.0f - percent);
  painter.setBrush(color);

  QRect r = rect();
  r.adjust(2, 2, -2, -2);

  if (r.width() > r.height())
  {
    r.translate(qRound((r.width() - r.height()) / 2.0), 0);
    r.setWidth(r.height());
  }
  else if (r.height() > r.width())
  {
    r.translate(0, qRound((r.height() - r.width()) / 2.0));
    r.setHeight(r.width());
  }

  painter.drawEllipse(r);
}

EndpointView::EndpointView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* main_layout = new QGridLayout(this);
  main_layout->setContentsMargins(4, 4, 4, 4);
  main_layout->setSpacing(0);

  QScrollArea* scroll = new QScrollArea(this);
  main_layout->addWidget(scroll);

  QWidget* base = new QWidget(scroll);
  scroll->setWidget(base);
  scroll->setWidgetResizable(true);

  grid_ = new QGridLayout(base);
  grid_->setContentsMargins(0, 0, 0, 0);
  grid_->setSpacing(6);
  grid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);

  FLOWDB.Subscribe(this, ObjectType::kSettings);
  FLOWDB.Subscribe(this, ObjectType::kEngine);

  dirty_.set();
  Refresh();
}

EndpointView::~EndpointView()
{
  FLOWDB.Unsubscribe(this);
}

void EndpointView::Refresh()
{
  if (dirty_.test(static_cast<size_t>(ObjectType::kSettings)))
    RefreshSettings();

  if (dirty_.test(static_cast<size_t>(ObjectType::kEngine)))
    RefreshEngine();

  dirty_.reset();
}

void EndpointView::AddEndpoints(const QString& type, const EndpointList& endpoints, size_t& index)
{
  for (const Endpoint& endpoint : endpoints)
  {
    while (rows_.size() <= index)
    {
      Row row;
      row.activity = new ActivityIndicator(this);
      row.type = new QLabel(this);
      row.desc = new QLabel(this);
      row.state = new QLabel(this);

      rows_.push_back(row);
    }

    grid_->addWidget(rows_[index].activity, static_cast<int>(index), 0);
    grid_->addWidget(rows_[index].type, static_cast<int>(index), 1);
    grid_->addWidget(rows_[index].desc, static_cast<int>(index), 2);
    grid_->addWidget(rows_[index].state, static_cast<int>(index), 3);

    rows_[index].type->setText(type);
    rows_[index].desc->setText(endpoint.ToString());
    ++index;
  }
}

void EndpointView::RefreshSettings()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  while (grid_->count())
    delete grid_->takeAt(0);

  size_t index = 0;
  AddEndpoints(tr("UDP"), settings->GetUdpEndpoints(), index);
  AddEndpoints(tr("TCP"), settings->GetTcpEndpoints(), index);

  while (rows_.size() > index)
  {
    rows_.back().activity->hide();
    rows_.back().activity->deleteLater();

    rows_.back().type->hide();
    rows_.back().type->deleteLater();

    rows_.back().desc->hide();
    rows_.back().desc->deleteLater();

    rows_.back().state->hide();
    rows_.back().state->deleteLater();

    rows_.pop_back();
  }

  RefreshEngine();
}

void EndpointView::RefreshEndpoints(bool has_state, const EndpointStatusList& endpoints, size_t& index)
{
  for (const EndpointStatus& endpoint : endpoints)
  {
    if (index >= rows_.size())
      return;

    if (has_state)
    {
      if (!rows_[index].state_value.has_value() || rows_[index].state_value.value() != endpoint.state)
      {
        rows_[index].state_value = endpoint.state;

        rows_[index].state->setText(GetSocketStateName(endpoint.state));

        if (endpoint.state != QAbstractSocket::UnconnectedState && endpoint.state != QAbstractSocket::ConnectedState)
          rows_[index].state->setStyleSheet(QLatin1String("QLabel {font-style: italic;}"));
        else
          rows_[index].state->setStyleSheet(QString());

        if (endpoint.state != QAbstractSocket::ConnectedState)
        {
          rows_[index].activity->setEnabled(false);
          rows_[index].type->setEnabled(false);
          rows_[index].desc->setEnabled(false);
          rows_[index].state->setEnabled(false);
        }
        else
        {
          rows_[index].activity->setEnabled(true);
          rows_[index].type->setEnabled(true);
          rows_[index].desc->setEnabled(true);
          rows_[index].state->setEnabled(true);
        }
      }
    }
    else if (rows_[index].state_value.has_value())
    {
      rows_[index].state_value.reset();

      rows_[index].state->setText(QString());

      rows_[index].activity->setEnabled(true);
      rows_[index].type->setEnabled(true);
      rows_[index].desc->setEnabled(true);
      rows_[index].state->setEnabled(true);
    }

    if (endpoint.activity)
      rows_[index].activity->Start();

    ++index;
  }
}

void EndpointView::RefreshEngine()
{
  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  size_t index = 0;
  RefreshEndpoints(/*has_state*/ false, engine->GetEndpointData().udp, index);
  RefreshEndpoints(/*has_state*/ true, engine->GetEndpointData().tcp, index);
}

void EndpointView::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  SetObjectDirtyFlags(keys, dirty_);

  if (isVisible())
    Refresh();
}

void EndpointView::showEvent(QShowEvent* /*event*/)
{
  Refresh();
}
}  // namespace flow
