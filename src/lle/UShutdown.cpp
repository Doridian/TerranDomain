#include "UShutdown.h"

#include <objbase.h>
#include <stdlib.h>
#include <vector>

static std::vector<void (*)(bool)> sFunctions;
static bool sIsInProgress;

U16 UGetOSLanguage()
{
    return GetUserDefaultLangID();
}

U32 UGetOSType()
{
    U32 version = GetVersion();
    U32 major = LOBYTE(LOWORD(version));
    U32 minor = HIBYTE(LOWORD(version));
    if (version < 0x80000000)
        return major < 5 ? kOSWindowsNT4 : kOSWindows2000;
    if (major < 4)              // Windows 3.1 with Win32s
        return kOSWindowsNT4;
    if (major > 4 || (major == 4 && minor >= 10))
        return kOSWindows98;
    if (major == 4 && minor < 10)
        return kOSWindows95;
    return kOSWindows95;
}

S32 URegisterShutdown(void (*function)(bool))
{
    sFunctions.push_back(function);
    return 0;
}

void UShutdown(bool isNormal, bool isExiting)
{
    sIsInProgress = true;
    while (sFunctions.size() > 0) {
        void (*function)(bool) = sFunctions[sFunctions.size() - 1];
        sFunctions.pop_back();
        function(isNormal);
    }
    if (isExiting) {
        CoUninitialize();
        if (isNormal)
            exit(0);
        abort();
    }
}

bool UShutdownInProgress()
{
    return sIsInProgress;
}
