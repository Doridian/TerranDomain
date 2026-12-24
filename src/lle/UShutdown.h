// What is called when the program ends, and the system it runs on (from lle's
// exports).
#ifndef LLE_USHUTDOWN_H
#define LLE_USHUTDOWN_H

#include "LLEApi.h"

// UGetOSType's; the names are ours. The Windows versions in between count as
// the one before.
enum {
    kOSWindows95 = 1,
    kOSWindows98 = 2,
    kOSWindows2000 = 3,         // and later
    kOSWindowsNT4 = 4           // and before, Windows 3.1 with Win32s too
};

LLE_API U16 UGetOSLanguage();
LLE_API U32 UGetOSType();

LLE_API S32 URegisterShutdown(void (*function)(bool));
// calls what was registered, the last one first
LLE_API void UShutdown(bool isNormal, bool isExiting);
LLE_API bool UShutdownInProgress();

#endif
