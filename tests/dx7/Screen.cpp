// A monitor's modes, of a DirectDraw that writes down what it's asked and knows no more than the test says.
#define private public
#define protected public
#include "../difftest/Difftest.h"

#include "../../src/dx7/DX7Screen.h"
#include "../../src/lle/UString.h"

#include <string.h>

enum {                                          // of IDirectDraw7
    kRelease = 2,
    kEnumDisplayModes = 8,
    kGetCaps = 11,
    kGetDisplayMode = 12,
    kSetCooperativeLevel = 20
};
enum { kMostModes = 6 };

struct DirectDraw {
    void **mFunctions;
};

static Test *sTest;
static void *sFunctions[32];
static DirectDraw sDirectDraw = { sFunctions };
static DDSURFACEDESC2 sModes[kMostModes];
static U32 sModeCount;
static DDSURFACEDESC2 sNow;

static bool IsClear(const void *data, U32 size)
{
    for (U32 i = 0; i < size; i++)
        if (((const char *)data)[i] != 0)
            return false;
    return true;
}
static ULONG WINAPI Release_(DirectDraw *)
{
    sTest->Put("Release");
    return 0;
}
static HRESULT WINAPI GetCaps_(DirectDraw *, DDCAPS7 *caps, DDCAPS7 *softwareCaps)
{
    sTest->Put("GetCaps");
    sTest->Put(caps->dwSize);
    sTest->Put(IsClear((char *)caps + 4, sizeof(*caps) - 4));
    sTest->Put(softwareCaps == NULL);
    caps->dwFXCaps = sTest->Random();
    return DD_OK;
}
static HRESULT WINAPI EnumDisplayModes_(DirectDraw *, DWORD flags, DDSURFACEDESC2 *wanted, void *context,
                                        HRESULT(WINAPI *each)(DDSURFACEDESC2 *, void *))
{
    sTest->Put("EnumDisplayModes");
    sTest->Put(flags);
    sTest->Put(wanted == NULL);
    for (U32 i = 0; i < sModeCount; i++)
        sTest->Put((U32)each(&sModes[i], context));
    return DD_OK;
}
static HRESULT WINAPI GetDisplayMode_(DirectDraw *, DDSURFACEDESC2 *mode)
{
    sTest->Put("GetDisplayMode");
    sTest->Put(mode->dwSize);
    sTest->Put(IsClear((char *)mode + 4, sizeof(*mode) - 4));
    *mode = sNow;
    return DD_OK;
}
// the test for 32 bits ends here, if its window could be made at all
static HRESULT WINAPI SetCooperativeLevel_(DirectDraw *, HWND, DWORD) { return DDERR_GENERIC; }
static void WrongFunction() { sTest->Put("another function"); }

static void MakeMode(Test &t, DDSURFACEDESC2 &mode)
{
    memset(&mode, 0, sizeof mode);
    mode.dwWidth = t.Random(1, 2);
    mode.dwHeight = t.Random(3, 4);
    mode.dwRefreshRate = t.Random(5, 9);
    mode.ddpfPixelFormat.dwRGBBitCount = t.Random(1, 2) * 16;
}

DIFFTEST(MakeScreen, "??0DX7Screen@@AAE@PAUHMONITOR__@@PAUIDirectDraw7@@ABVUString@@_N3@Z")
{
    void (DX7Screen::*construct)(HMONITOR__ *, IDirectDraw7 *, const UString &, bool, bool);
    void (DX7Screen::*destruct)();
    U32 i;

    t.Function(construct);
    t.Find("??1DX7Screen@@EAE@XZ", destruct);
    sTest = &t;
    for (i = 0; i < sizeof(sFunctions) / sizeof(sFunctions[0]); i++)
        sFunctions[i] = (void *)WrongFunction;
    sFunctions[kRelease] = (void *)Release_;
    sFunctions[kGetCaps] = (void *)GetCaps_;
    sFunctions[kEnumDisplayModes] = (void *)EnumDisplayModes_;
    sFunctions[kGetDisplayMode] = (void *)GetDisplayMode_;
    sFunctions[kSetCooperativeLevel] = (void *)SetCooperativeLevel_;

    while (t.Case(60)) {
        U32 memory[sizeof(DX7Screen) / 4];
        DX7Screen *screen = (DX7Screen *)memory;

        memset(memory, 0xcd, sizeof memory);
        sModeCount = t.Random(0, kMostModes);
        for (i = 0; i < sModeCount; i++)
            MakeMode(t, sModes[i]);
        MakeMode(t, sNow);
        (screen->*construct)((HMONITOR__ *)t.Random(), (IDirectDraw7 *)&sDirectDraw, UString("a screen"), t.OneIn(2), t.OneIn(2));

        t.Put(screen->mModes.size());
        for (i = 0; i < screen->mModes.size(); i++)
            t.Put(&screen->mModes[i], sizeof(GEVideoMode));
        t.Put(&screen->mDesktopRectangle, sizeof screen->mDesktopRectangle);
        t.Put((const char *)*screen->mName);
        t.Put(screen->mDirectDraw == (IDirectDraw7 *)&sDirectDraw);
        t.Put((U32)screen->mMonitor);
        t.Put(screen->mCurrentMode);
        t.Put(&screen->mIsAttachedToDesktop, 7);
        (screen->*destruct)();
    }
}
