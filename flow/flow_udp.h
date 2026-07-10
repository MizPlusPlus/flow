#pragma once
#include "flow_endpoint.h"
#include "etc_qt_core.h"
#include "etc_qt_network.h"

#include <vector>

namespace flow
{
class UdpData : public QObject
{
  Q_OBJECT

public:
  UdpData(const QString& endpoint_str);

  QUdpSocket& udp() { return udp_; }

Q_SIGNALS:
  void readyWrite();

private:
  QUdpSocket udp_;
  QString endpoint_str_;
};

class UdpSender : public QThread
{
  Q_OBJECT

public:
  UdpSender(size_t index, const Endpoint& endpoint, QObject* parent = nullptr);
  ~UdpSender() override;

  const Endpoint& GetEndpoint() const { return endpoint_; }
  void write(const QString& desc, const char* data, size_t size);

Q_SIGNALS:
  void readyWrite();
  void sentData(size_t index);

private Q_SLOTS:
  void onReadyWrite();

protected:
  void run() override;

private:
  struct Packet
  {
    QString desc;
    std::vector<char> payload;
  };
  typedef std::vector<std::shared_ptr<Packet>> Q;

  size_t index_ = 0;
  Endpoint endpoint_;
  QHostAddress addr_;
  QString endpoint_str_;
  std::unique_ptr<UdpData> data_;
  QMutex mutex_;
  Q q_;
  Q reusable_q_;
};
}  // namespace flow
