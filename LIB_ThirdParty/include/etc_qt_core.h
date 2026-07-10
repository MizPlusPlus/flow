#pragma once
#include "etc_qt_warning_suppression.h"
#include "etc_windows.h"	// must include windows.h before Qt

BEGIN_QT_WARNING_SUPPRESSION

#include <QtCore/QtCore>

#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
#  define EtcQtKeepEmptyParts Qt::KeepEmptyParts
#  define EtcQtSkipEmptyParts Qt::SkipEmptyParts
#else
#  define EtcQtKeepEmptyParts QString::KeepEmptyParts
#  define EtcQtSkipEmptyParts QString::SkipEmptyParts
#endif

END_QT_WARNING_SUPPRESSION
