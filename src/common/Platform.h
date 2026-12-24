// The Win32 API for the files that call it. The port has its own layer, which
// has to give these types and the functions they are used with.
#ifndef COMMON_PLATFORM_H
#define COMMON_PLATFORM_H

#ifdef PORT
struct HINSTANCE__;
typedef void *HANDLE;
typedef HINSTANCE__ *HINSTANCE;
#else
#include <windows.h>
#endif

#endif
