#include "flow_app_version.h"
#include "flow_ui_main_window.h"
#include "flow_lib.h"
#include "flow_log.h"
#include "flow_crash_handler.h"
#include "etc_qt_widgets.h"
#include "etc_qt_network.h"

#include <memory>

#if defined(Q_OS_WIN)
#include <crtdbg.h>
#endif

#include "flow_leak_detector.h"

namespace flow
{
void SetAppIcon(QApplication& app)
{
#if defined(Q_OS_MAC)

  // no window icon necessary on macOS
  Q_UNUSED(app);

#else

  int sizes[] = {16, 24, 32, 36, 48, 64, 72, 96, 128, 256, 512, 1024};

  QIcon app_icon;

  size_t num_sizes = sizeof(sizes) / sizeof(sizes[0]);
  for (size_t i = 0; i < num_sizes; i++)
    app_icon.addPixmap(QPixmap(QStringLiteral(":/rc/images/icon.png")).scaledToWidth(sizes[i], Qt::SmoothTransformation));

  app.setWindowIcon(app_icon);

#endif
}

void SetAppStyle(QApplication& app)
{
  // HACK: force Qt to apply a dark title-bar, see Qt function shouldApplyDarkFrame
  //       "if the application supports a dark border, and the palette is dark (window background color
  //        is darker than the text), then turn dark-border support on, otherwise use a light border."
  QPalette pal = app.palette();
  pal.setColor(QPalette::Window, Qt::black);
  pal.setColor(QPalette::WindowText, Qt::white);
  app.setPalette(pal);

  QFile qss(QLatin1String(":/rc/qss/global.qss"));
  if (!qss.open(QFile::ReadOnly))
    return;

  app.setStyleSheet(QString::fromUtf8(qss.readAll()));
}

void HandleQtMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
  // suppress constant warning about DPI
  if (type == QtWarningMsg && msg.contains(QLatin1String("QWindowsWindow::setGeometry: Unable to set geometry")))
    return;

  QString formatted = qFormatLogMessage(type, context, msg);

  FLOWLOG.Add(type, QLatin1String("Qt"), formatted);

#if defined(Q_OS_WIN)
  if (IsDebuggerPresent())
  {
    formatted.append(QLatin1Char('\n'));
    OutputDebugString(reinterpret_cast<const wchar_t*>(formatted.utf16()));
  }
#endif
}

int main(int argc, char** argv)
{
#if defined(Q_OS_WIN) && (!defined(NDEBUG) || defined(_DEBUG) || defined(DEBUG))
  _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_LEAK_CHECK_DF);
#endif

  QNetworkProxyFactory::setUseSystemConfiguration(false);
  QGuiApplication::setDesktopSettingsAware(false);

  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral(VER_COMPANYNAME_STR));
  app.setApplicationName(QStringLiteral(VER_PRODUCTNAME_STR));
  app.setDesktopSettingsAware(false);
  app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

  CrashHandler::Install();

  SetAppIcon(app);
  SetAppStyle(app);

  Lib::Create();
  qInstallMessageHandler(&HandleQtMessage);
  std::unique_ptr<MainWindow> main_window = std::make_unique<MainWindow>();

  // initial window placement
  QScreen* screen = app.primaryScreen();
  if (screen)
  {
    QRect screen_rect = screen->availableGeometry();
    int margin = qRound(qMin(screen_rect.width(), screen_rect.height()) * 0.05);
    QSize window_size(screen_rect.width() - margin, screen_rect.height() - margin);
    main_window->setGeometry(QStyle::alignedRect(Qt::LeftToRight, Qt::AlignCenter, window_size, screen_rect));
  }

  main_window->show();

  app.exec();
  main_window.reset();
  qInstallMessageHandler(0);
  Lib::Shutdown();

  return 0;
}
}  // namespace flow

int main(int argc, char** argv)
{
  int exit_code = flow::main(argc, argv);
  flow::CrashHandler::Uninstall();
  return exit_code;
}
