// The Direct3D 7 plug-ins: what one exports besides its classes (PIMModule.h),
// its one renderer, and the monitors' functions that Windows 95 doesn't have.
// "DX7HRDisplay.dll" and, with DX7_TNL, "DX7HRTnLDisplay.dll" (src/dx7tnl/):
// all that differs between them is here and in the second one's class.
#ifdef DX7_TNL
#include "../dx7tnl/DX7TnLRasterizer.h"
#define RASTERIZER DX7TnLRasterizer
#define RASTERIZER_NAME "Direct3D Hardware TnL"
#else
#include "DX7Rasterizer.h"
#define RASTERIZER DX7Rasterizer
#define RASTERIZER_NAME "Direct3D"
#endif
#include "MonitorInfo.h"

#include "../lle/ErrorSystem.h"
#include "../lle/PIMModule.h"
#include "../lle/UShutdown.h"
#include "../lle/UString.h"

#define EXPORT extern "C" __declspec(dllexport)

typedef BOOL (WINAPI *GetMonitorInfoFunction)(HMONITOR__ *monitor, MonitorInfo *info);

const GUID IID_IDirect3DHALDevice = {0x84e63de0, 0x46aa, 0x11cf, {0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e}};
const GUID IID_IDirect3D7 = {0xf5049e77, 0x4861, 0x11d2, {0xa4, 0x07, 0x00, 0xa0, 0xc9, 0x06, 0x29, 0xa8}};
const GUID IID_IDirectDraw7 = {0x15e65ec0, 0x3b9c, 0x11d2, {0xb9, 0x2f, 0x00, 0x60, 0x97, 0x97, 0xea, 0x5b}};

static GetMonitorInfoFunction sGetMonitorInfo;

static UString sName(RASTERIZER_NAME);
static RASTERIZER sDX7Rasterizer(sName);
static U32 sType = 'rast';
static RASTERIZER *sRasterizer = &sDX7Rasterizer;

#pragma optimize("", off)

bool GetInfoOfMonitor(HMONITOR__ *monitor, MonitorInfo *info)
{
    BOOL result;
    if (monitor != NULL)
        result = sGetMonitorInfo(monitor, info);
    else
        result = FALSE;
    return result == TRUE;
}

void FindMonitorFunctions(U32 osType)
{
    if (osType == kOSWindows98 || osType == kOSWindows2000) {
        HMODULE user = GetModuleHandleA("USER32.DLL");
        sGetMonitorInfo = (GetMonitorInfoFunction)GetProcAddress(user, "GetMonitorInfoA");
    }
}

#pragma optimize("", on)

BOOL WINAPI DllMain(HINSTANCE, DWORD, void *)
{
    return TRUE;
}

EXPORT const UString &PIMGetName()
{
    return sName;
}

EXPORT U32 PIMGetType()
{
    return sType;
}

EXPORT bool PIMIsValid()
{
    bool result;
    if (sRasterizer->Activate() == keseOK && sRasterizer->GetScreenCount() > 0)
        result = true;
    else
        result = false;
    sRasterizer->Deactivate();
    return result;
}

EXPORT GERasterizer *RPIMGetRasterizer()
{
    return sRasterizer;
}
