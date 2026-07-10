#include "flow_log.h"

#include "flow_leak_detector.h"

namespace flow
{
void Log::Subscribe(LogCallbacks* callbacks)
{
  if (!callbacks)
    return;

  QMutexLocker locker(&callbacks_mutex_);
  callbacks_.insert(callbacks);
}

void Log::Unsubscribe(LogCallbacks* callbacks)
{
  if (!callbacks)
    return;

  QMutexLocker locker(&callbacks_mutex_);
  callbacks_.erase(callbacks);
}

void Log::Tick()
{
  q_mutex_.lock();
  reusable_q_.swap(q_);
  q_mutex_.unlock();

  callbacks_mutex_.lock();
  for (CallbackList::const_iterator i = callbacks_.begin(); i != callbacks_.end(); ++i)
    (*i)->LogCallback_Messages(reusable_q_);
  callbacks_mutex_.unlock();

  reusable_q_.clear();
}

void Log::Add(QtMsgType type, const QString& author, const QString& text, const QColor& color /*= QColor()*/)
{
  QMutexLocker locker(&q_mutex_);

  if (type == QtDebugMsg && !debug_)
    return;

  Msg msg;
  msg.timestamp = QDateTime::currentMSecsSinceEpoch();
  msg.type = type;
  if (color.isValid())
    msg.color = color.rgba();
  else
    msg.color = TypeToColor(type).rgba();
  msg.author = author;
  msg.text = text;
  q_.push_back(msg);
}

bool Log::GetDebug()
{
  QMutexLocker locker(&q_mutex_);
  return debug_;
}

void Log::SetDebug(bool b)
{
  QMutexLocker locker(&q_mutex_);
  debug_ = b;
}

QString Log::TypeToText(QtMsgType type)
{
  switch (type)
  {
    case QtDebugMsg: return QLatin1String("Debug");
    case QtWarningMsg: return QLatin1String("Warning");
    case QtCriticalMsg: return QLatin1String("Critical");
    case QtFatalMsg: return QLatin1String("Fatal");
    case QtInfoMsg: return QLatin1String("Info");
    default: break;
  }

  return QString::number(type);
}

QColor Log::TypeToColor(QtMsgType type)
{
  switch (type)
  {
    case QtDebugMsg: return QColor(189, 99, 197);
    case QtWarningMsg: return QColor(184, 215, 163);

    case QtCriticalMsg:
    case QtFatalMsg: return QColor(214, 157, 133);

    default: break;
  }

  return QColor(200, 200, 200);
}

QString Log::MsgToText(const Msg& msg)
{
  QString text = QDateTime::fromMSecsSinceEpoch(msg.timestamp).toString(QLatin1String("[yyyy-MM-dd HH:mm:ss.zzz - "));
  text += msg.author.leftJustified(8, QLatin1Char(' '), /*trunc*/ true);
  text += QLatin1String(" - ");
  text += TypeToText(msg.type).leftJustified(8, QLatin1Char(' '), /*trunc*/ true);
  text += QLatin1Char(']');

  if (!msg.text.isEmpty())
  {
    text += QLatin1Char(' ');
    text += msg.text;
  }

  return text;
}

void LogCallbacks::LogCallback_Messages(const Log::Q& /*q*/) {}
}  // namespace flow
