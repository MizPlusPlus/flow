#pragma once
#include "etc_qt_core.h"
#include "etc_qt_gui.h"

#include <vector>
#include <unordered_set>

namespace flow
{
class LogCallbacks;

class Log
{
public:
  struct Msg
  {
    uint64_t timestamp = 0;
    QtMsgType type = QtInfoMsg;
    uint32_t color = 0;
    QString author;
    QString text;
  };

  typedef std::vector<Msg> Q;

  void Subscribe(LogCallbacks* callbacks);
  void Unsubscribe(LogCallbacks* callbacks);
  void Tick();
  void Add(QtMsgType type, const QString& author, const QString& text, const QColor& color = QColor());
  bool GetDebug();
  void SetDebug(bool b);

  static QString TypeToText(QtMsgType type);
  static QColor TypeToColor(QtMsgType type);
  static QString MsgToText(const Msg& msg);

  // convenience
  void AddDebug(const QString& author, const QString& text, const QColor& color = QColor()) { Add(QtDebugMsg, author, text, color); }
  void AddWarning(const QString& author, const QString& text, const QColor& color = QColor()) { Add(QtWarningMsg, author, text, color); }
  void AddCritical(const QString& author, const QString& text, const QColor& color = QColor()) { Add(QtCriticalMsg, author, text, color); }
  void AddInfo(const QString& author, const QString& text, const QColor& color = QColor()) { Add(QtInfoMsg, author, text, color); }

private:
  typedef std::unordered_set<LogCallbacks*> CallbackList;

  QMutex callbacks_mutex_;
  CallbackList callbacks_;

  QMutex q_mutex_;
  Q q_;
  Q reusable_q_;
  bool debug_ = false;
};

class LogCallbacks
{
public:
  virtual void LogCallback_Messages(const Log::Q& q);
};
}  // namespace flow
