#pragma once

#if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(WINAPI_FAMILY)

#ifndef NOMINMAX
#define NOMINMAX 1    // suppress some conflicting definitions in the Windows headers
#endif

#ifndef _WINSOCKAPI_
#define _WINSOCKAPI_  // prevent winsock.h include
#endif

#include <windows.h>

#endif
