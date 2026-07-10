#include "flow_lib.h"
#include "flow_version.h"
#include "flow_app_version.h"
#include "flow_database.h"
#include "flow_engine.h"
#include "flow_selection_object.h"
#include "flow_log.h"
#include "flow_log_file.h"
#include "flow_assert.h"

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("Lib")

namespace flow
{
std::unique_ptr<Lib> Lib::singleton_;

class LibPrivate : public Lib, private DatabaseCallbacks
{
public:
  LibPrivate() = default;
  ~LibPrivate() { db_->Unsubscribe(this); }

protected:
  void Init() override
  {
    Lib::Init();  // TODO
    db_->Subscribe(this, ObjectType::kSettings);
    UpdateSettings();
  }

  void ShutdownInternal() override
  {
    db_->Unsubscribe(this);
    Lib::ShutdownInternal();
  }

  void UpdateSettings()
  {
    std::shared_ptr<const SettingsObject> settings = db_->FindSettings();
    log_->SetDebug(settings && settings->GetLogDebug());
  }

private:
  void DatabaseCallback_Changed(const ObjectKeyList& /*keys*/) override { UpdateSettings(); }
};

Lib::Lib()
  : log_(std::make_unique<Log>())
  , db_(std::make_unique<Database>(/*engine*/ false))
  , engine_(std::make_unique<Engine>())
  , ticker_(std::make_unique<Ticker>())
  , log_file_(std::make_unique<LogFile>())
{
}

void Lib::Init()
{
  QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).absoluteFilePath(QLatin1String("log.txt"));
  log_file_->Open(path);
  log_->Subscribe(log_file_.get());
  log_->AddInfo(LOG_AUTHOR, QLatin1String(VER_PRODUCTNAME_STR) + QLatin1Char(' ') + QLatin1String(FLOW_FILEVERSION_STR));

  db_->Subscribe(static_cast<DatabaseSyncCallbacks*>(engine_.get()));
  db_->Init();
  engine_->start();
}

void Lib::ShutdownInternal()
{
  db_->Unsubscribe(static_cast<DatabaseSyncCallbacks*>(engine_.get()));
  log_->Unsubscribe(log_file_.get());
  log_file_.reset();
  ticker_.reset();
  engine_.reset();
  db_.reset();
}

void Lib::Tick()
{
  db_->Flush();

  EngineData engine_data;
  EndpointData endpoint_data;
  EngineDataList matrix_engines;
  engine_->GetEngineData(engine_data, endpoint_data, matrix_engines);
  db_->SyncEngine(engine_data, endpoint_data, matrix_engines);

  log_->Tick();
}

Lib& Lib::Instance()
{
  if (!singleton_)
  {
    static int count = 0;
    FLOWASSERT(count == 0);
    ++count;
    singleton_ = std::make_unique<LibPrivate>();
    singleton_->Init();
  }

  return *singleton_;
}

void Lib::Shutdown()
{
  if (!singleton_)
    return;

  singleton_->ShutdownInternal();
  singleton_.reset();
}

const Version& Lib::GetVersion()
{
  static const Version ver(FLOW_FILEVERSION);
  return ver;
}

const QString& Lib::GetLogPath() const
{
  return log_file_->GetPath();
}

void Lib::HandleQtMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
  QString formatted = qFormatLogMessage(type, context, msg);

  if (singleton_ != nullptr)
    singleton_->log_->Add(type, QLatin1String("Qt"), formatted);

#if defined(Q_OS_WIN)
  if (IsDebuggerPresent())
  {
    formatted.append(QLatin1Char('\n'));
    OutputDebugString(reinterpret_cast<const wchar_t*>(formatted.utf16()));
  }
#endif
}

Ticker::Ticker()
{
  QTimer* timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &Ticker::onTimeout);
  timer->start(16);
}

void Ticker::onTimeout()
{
  FLOWLIB.Tick();
}
}  // namespace flow
