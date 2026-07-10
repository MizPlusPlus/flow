#include "flow_endpoint.h"

#include "flow_leak_detector.h"

namespace flow
{
QString Endpoint::ToString() const
{
  return QStringLiteral("%1:%2").arg(addr).arg(port);
}

void Endpoint::FromString(const QString& str)
{
  QStringList strs = str.split(QLatin1Char(':'));
  if (strs.size() < 2)
  {
    *this = Endpoint();
    return;
  }

  addr = strs[0];
  addr.remove(QLatin1Char('\n'));
  addr.remove(QLatin1Char('\r'));
  port = static_cast<uint16_t>(strs[1].toUInt());
}

QString EndpointsToString(const EndpointList& endpoints)
{
  QStringList strs;
  for (const Endpoint& endpoint : endpoints)
    strs << endpoint.ToString();

  return strs.join(QLatin1Char('\n'));
}

EndpointList EndpointsFromString(const QString& str)
{
  EndpointList endpoints;

  QStringList strs = str.split(QLatin1Char('\n'));
  if (strs.size() > 0)
  {
    endpoints.reserve(static_cast<size_t>(strs.size()));
    for (QStringList::const_iterator i = strs.begin(); i != strs.end(); ++i)
    {
      Endpoint endpoint;
      endpoint.FromString(*i);
      if (!endpoint.addr.isEmpty())
        endpoints.push_back(endpoint);
    }
  }

  return endpoints;
}

void UpdateEndpointStatusLists(EndpointStatusList& src, EndpointStatusList& dst)
{
  dst.resize(src.size());
  for (size_t i = 0; i < dst.size(); ++i)
    dst[i].Update(src[i]);
}
}  // namespace flow
