// ISMouse: the system's mouse (lle's exports), its axes and its buttons.
#ifndef LLE_ISMOUSE_H
#define LLE_ISMOUSE_H

#include "../common/Platform.h"
#include "DirectInput.h"
#include "ErrorSystem.h"
#include "ISDevice.h"
#include "UWideString.h"

class GEWindow;
class UResourceFile;

void ISShutdown(bool);

// What SetMode takes; the names are ours. Relative is how it starts.
enum {
    kISMouseAbsolute = 0,
    kISMouseRelative = 1
};

class LLE_API ISMouse : public ISDevice {
public:
    enum {
        // the entities: three axes, then the buttons
        kAxisCount = 3,
        kButtonCount = 4,
        kEntityCount = kAxisCount + kButtonCount,
        kEventCount = 256       // DirectInput keeps so many between two refreshes
    };

    virtual S32 GetEntity(U32 index, ISEntity *&entity) const;
    virtual U32 GetEntityCount() const { return mEntityCount; }
    virtual U32 GetFirstDigitalEntity() const { return mFirstDigitalEntity; }
    virtual void Refresh();
    virtual void Resume();
    virtual S32 SetMode(U32 mode);
    virtual void Suspend();

    bool GetShouldUpdate()
    {
        return mShouldUpdate || mButtons[0] != mLastButtons[0] || mButtons[1] != mLastButtons[1]
            || mButtons[2] != mLastButtons[2] || mButtons[3] != mLastButtons[3] || mCurrentStatus->lX != 0
            || mCurrentStatus->lY != 0 || mCurrentStatus->lZ != 0;
    }
    void RefreshXY();           // the axes alone, between two refreshes
    // without it the mouse says it never moves
    void SetUseBufferedMovement(bool use) { mUseBufferedMovement = use; }

private:
    friend class ISMouseButton;
    friend LLE_API S32 ISInitialize(HINSTANCE, GEWindow *, UResourceFile *, U32, U32);
    friend void ISShutdown(bool);

    ISMouse(IDirectInputDeviceA *device, HWND window, const UString &name);
    virtual ~ISMouse();

    DIMOUSESTATE *GetCurrentStatus() { return mCurrentStatus; }
    DIMOUSESTATE *GetLastStatus() { return mLastStatus; }
    void RecomputeCurrentButtonState();

    // how often each button went down or up, as ISKeyboard's keys
    unsigned char mButtons[kButtonCount];
    unsigned char mLastButtons[kButtonCount];
    DIMOUSESTATE mCurrentStatusData;
    DIMOUSESTATE mLastStatusData;
    ISEntity **mEntities;       // 0 for what the mouse doesn't have
    IDirectInputDeviceA *mDevice;
    DIMOUSESTATE *mCurrentStatus;
    DIMOUSESTATE *mLastStatus;
    HWND mWindow;
    U32 mEntityCount;
    U32 mFirstDigitalEntity;
    bool mShouldUpdate;         // something happened at the last refresh
    bool mUseBufferedMovement;
};

class LLE_API ISMouseAxis : public ISEntity {
public:
    virtual S32 GetDirectionNames(UString &, UString &) const { return kErrorFailed; }
    virtual const UWideString &GetName() const { return mName; }
    virtual S32 GetNormalizedValue() const { return *mValue / mGranularity; }
    virtual S32 GetValue() const { return *mValue; }
    virtual bool IsAnalog() const { return true; }
    virtual bool IsCalibrated() const { return true; }
    virtual bool JustDoublePressed() { return false; }
    virtual bool JustPressed() { return false; }
    virtual bool JustUnpressed() { return false; }
    virtual U32 JustPressedAmount() { return 0; }
    virtual U32 JustUnpressedAmount() { return 0; }
    virtual bool NeedsCalibration() const { return false; }
    virtual S32 SetCalibration(ISCalibration &) { return kErrorFailed; }
    virtual S32 SetMode(U32) { return kErrorFailed; }

private:
    friend class ISMouse;

    ISMouseAxis(const UWideString &name, long *value, long &granularity);
    virtual ~ISMouseAxis();

protected:
    virtual void CheckForDoublePress() {}

private:
    UWideString mName;
    long *mValue;               // in the mouse
    long mGranularity;          // the smallest change: 120 for a notch of the wheel
};

class LLE_API ISMouseButton : public ISEntity {
public:
    virtual S32 GetDirectionNames(UString &, UString &) const { return kErrorFailed; }
    virtual const UWideString &GetName() const { return mName; }
    virtual S32 GetNormalizedValue() const { return GetValue() != 0 ? 0x7fff : 0; }
    virtual S32 GetValue() const { return mMouse->mButtons[mIndex] & 1; }
    virtual bool IsAnalog() const { return false; }
    virtual bool IsCalibrated() const { return false; }
    virtual bool JustDoublePressed() { return mJustDoublePressed; }
    virtual bool JustPressed() { return JustPressedAmount() > 0; }
    virtual bool JustUnpressed() { return JustUnpressedAmount() > 0; }
    virtual U32 JustPressedAmount()
    {
        unsigned char current = mMouse->mButtons[mIndex];
        unsigned char changes = current - mMouse->mLastButtons[mIndex];
        if ((changes & 1) == 0)
            return changes / 2;
        if (current & 1)
            return (changes - 1) / 2 + 1;
        return (changes - 1) / 2;
    }
    virtual U32 JustUnpressedAmount()
    {
        unsigned char current = mMouse->mButtons[mIndex];
        unsigned char changes = current - mMouse->mLastButtons[mIndex];
        if ((changes & 1) == 0)
            return changes / 2;
        if ((current & 1) == 0)
            return (changes - 1) / 2 + 1;
        return (changes - 1) / 2;
    }
    virtual bool NeedsCalibration() const { return false; }
    virtual S32 SetCalibration(ISCalibration &) { return kErrorFailed; }
    virtual S32 SetMode(U32) { return kErrorFailed; }

private:
    friend class ISMouse;

    ISMouseButton(ISMouse *mouse, U32 index, const UWideString &name);
    virtual ~ISMouseButton();

protected:
    virtual void CheckForDoublePress();

private:
    UWideString mName;
    ISMouse *mMouse;
    U32 mIndex;                 // among the buttons
    U32 mPressTime;             // 0 after a double press
    bool mJustDoublePressed;
};

ASSERT_SIZE(ISMouse, 0x60);
ASSERT_SIZE(ISMouseAxis, 0x20);
ASSERT_SIZE(ISMouseButton, 0x28);

#endif
