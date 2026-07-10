#include "flow_tcp_client.h"
#include "flow_lib.h"
#include "flow_log.h"
#include "flow_utils.h"
#include "OSCParser.h"

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("TCP")

namespace flow
{
TcpClientData::TcpClientData()
{
  reconnect_.setSingleShot(true);
}

TcpClient::TcpClient(size_t index, const Endpoint& endpoint, QObject* parent /*= nullptr*/)
  : QThread(parent)
  , index_(index)
  , endpoint_(endpoint)
{
  endpoint_str_ = endpoint_.ToString();
}

TcpClient::~TcpClient()
{
  quit();
  wait();
}

void TcpClient::run()
{
  FLOWLOG.AddInfo(LOG_AUTHOR, endpoint_str_ + QLatin1String(" thread started"));

  data_ = std::make_unique<TcpClientData>();
  connect(&data_->tcp(), &QTcpSocket::stateChanged, this, &TcpClient::onStateChanged, Qt::DirectConnection);
  connect(&data_->tcp(), &QTcpSocket::readyRead, this, &TcpClient::onReadyRead, Qt::DirectConnection);
  connect(&data_->reconnect(), &QTimer::timeout, this, &TcpClient::connectToHost, Qt::DirectConnection);
  connect(data_.get(), &TcpClientData::readyWrite, this, &TcpClient::onReadyWrite, Qt::DirectConnection);
  connect(this, &TcpClient::readyWrite, data_.get(), &TcpClientData::readyWrite, Qt::QueuedConnection);

  connectToHost();
  exec();

  data_.reset();

  FLOWLOG.AddInfo(LOG_AUTHOR, endpoint_str_ + QLatin1String(" thread ended"));
}

void TcpClient::write(const QString& desc, const char* data, size_t size)
{
  if (!data || size == 0)
    return;

  QMutexLocker locker(&mutex_);
  std::shared_ptr<Packet> p = std::make_shared<Packet>();
  p->desc = desc;
  p->payload.resize(size);
  memcpy(p->payload.data(), data, p->payload.size());
  q_.push_back(p);

  emit readyWrite();
}

void TcpClient::onStateChanged(QTcpSocket::SocketState state)
{
  emit stateChanged(index_, state);

  QColor color;
  if (state == QTcpSocket::ConnectedState)
    color = QColor(28, 167, 112);

  FLOWLOG.AddInfo(LOG_AUTHOR, endpoint_str_ + QLatin1String(" state ") + GetSocketStateName(state), color);

  if (state == QTcpSocket::UnconnectedState && data_)
    data_->reconnect().start(5000);
}

void TcpClient::onReadyRead()
{
  if (data_ && data_->tcp().state() == QTcpSocket::ConnectedState)
    data_->tcp().readAll();  // just discard any incoming data
}

void TcpClient::onReadyWrite()
{
  mutex_.lock();
  reusable_q_.swap(q_);
  mutex_.unlock();

  if (data_ && data_->tcp().state() == QTcpSocket::ConnectedState)
  {
    for (const std::shared_ptr<Packet>& p : reusable_q_)
    {
      size_t size = p->payload.size();
      char* frame = OSCStream::CreateFrame_Mode_1_1(p->payload.data(), size);
      if (!frame)
        continue;

      if (size != 0)
      {
        if (data_->tcp().write(frame, static_cast<qint64>(size)) == static_cast<qint64>(size))
        {
          emit sentData(index_);

          if (FLOWLOG.GetDebug())
            FLOWLOG.AddDebug(LOG_AUTHOR, QStringLiteral("%1 send %2").arg(endpoint_str_).arg(p->desc));
        }
        else
          FLOWLOG.AddCritical(LOG_AUTHOR, QStringLiteral("%1 send %2, error").arg(endpoint_str_).arg(p->desc));
      }

      delete[] frame;
    }
  }

  reusable_q_.clear();
}

void TcpClient::connectToHost()
{
  if (!data_ && data_->tcp().state() != QTcpSocket::UnconnectedState)
    return;

  data_->tcp().connectToHost(endpoint_.addr, endpoint_.port);
}
}  // namespace flow
