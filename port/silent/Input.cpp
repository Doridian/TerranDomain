// A keyboard and a mouse that nobody touches, for src/lle's IS classes.
#include <dinput.h>

const DIDATAFORMAT c_dfDIKeyboard = {}, c_dfDIMouse = {};
const GUID GUID_SysKeyboard = {}, GUID_SysMouse = {};

static const HRESULT kNoInterface = (HRESULT)0x80004002;

class SilentDevice : public IDirectInputDeviceA {
public:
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
        memset(state, 0, size);
        return DI_OK;
    }
    virtual HRESULT GetDeviceData(DWORD, DIDEVICEOBJECTDATA *, DWORD *count, DWORD)
    {
        *count = 0;
        return DI_OK;
    }
    virtual HRESULT SetDataFormat(const DIDATAFORMAT *) { return DI_OK; }
    virtual HRESULT SetEventNotification(HANDLE) { return DI_OK; }
    virtual HRESULT SetCooperativeLevel(HWND, DWORD) { return DI_OK; }
    virtual HRESULT GetObjectInfo(DIDEVICEOBJECTINSTANCE *, DWORD object, DWORD)
    {
        return object == DIMOFS_BUTTON3 ? DIERR_OBJECTNOTFOUND : DI_OK;
    }
};

class SilentInput : public IDirectInputA {
public:
    virtual HRESULT QueryInterface(REFIID, void **) { return kNoInterface; }
    virtual ULONG AddRef() { return 1; }
    virtual ULONG Release() { return 1; }
    virtual HRESULT CreateDevice(REFGUID, IDirectInputDeviceA **device, IUnknown *)
    {
        *device = new SilentDevice;
        return DI_OK;
    }
};

extern "C" HRESULT DirectInputCreate(HINSTANCE, DWORD, IDirectInput **input, IUnknown *)
{
    static SilentInput sInput;
    *input = &sInput;
    return DI_OK;
}
