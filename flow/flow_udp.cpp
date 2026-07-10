#include "flow_udp.h"
#include "flow_lib.h"
#include "flow_log.h"
#include "OSCParser.h"

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("UDP")

namespace flow
{
UdpData::UdpData(const QString& endpoint_str)
  : endpoint_str_(endpoint_str)
{
}

UdpSender::UdpSender(size_t index, const Endpoint& endpoint, QObject* parent /*= nullptr*/)
  : QThread(parent)
  , index_(index)
  , endpoint_(endpoint)
  , addr_(endpoint.addr)
{
  endpoint_str_ = endpoint.ToString();
}

UdpSender::~UdpSender()
{
  quit();
  wait();
}

void UdpSender::run()
{
  FLOWLOG.AddInfo(LOG_AUTHOR, endpoint_str_ + QLatin1String(" thread started"));

  data_ = std::make_unique<UdpData>(endpoint_str_);
  connect(data_.get(), &UdpData::readyWrite, this, &UdpSender::onReadyWrite, Qt::DirectConnection);
  connect(this, &UdpSender::readyWrite, data_.get(), &UdpData::readyWrite, Qt::QueuedConnection);

  exec();

  data_.reset();

  FLOWLOG.AddInfo(LOG_AUTHOR, endpoint_str_ + QLatin1String(" thread ended"));
}

void UdpSender::write(const QString& desc, const char* data, size_t size)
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

void UdpSender::onReadyWrite()
{
  mutex_.lock();
  reusable_q_.swap(q_);
  mutex_.unlock();

  if (data_)
  {
    for (const std::shared_ptr<Packet>& p : reusable_q_)
    {
      if (data_->udp().writeDatagram(p->payload.data(), p->payload.size(), addr_, endpoint_.port) == static_cast<qint64>(p->payload.size()))
      {
        emit sentData(index_);

        if (FLOWLOG.GetDebug())
          FLOWLOG.AddDebug(LOG_AUTHOR, QStringLiteral("%1 send %2").arg(endpoint_str_).arg(p->desc));
      }
      else
        FLOWLOG.AddCritical(LOG_AUTHOR, QStringLiteral("%1 send %2, error").arg(endpoint_str_).arg(p->desc));
    }
  }

  reusable_q_.clear();
}
}  // namespace flow
