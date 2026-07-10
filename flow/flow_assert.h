#pragma once
namespace flow
{
bool LogAssertFail(const char* exp, const char* desc, const char* file, int line, const char* func);
}  // namespace flow

#define FLOWASSERT(exp)                                                 \
  {                                                                     \
    if (!(exp))                                                         \
      flow::LogAssertFail(#exp, nullptr, __FILE__, __LINE__, __func__); \
  }
// ex: FLOWASSERT(ptr != nullptr)

#define FLOWASSERT_TEXT(exp, text)                                   \
  {                                                                  \
    if (!(exp))                                                      \
      flow::LogAssertFail(#exp, text, __FILE__, __LINE__, __func__); \
  }
// ex: FLOWASSERT_TEXT(index >= 0, "invalid menu option!")

#define FLOWASSERTFAIL(text)                                          \
  {                                                                   \
    flow::LogAssertFail(nullptr, text, __FILE__, __LINE__, __func__); \
  }
// ex: FLOWASSERTFAIL("invalid menu option")

#define FLOWVERIFY(exp) ((exp) ? true : flow::LogAssertFail(#exp, nullptr, __FILE__, __LINE__, __func__))
// ex: if( FLOWVERIFY(size>0) ) { /* do something */ }

#define FLOWVERIFY_TEXT(exp, text) ((exp) ? true : flow::LogAssertFail(#exp, text, __FILE__, __LINE__, __func__))
// ex: if( FLOWVERIFY_TEXT(width>0,"invalid drawing rectangle!") ) { /* do something */ }

#define FLOWCOMPILETIMEASSERT(unique_name, exp) static_assert(exp, #unique_name)
// ex: FLOWCOMPILETIMEASSERT(int_test, sizeof(int)==4)
