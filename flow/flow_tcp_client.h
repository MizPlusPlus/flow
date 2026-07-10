#pragma once
#include "flow_endpoint.h"
#include "etc_qt_core.h"
#include "etc_qt_network.h"

#include <vector>

namespace flow
{
class TcpClientData : public QObject
{
  Q_OBJECT

public:
  TcpClientData();

  QTcpSocket& tcp() { return tcp_; }
  QTimer& reconnect() { return reconnect_; }

Q_SIGNALS:
  void readyWrite();

private:
  QTcpSocket tcp_;
  QTimer reconnect_;
};

class TcpClient : public QThread
{
  Q_OBJECT

public:
  TcpClient(size_t index, const Endpoint& endpoint, QObject* parent = nullptr);
  ~TcpClient() override;

  const Endpoint& GetEndpoint() const { return endpoint_; }
  void write(const QString& desc, const char* data, size_t size);

Q_SIGNALS:
  void readyWrite();
  void stateChanged(size_t index, QTcpSocket::SocketState state);
  void sentData(size_t index);

private Q_SLOTS:
  void onStateChanged(QTcpSocket::SocketState state);
  void onReadyRead();
  void onReadyWrite();
  void connectToHost();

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
  QString endpoint_str_;
  std::unique_ptr<TcpClientData> data_;
  QMutex mutex_;
  Q q_;
  Q reusable_q_;
};
}  // namespace flow
