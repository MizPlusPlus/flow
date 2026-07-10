#pragma once
#include "etc_qt_network.h"

#include <vector>

namespace flow
{
struct Endpoint
{
  QString addr;
  uint16_t port = 0u;

  bool operator==(const Endpoint& other) const { return addr == other.addr && port == other.port; }
  bool operator!=(const Endpoint& other) const { return !operator==(other); }
  QString ToString() const;
  void FromString(const QString& str);
};

typedef std::vector<Endpoint> EndpointList;

struct EndpointStatus
{
  QAbstractSocket::SocketState state = QTcpSocket::UnconnectedState;
  bool activity = false;

  bool operator==(const EndpointStatus& other) const { return state == other.state && activity == other.activity; }
  bool operator!=(const EndpointStatus& other) const { return !operator==(other); }

  void Update(EndpointStatus& other)
  {
    state = other.state;
    activity |= other.activity;
    other.activity = false;
  }
};

typedef std::vector<EndpointStatus> EndpointStatusList;

QString EndpointsToString(const EndpointList& endpoints);
EndpointList EndpointsFromString(const QString& str);
void UpdateEndpointStatusLists(EndpointStatusList& src, EndpointStatusList& dst);
}  // namespace flow
