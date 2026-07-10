#pragma once
#include "flow_ui_icons.h"
#include "etc_qt_core.h"

#include <memory>

#define FLOWLIB flow::Lib::Instance()
#define FLOWDB flow::Lib::Instance().GetDB()
#define FLOWICONS flow::Lib::Instance().GetIcons()
#define FLOWNDI flow::Lib::Instance().GetNDI()
#define FLOWLOG flow::Lib::Instance().GetLog()

namespace etcndi
{
class Lib;
}

namespace flow
{
class Database;
class Version;
class Ticker;
class Engine;
class Log;
class LogFile;

class Lib
{
public:
  Database& GetDB() { return *db_; }
  Icons& GetIcons() { return icons_; }
  Log& GetLog() { return *log_; }
  const QString& GetLogPath() const;
  void Tick();

  static Lib& Instance();
  static Lib& Create() { return Instance(); }
  static void Shutdown();
  static const Version& GetVersion();

protected:
  std::unique_ptr<Log> log_;
  std::unique_ptr<Ticker> ticker_;
  std::unique_ptr<Database> db_;
  std::unique_ptr<Engine> engine_;
  Icons icons_;
  std::unique_ptr<LogFile> log_file_;

  static std::unique_ptr<Lib> singleton_;

  Lib();
  virtual void Init();
  virtual void ShutdownInternal();
  static void HandleQtMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg);

  Lib(const Lib&) = delete;
  Lib(const Lib&&) = delete;
  Lib& operator=(const Lib&) = delete;
  Lib& operator=(const Lib&&) = delete;
};

class Ticker : public QObject
{
  Q_OBJECT

public:
  Ticker();

private Q_SLOTS:
  void onTimeout();
};
}  // namespace flow
