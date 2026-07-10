#include "flow_eos_fix_lib.h"

#include "flow_leak_detector.h"

namespace flow
{
void EosFixLib::Load()
{
  if (loaded_)
    return;

  params_.clear();
  loaded_ = true;

  QFile f(QLatin1String(":/rc/data/eos_fix_lib.csv"));
  if (!f.open(QFile::ReadOnly))
    return;

  QString contents = QString::fromUtf8(f.readAll());
  f.close();

  contents.remove(QLatin1Char('\r'));
  QStringList lines = contents.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
  for (QStringList::const_iterator line_iter = lines.begin(); line_iter != lines.end(); ++line_iter)
  {
    QStringList parts = line_iter->split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (parts.size() < 2)
      continue;

    uint32_t n = 0;
    for (QStringList::const_iterator part_iter = parts.begin(); part_iter != parts.end(); ++part_iter)
    {
      if (part_iter == parts.begin())
      {
        bool ok = false;
        n = static_cast<uint32_t>(part_iter->toUInt(&ok));
        if (!ok)
          break;
      }
      else
      {
        QString name = part_iter->toLower().trimmed();
        if (!name.isEmpty())
          params_[name] = n;

        name.replace(QLatin1Char('_'), QLatin1Char(' '));
        name = name.trimmed();
        if (!name.isEmpty())
          params_[name] = n;
      }
    }
  }
}

std::optional<uint32_t> EosFixLib::Find(const QString& name) const
{
  ParamList::const_iterator i = params_.find(name.toLower());
  if (i == params_.end())
    return std::nullopt;

  return i->second;
}
}  // namespace flow
