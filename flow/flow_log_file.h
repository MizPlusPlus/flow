#pragma once
#include "flow_log.h"

namespace flow
{
class LogFile : public LogCallbacks, private QThread
{
public:
  static const qint64 kDefaultMaxFileSizeMB = 16;

  LogFile() = default;
  ~LogFile() override;

  void Open(const QString& path = QString(), qint64 max_size_mb = kDefaultMaxFileSizeMB);
  void Close();
  const QString& GetPath() const { return path_; }

private:
  typedef std::vector<QString> StrQ;

  struct LogStream
  {
    ~LogStream();

    void Close();

    std::unique_ptr<QFile> file_;
    std::unique_ptr<QTextStream> stream_;
  };

  class Protected
  {
  public:
    bool GetRun();
    void SetRun(bool b);
    void Pop(StrQ& q);
    void Push(const StrQ& q);
    bool Wait(unsigned long timeout = ULONG_MAX);

  private:
    QMutex mutex_;
    QWaitCondition condition_;
    bool run_ = false;
    StrQ q_;
  };

  QString path_;
  qint64 max_size_ = kDefaultMaxFileSizeMB;
  Protected protected_;
  StrQ reusable_q_;

  void run() override;
  void LogCallback_Messages(const Log::Q& messages) override;
  bool OpenPrivate(LogStream& log_stream) const;
  void Write(LogStream& log_stream, StrQ& q);
};
}  // namespace flow
