#include "flow_crash_handler.h"
#include "flow_app_version.h"
#include "etc_qt_core.h"

#if defined(Q_OS_WIN)
#include <csignal>
#include <dbghelp.h>
#endif

#include "flow_leak_detector.h"

namespace flow
{
CrashHandler* CrashHandler::singleton_ = nullptr;

#if defined(Q_OS_WIN)
void FlowRaiseExcepton_Windows()
{
  if (CrashHandler::Singleton())
    RaiseException(EXCEPTION_BREAKPOINT, EXCEPTION_NONCONTINUABLE, 0, 0);
}

void FlowSignalHandler_Windows(int /*signal*/)
{
  FlowRaiseExcepton_Windows();
}

void FlowExitHandler_Windows()
{
  FlowRaiseExcepton_Windows();
}

void FlowInvalidParameterHandler_Windows(const wchar_t* /*exp*/, const wchar_t* /*fnc*/, const wchar_t* /*file*/, unsigned int /*line*/, uintptr_t /*pReserved*/)
{
  FlowRaiseExcepton_Windows();
}

LONG FlowUnhandledExceptionFilter_Windows(_EXCEPTION_POINTERS* exception_info)
{
  CrashHandler* handler = CrashHandler::Singleton();
  if (!handler)
    return EXCEPTION_CONTINUE_SEARCH;

  if (handler->RegisterException() > 1)
    return EXCEPTION_CONTINUE_SEARCH;  // only dump first exception

  HANDLE file = CreateFileW(handler->GetPath().c_str(), GENERIC_WRITE, FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (file == INVALID_HANDLE_VALUE)
    return EXCEPTION_CONTINUE_SEARCH;

  _EXCEPTION_POINTERS alt_exception_info;
  CONTEXT alt_ctx;
  EXCEPTION_RECORD alt_record;

  if (!exception_info)
  {
    memset(&alt_exception_info, 0, sizeof(alt_exception_info));
    memset(&alt_ctx, 0, sizeof(alt_ctx));
    memset(&alt_record, 0, sizeof(alt_record));
    memset(&alt_record, 0, sizeof(alt_record));

    alt_exception_info.ContextRecord = &alt_ctx;
    alt_exception_info.ExceptionRecord = &alt_record;
    alt_exception_info.ExceptionRecord->ExceptionCode = EXCEPTION_BREAKPOINT;
    alt_exception_info.ExceptionRecord->ExceptionAddress = &FlowUnhandledExceptionFilter_Windows;
    ::RtlCaptureContext(alt_exception_info.ContextRecord);
    exception_info = &alt_exception_info;
  }

  _MINIDUMP_EXCEPTION_INFORMATION dump_info;
  dump_info.ThreadId = ::GetCurrentThreadId();
  dump_info.ExceptionPointers = exception_info;
  dump_info.ClientPointers = TRUE;

  MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &dump_info, 0, 0);
  return EXCEPTION_CONTINUE_SEARCH;
}

void FlowInstallCrashHandler_Windows()
{
  signal(SIGABRT, FlowSignalHandler_Windows);
  signal(SIGINT, FlowSignalHandler_Windows);
  signal(SIGTERM, FlowSignalHandler_Windows);
  atexit(FlowExitHandler_Windows);
  _set_invalid_parameter_handler(FlowInvalidParameterHandler_Windows);
  SetUnhandledExceptionFilter(FlowUnhandledExceptionFilter_Windows);
}

void FlowUninstallCrashHandler_Windows()
{
  SetUnhandledExceptionFilter(NULL);
  signal(SIGTERM, SIG_DFL);
  signal(SIGINT, SIG_DFL);
  signal(SIGABRT, SIG_DFL);
}
#endif

void CrashHandler::Install()
{
  if (!singleton_)
    singleton_ = new CrashHandler();
}

void CrashHandler::Uninstall()
{
  if (!singleton_)
    return;

  delete singleton_;
  singleton_ = nullptr;
}

CrashHandler::CrashHandler()
{
#if defined(Q_OS_WIN)
  QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  path_ = QDir(dir).absoluteFilePath(QStringLiteral("%1 %2.dmp").arg(QLatin1String(VER_PRODUCTNAME_STR)).arg(QLatin1String(VER_PRODUCTVERSION_STR))).toStdWString();

  FlowInstallCrashHandler_Windows();
#endif
}

CrashHandler::~CrashHandler()
{
#if defined(Q_OS_WIN)
  FlowUninstallCrashHandler_Windows();
#endif
}
}  // namespace flow
