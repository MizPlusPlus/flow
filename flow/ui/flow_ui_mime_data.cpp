#include "flow_ui_mime_data.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
MimeData::MimeData(const QMimeData* data /*= nullptr*/)
{
  FromQMimeData(data);
}

void MimeData::FromQMimeData(const QMimeData* data)
{
  Clear();

  if (!data)
    return;

  QByteArray json_data = data->data(MimeType());
  if (json_data.isEmpty())
    return;

  object_list_.FromJson(QJsonDocument::fromJson(json_data).object());
}

QMimeData* MimeData::ToQMimeData() const
{
  Json json;
  object_list_.ToJson(json);

  QJsonDocument doc(json.objConst());
  QByteArray json_data = doc.toJson(QJsonDocument::Compact);

  QMimeData* mime = new QMimeData();
  mime->setData(MimeType(), json_data);
  return mime;
}

QString MimeData::MimeType()
{
  static const QString MimeTypeStr = QLatin1String("application/x-flow-json");
  return MimeTypeStr;
}
}  // namespace flow
