#include "InputSystem.h"

#include "DirectInput.h"
#include "ErrorSystem.h"
#include "GEWindow.h"
#include "ISKeyboard.h"
#include "ISMouse.h"
#include "UShutdown.h"

U32 gDoublePressTimeDelta = 250;
ISKeyboard *gISKeyboard;
ISMouse *gISMouse;

static IDirectInput *sDirectInput;

S32 ISInitialize(HINSTANCE instance, GEWindow *window, UResourceFile *resources, U32 firstKeyName,
                 U32 doublePressTimeDelta)
{
    HWND handle = window->GetOSRepresentation();
    S32 result = keseOK;
    IDirectInputDevice *keyboard = NULL;
    IDirectInputDevice *mouse = NULL;
    DIPROPDWORD property;

    gDoublePressTimeDelta = doublePressTimeDelta;
    URegisterShutdown(ISShutdown);
    if (DirectInputCreate(instance, DIRECTINPUT_VERSION, &sDirectInput, NULL) == DI_OK) {
        if (sDirectInput->CreateDevice(GUID_SysKeyboard, &keyboard, NULL) == DI_OK
            && keyboard->SetDataFormat(&c_dfDIKeyboard) == DI_OK
            && keyboard->SetCooperativeLevel(handle, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) == DI_OK) {
            property.diph.dwSize = sizeof(property);
            property.diph.dwHeaderSize = sizeof(property.diph);
            property.diph.dwObj = 0;
            property.diph.dwHow = DIPH_DEVICE;
            property.dwData = ISKeyboard::kEventCount;
            if (keyboard->SetProperty(DIPROP_BUFFERSIZE, &property.diph) == DI_OK)
                gISKeyboard = new ISKeyboard(keyboard, "System Keyboard", resources, firstKeyName);
            else
                result = kErrorNative;
        } else
            result = kErrorNative;
        if (sDirectInput->CreateDevice(GUID_SysMouse, &mouse, NULL) == DI_OK
            && mouse->SetDataFormat(&c_dfDIMouse) == DI_OK
            && mouse->SetCooperativeLevel(handle, DISCL_EXCLUSIVE | DISCL_FOREGROUND) == DI_OK) {
            property.diph.dwSize = sizeof(property);
            property.diph.dwHeaderSize = sizeof(property.diph);
            property.diph.dwObj = 0;
            property.diph.dwHow = DIPH_DEVICE;
            property.dwData = ISMouse::kEventCount;
            mouse->SetProperty(DIPROP_BUFFERSIZE, &property.diph);
            gISMouse = new ISMouse(mouse, handle, "System Mouse");
        } else
            result = kErrorNative;
    } else
        result = kErrorNative;
    return result;
}

void ISSetDoublePressTimeDelta(U32 milliseconds)
{
    gDoublePressTimeDelta = milliseconds;
}

void ISShutdown(bool)
{
    if (gISMouse != NULL) {
        gISMouse->Suspend();
        gISMouse->mDevice->Release();
        delete gISMouse;
        gISMouse = NULL;
    }
    if (gISKeyboard != NULL) {
        gISKeyboard->Suspend();
        gISKeyboard->mDevice->Release();
        delete gISKeyboard;
        gISKeyboard = NULL;
    }
    if (sDirectInput != NULL)
        sDirectInput->Release();
}
