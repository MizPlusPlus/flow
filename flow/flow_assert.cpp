#include "flow_assert.h"

#if !defined(NDEBUG) || defined(_DEBUG) || defined(DEBUG)
#include <assert.h>
#endif

#include "etc_windows.h"

#include "flow_leak_detector.h"

namespace flow
{
bool LogAssertFail(const char* /*exp*/, const char* /*desc*/, const char* /*file*/, int /*line*/, const char* /*func*/)
{
  // TODO: log

  // clang-format off
  #if !defined(NDEBUG) || defined(_DEBUG) || defined(DEBUG)
    #if defined(_MSC_VER)
      if (IsDebuggerPresent())
        __debugbreak();
      else
        assert(false);
    #elif defined(__clang__)
      #if __has_builtin(__builtin_debugtrap)
        __builtin_debugtrap();
      #else
        assert(false);
      #endif
    #else
      assert(false);
    #endif
  #endif
  // clang-format on

  return false;  // always false for VERIFY fails
}
}  // namespace flow
