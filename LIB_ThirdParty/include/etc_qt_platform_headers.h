#pragma once
#include "etc_qt_warning_suppression.h"
#include "etc_windows.h"	// must include windows.h before Qt

BEGIN_QT_WARNING_SUPPRESSION

#if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(WINAPI_FAMILY)
#include <QtPlatformHeaders/QWindowsWindowFunctions>
#endif

END_QT_WARNING_SUPPRESSION
