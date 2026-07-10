#include "flow_log_file.h"
#include "flow_lib.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("LogFile")

namespace flow
{
LogFile::LogStream::~LogStream()
{
  Close();
}

void LogFile::LogStream::Close()
{
  if (stream_)
  {
    stream_->flush();
    stream_.reset();
  }

  if (file_)
  {
    file_->close();
    file_.reset();
  }
}

bool LogFile::Protected::GetRun()
{
  QMutexLocker locker(&mutex_);
  return run_;
}

void LogFile::Protected::SetRun(bool b)
{
  QMutexLocker locker(&mutex_);
  if (run_ == b)
    return;

  run_ = b;
  condition_.wakeAll();
}

void LogFile::Protected::Pop(StrQ& q)
{
  q.clear();

  QMutexLocker locker(&mutex_);
  if (q_.empty())
    return;

  q_.swap(q);
  condition_.wakeAll();
}

void LogFile::Protected::Push(const StrQ& q)
{
  if (q.empty())
    return;

  QMutexLocker locker(&mutex_);
  if (!run_)
    return;

  q_.insert(q_.end(), q.begin(), q.end());
  condition_.wakeAll();
}

bool LogFile::Protected::Wait(unsigned long timeout /*= ULONG_MAX*/)
{
  QMutexLocker locker(&mutex_);
  return condition_.wait(&mutex_, timeout);
}

LogFile::~LogFile()
{
  Close();
}

void LogFile::Open(const QString& path /*= QString()*/, qint64 max_size_mb /*= kDefaultMaxFileSizeMB*/)
{
  Close();

  path_ = path;
  max_size_ = static_cast<qint64>(max_size_mb) * 1000000ll;

  protected_.SetRun(true);
  start();
}

void LogFile::Close()
{
  protected_.SetRun(false);
  wait();
}

void LogFile::run()
{
  FLOWLOG.AddInfo(LOG_AUTHOR, QLatin1String("thread started"));

  LogStream log_stream;
  if (OpenPrivate(log_stream))
  {
    StrQ q;

    while (protected_.GetRun())
    {
      protected_.Wait();
      protected_.Pop(q);
      Write(log_stream, q);
      msleep(1);  // in case q is contantly full
    }

    // final flush
    protected_.Pop(q);
    Write(log_stream, q);
  }

  FLOWLOG.AddInfo(LOG_AUTHOR, QLatin1String("thread ended"));
}

bool LogFile::OpenPrivate(LogStream& log_stream) const
{
  // create folder structure in case it does not exist
  QDir().mkpath(QFileInfo(path_).absolutePath());

  // open the file
  log_stream.file_ = std::make_unique<QFile>(path_);
  if (!log_stream.file_->open(QIODevice::ReadWrite | QFile::Append | QIODevice::Text))
  {
    // open failed, attempt to remove existing file and re-open
    RemoveFile(path_);
    bool unused = log_stream.file_->open(QIODevice::WriteOnly | QIODevice::Text);
    Q_UNUSED(unused);
  }

  if (!log_stream.file_->isOpen())
  {
    FLOWLOG.AddCritical(LOG_AUTHOR, QStringLiteral("error logging to file \"%1\"").arg(NativePath(path_)));
    log_stream.file_.reset();
    return false;  // could not create the file
  }

  // create stream for the file
  FLOWLOG.AddInfo(LOG_AUTHOR, QStringLiteral("logging to file \"%1\"").arg(NativePath(path_)));
  log_stream.stream_ = std::make_unique<QTextStream>(log_stream.file_.get());
  log_stream.stream_->setEncoding(QStringConverter::Utf8);
  log_stream.stream_->setGenerateByteOrderMark(true);
  return true;
}

void LogFile::Write(LogStream& log_stream, StrQ& q)
{
  if (q.empty())
    return;

  if (log_stream.stream_)
  {
    for (size_t i = 0; i < q.size(); ++i)
    {
      (*log_stream.stream_) << q[i] << QLatin1Char('\n');

      if (max_size_ > 0 && log_stream.stream_->pos() >= max_size_)
      {
        (*log_stream.stream_) << "log file rolled over\n";

        log_stream.Close();
        RenameFile(path_, QStringLiteral("%1.bak").arg(path_));
        if (!OpenPrivate(log_stream))
        {
          protected_.SetRun(false);
          break;
        }
      }
    }

    if (log_stream.stream_ != nullptr)
      log_stream.stream_->flush();
  }

  q.clear();
}

void LogFile::LogCallback_Messages(const Log::Q& messages)
{
  if (!isRunning())
    return;

  for (const Log::Msg& msg : messages)
    reusable_q_.push_back(Log::MsgToText(msg));

  protected_.Push(reusable_q_);
  reusable_q_.clear();
}
}  // namespace flow
