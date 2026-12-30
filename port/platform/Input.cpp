// DirectInput's keyboard and mouse, for src/lle's IS classes, from what the window tells (Input.h).
#include <deque>
#include <mutex>

#include <dinput.h>
#include <mmsystem.h>

#include "Input.h"

const DIDATAFORMAT c_dfDIKeyboard = {}, c_dfDIMouse = {};
const GUID GUID_SysKeyboard = { 1 }, GUID_SysMouse = { 2 };

static const HRESULT kNoInterface = (HRESULT)0x80004002;
static const size_t kMostEvents = 64;                       // the engine reads as many at once; older ones go

void (*gPlatformPump)();

static std::mutex gAccess;                                  // all below
static std::deque<DIDEVICEOBJECTDATA> gKeyEvents, gMouseEvents;
static unsigned char gKeys[256];
static DIMOUSESTATE gMouse;
static float gPointer[2];
static bool gHasPointer, gIsHeld;

static void Add(std::deque<DIDEVICEOBJECTDATA> &events, DWORD object, DWORD data)
{
    static DWORD sSequence;
    if (events.size() == kMostEvents)
        events.pop_front();
    DIDEVICEOBJECTDATA event = { object, data, timeGetTime(), sSequence++ };
    events.push_back(event);
}

void InputKey(DWORD key, bool isDown)
{
    std::lock_guard<std::mutex> lock(gAccess);
    if (key > 255 || (gKeys[key] != 0) == isDown)           // a held key doesn't repeat
        return;
    gKeys[key] = isDown ? 0x80 : 0;
    Add(gKeyEvents, key, gKeys[key]);
}

void InputButton(DWORD button, bool isDown)
{
    std::lock_guard<std::mutex> lock(gAccess);
    if (button > 3 || (gMouse.rgbButtons[button] != 0) == isDown)
        return;
    gMouse.rgbButtons[button] = isDown ? 0x80 : 0;
    Add(gMouseEvents, DIMOFS_BUTTON0 + button, gMouse.rgbButtons[button]);
}

void InputWheel(LONG by)
{
    std::lock_guard<std::mutex> lock(gAccess);
    Add(gMouseEvents, DIMOFS_Z, by);
}

void InputMove(LONG x, LONG y)
{
    std::lock_guard<std::mutex> lock(gAccess);
    gMouse.lX += x;
    gMouse.lY += y;
    // one of each is enough, as the engine reads how far it is from the state, but it wants to be woken
    if (gMouseEvents.empty() || gMouseEvents.back().dwOfs != DIMOFS_X)
        Add(gMouseEvents, DIMOFS_X, x);
}

void InputReleaseAll()
{
    for (DWORD i = 0; i < 256; i++)
        InputKey(i, false);
    for (DWORD i = 0; i < 4; i++)
        InputButton(i, false);
}

void InputSetPointer(float x, float y)
{
    std::lock_guard<std::mutex> lock(gAccess);
    gPointer[0] = x;
    gPointer[1] = y;
    gHasPointer = true;
}

bool InputGetPointer(float &x, float &y)
{
    std::lock_guard<std::mutex> lock(gAccess);
    x = gPointer[0];
    y = gPointer[1];
    return gHasPointer;
}

void InputHoldPointer(bool isHeld)
{
    std::lock_guard<std::mutex> lock(gAccess);
    gIsHeld = isHeld;
}

bool InputIsPointerHeld()
{
    std::lock_guard<std::mutex> lock(gAccess);
    return gIsHeld;
}

class Device : public IDirectInputDeviceA {
public:
    Device(bool isMouse) : mIsMouse(isMouse) {}
    virtual HRESULT QueryInterface(REFIID, void **) { return kNoInterface; }
    virtual ULONG AddRef() { return 1; }
    virtual ULONG Release() { return 1; }
    virtual HRESULT GetCapabilities(void *) { return DI_OK; }
    virtual HRESULT EnumObjects(void *, void *, DWORD) { return DI_OK; }
    virtual HRESULT GetProperty(REFGUID, DIPROPHEADER *property)
    {
        ((DIPROPDWORD *)property)->dwData = 1;
        return DI_OK;
    }
    virtual HRESULT SetProperty(REFGUID, const DIPROPHEADER *) { return DI_OK; }
    virtual HRESULT Acquire() { return DI_OK; }
    virtual HRESULT Unacquire() { return DI_OK; }
    virtual HRESULT GetDeviceState(DWORD size, void *state)
    {
        std::lock_guard<std::mutex> lock(gAccess);
        memset(state, 0, size);
        if (mIsMouse) {
            memcpy(state, &gMouse, min(size, (DWORD)sizeof(gMouse)));
            gMouse.lX = gMouse.lY = 0;                      // since the last time
        } else
            memcpy(state, gKeys, min(size, (DWORD)sizeof(gKeys)));
        return DI_OK;
    }
    // without a place for them, they're only taken away
    virtual HRESULT GetDeviceData(DWORD, DIDEVICEOBJECTDATA *events, DWORD *count, DWORD)
    {
        std::lock_guard<std::mutex> lock(gAccess);
        std::deque<DIDEVICEOBJECTDATA> &from = mIsMouse ? gMouseEvents : gKeyEvents;
        DWORD most = *count;
        for (*count = 0; *count < most && !from.empty(); ++*count) {
            if (events != NULL)
                events[*count] = from.front();
            from.pop_front();
        }
        return DI_OK;
    }
    virtual HRESULT SetDataFormat(const DIDATAFORMAT *) { return DI_OK; }
    virtual HRESULT SetEventNotification(HANDLE) { return DI_OK; }
    virtual HRESULT SetCooperativeLevel(HWND, DWORD) { return DI_OK; }
    virtual HRESULT GetObjectInfo(DIDEVICEOBJECTINSTANCE *, DWORD object, DWORD)
    {
        return object == DIMOFS_BUTTON3 ? DIERR_OBJECTNOTFOUND : DI_OK;
    }

private:
    bool mIsMouse;
};

class Input : public IDirectInputA {
public:
    virtual HRESULT QueryInterface(REFIID, void **) { return kNoInterface; }
    virtual ULONG AddRef() { return 1; }
    virtual ULONG Release() { return 1; }
    virtual HRESULT CreateDevice(REFGUID kind, IDirectInputDeviceA **device, IUnknown *)
    {
        *device = new Device(memcmp(&kind, &GUID_SysMouse, sizeof(kind)) == 0);
        return DI_OK;
    }
};

extern "C" HRESULT DirectInputCreate(HINSTANCE, DWORD, IDirectInput **input, IUnknown *)
{
    static Input sInput;
    *input = &sInput;
    return DI_OK;
}
