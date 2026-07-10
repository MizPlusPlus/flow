#pragma once
#include <string>

namespace flow
{
class CrashHandler
{
public:
  int RegisterException() { return ++exception_count_; }
  const std::wstring& GetPath() const { return path_; }

  static void Install();
  static void Uninstall();
  static CrashHandler* Singleton() { return singleton_; }

private:
  int exception_count_ = 0;
  std::wstring path_;

  static CrashHandler* singleton_;

  CrashHandler();
  ~CrashHandler();
};
}  // namespace flow
