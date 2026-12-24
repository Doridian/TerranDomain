#include "ISMouse.h"

#include <string.h>

ISMouse::ISMouse(IDirectInputDeviceA *device, HWND window, const UString &name) : ISDevice(name)
{
    DIDEVICEOBJECTINSTANCE info;
    DIPROPDWORD granularity;

    mCurrentStatus = &mCurrentStatusData;
    mLastStatus = &mLastStatusData;
    memset(&mCurrentStatusData, 0, sizeof(mCurrentStatusData));
    memset(&mLastStatusData, 0, sizeof(mLastStatusData));
    mDevice = device;
    mWindow = window;
    mUseBufferedMovement = true;
    Resume();
    mEntities = new ISEntity *[kEntityCount];
    memset(mEntities, 0, kEntityCount * sizeof(ISEntity *));
    memset(mButtons, 0, sizeof(mButtons));
    memset(mLastButtons, 0, sizeof(mLastButtons));
    mShouldUpdate = false;
    granularity.diph.dwSize = sizeof(granularity);
    granularity.diph.dwHeaderSize = sizeof(granularity.diph);
    granularity.diph.dwHow = DIPH_BYOFFSET;
    info.dwSize = sizeof(info);
    if (mDevice->GetObjectInfo(&info, DIMOFS_X, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND) {
        granularity.diph.dwObj = DIMOFS_X;
        mDevice->GetProperty(DIPROP_GRANULARITY, &granularity.diph);
        mEntities[0] = new ISMouseAxis("X Axis", &mCurrentStatusData.lX, (long &)granularity.dwData);
    }
    if (mDevice->GetObjectInfo(&info, DIMOFS_Y, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND) {
        granularity.diph.dwObj = DIMOFS_Y;
        mDevice->GetProperty(DIPROP_GRANULARITY, &granularity.diph);
        mEntities[1] = new ISMouseAxis("Y Axis", &mCurrentStatusData.lY, (long &)granularity.dwData);
    }
    if (mDevice->GetObjectInfo(&info, DIMOFS_Z, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND) {
        granularity.diph.dwObj = DIMOFS_Z;
        mDevice->GetProperty(DIPROP_GRANULARITY, &granularity.diph);
        mEntities[2] = new ISMouseAxis("Z Axis", &mCurrentStatusData.lZ, (long &)granularity.dwData);
    }
    if (mDevice->GetObjectInfo(&info, DIMOFS_BUTTON0, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND)
        mEntities[kAxisCount] = new ISMouseButton(this, 0, "Left button");
    if (mDevice->GetObjectInfo(&info, DIMOFS_BUTTON1, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND)
        mEntities[kAxisCount + 1] = new ISMouseButton(this, 1, "Right button");
    if (mDevice->GetObjectInfo(&info, DIMOFS_BUTTON2, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND)
        mEntities[kAxisCount + 2] = new ISMouseButton(this, 2, "Middle button");
    if (mDevice->GetObjectInfo(&info, DIMOFS_BUTTON3, DIPH_BYOFFSET) != DIERR_OBJECTNOTFOUND)
        mEntities[kAxisCount + 3] = new ISMouseButton(this, 3, "Other button");
    mEntityCount = kEntityCount;
    mFirstDigitalEntity = kAxisCount;
    Suspend();
}

ISMouse::~ISMouse()
{
    for (U32 i = 0; i < mEntityCount; i++)
        delete mEntities[i];
    delete[] mEntities;
}

S32 ISMouse::GetEntity(U32 index, ISEntity *&entity) const
{
    if (index <= mEntityCount - 1) {
        entity = mEntities[index];
        return entity != NULL ? keseOK : kErrorNotFound;
    }
    entity = NULL;
    return kErrorOutOfRange;
}

void ISMouse::RecomputeCurrentButtonState()
{
    DWORD count = INFINITE;

    mCurrentStatus = &mCurrentStatusData;
    mLastStatus = &mLastStatusData;
    memset(&mCurrentStatusData, 0, sizeof(mCurrentStatusData));
    memset(&mLastStatusData, 0, sizeof(mLastStatusData));
    memset(mButtons, 0, sizeof(mButtons));
    memset(mLastButtons, 0, sizeof(mLastButtons));
    if (mDevice->GetDeviceState(sizeof(DIMOUSESTATE), mCurrentStatus) >= 0) {
        // what's in the buffer is in the state already
        mDevice->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), NULL, &count, 0);
        mButtons[0] = (mCurrentStatus->rgbButtons[0] & 0x80) == 0x80;
        mButtons[1] = (mCurrentStatus->rgbButtons[1] & 0x80) == 0x80;
        mButtons[2] = (mCurrentStatus->rgbButtons[2] & 0x80) == 0x80;
        mButtons[3] = (mCurrentStatus->rgbButtons[3] & 0x80) == 0x80;
        if (!mUseBufferedMovement) {
            mCurrentStatus->lX = 0;
            mCurrentStatus->lY = 0;
            mCurrentStatus->lZ = 0;
        }
        memcpy(mLastButtons, mButtons, sizeof(mLastButtons));
        memcpy(mLastStatus, mCurrentStatus, sizeof(DIMOUSESTATE));
    }
}

void ISMouse::Refresh()
{
    DIDEVICEOBJECTDATA events[kEventCount];
    DIMOUSESTATE state;
    DWORD count = kEventCount;

    memcpy(mLastStatus, mCurrentStatus, sizeof(DIMOUSESTATE));
    memcpy(mLastButtons, mButtons, sizeof(mLastButtons));
    HRESULT result = mDevice->GetDeviceData(sizeof(events[0]), events, &count, 0);
    mCurrentStatus->lX = 0;
    mCurrentStatus->lY = 0;
    mCurrentStatus->lZ = 0;
    mShouldUpdate = false;
    if (result >= 0 && count > 0) {
        mShouldUpdate = true;
        if (result == DI_BUFFEROVERFLOW)
            RecomputeCurrentButtonState();
        else {
            if (mDevice->GetDeviceState(sizeof(state), &state) >= 0) {
                mCurrentStatus->lX = state.lX;
                mCurrentStatus->lY = state.lY;
            }
            for (U32 i = 0; i < count; i++) {
                S32 data = (S32)events[i].dwData;
                switch (events[i].dwOfs) {
                case DIMOFS_BUTTON3:
                    mCurrentStatus->rgbButtons[3] = (BYTE)data;
                    if (((data & 0x80) == 0x80 && (mButtons[3] & 1) == 0)
                        || (data == 0 && (mButtons[3] & 1)))
                        mButtons[3]++;
                    break;
                case DIMOFS_BUTTON2:
                    mCurrentStatus->rgbButtons[2] = (BYTE)data;
                    if (((data & 0x80) == 0x80 && (mButtons[2] & 1) == 0)
                        || (data == 0 && (mButtons[2] & 1)))
                        mButtons[2]++;
                    break;
                case DIMOFS_BUTTON1:
                    mCurrentStatus->rgbButtons[1] = (BYTE)data;
                    if (((data & 0x80) == 0x80 && (mButtons[1] & 1) == 0)
                        || (data == 0 && (mButtons[1] & 1)))
                        mButtons[1]++;
                    break;
                case DIMOFS_BUTTON0:
                    mCurrentStatus->rgbButtons[0] = (BYTE)data;
                    if (((data & 0x80) == 0x80 && (mButtons[0] & 1) == 0)
                        || (data == 0 && (mButtons[0] & 1)))
                        mButtons[0]++;
                    break;
                case DIMOFS_Z:
                    mCurrentStatus->lZ += data;
                    break;
                }
            }
            if (!mUseBufferedMovement) {
                mCurrentStatus->lX = 0;
                mCurrentStatus->lY = 0;
                mCurrentStatus->lZ = 0;
            }
        }
    }
    for (int i = 0; i < kEntityCount; i++) {
        if (mEntities[i] != NULL)
            mEntities[i]->CheckForDoublePress();
    }
}

void ISMouse::RefreshXY()
{
    DIMOUSESTATE state;

    if (mDevice->GetDeviceState(sizeof(state), &state) >= 0) {
        mCurrentStatus->lX = state.lX;
        mCurrentStatus->lY = state.lY;
    }
    if (!mUseBufferedMovement) {
        mCurrentStatus->lX = 0;
        mCurrentStatus->lY = 0;
    }
}

void ISMouse::Resume()
{
    HRESULT result = mDevice->SetCooperativeLevel(mWindow, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    if (result == DI_OK) {
        result = mDevice->Acquire();
        if (result == DI_OK || result == S_FALSE) {
            mIsSuspended = false;
            RecomputeCurrentButtonState();
            return;
        }
    }
    ESRecordNativeError(result);
}

S32 ISMouse::SetMode(U32 mode)
{
    S32 result = keseOK;

    if (mode == kISMouseAbsolute || mode == kISMouseRelative) {
        DIPROPDWORD property;

        property.diph.dwSize = sizeof(property);
        property.diph.dwHeaderSize = sizeof(property.diph);
        property.diph.dwObj = 0;
        property.diph.dwHow = DIPH_DEVICE;
        property.dwData = mode != kISMouseAbsolute ? DIPROPAXISMODE_REL : DIPROPAXISMODE_ABS;
        mDevice->SetProperty(DIPROP_AXISMODE, &property.diph);
    } else
        result = kErrorFailed;
    return result;
}

void ISMouse::Suspend()
{
    mDevice->Unacquire();
    mIsSuspended = true;
    HRESULT result = mDevice->SetCooperativeLevel(mWindow, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    if (result != DI_OK)
        ESRecordNativeError(result);
}
