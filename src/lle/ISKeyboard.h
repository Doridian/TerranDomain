// ISKeyboard: the system's keyboard (lle's exports).
#ifndef LLE_ISKEYBOARD_H
#define LLE_ISKEYBOARD_H

#include "../common/Platform.h"
#include "ISDevice.h"

class GEWindow;
class UResourceFile;
struct IDirectInputDeviceA;

void ISShutdown(bool);

// What GetModifierState gives; the names are ours.
enum {
    kISShift = 1,
    kISControl = 2,
    kISAlt = 4
};

class LLE_API ISKeyboard : public ISDevice {
public:
    enum {
        kKeyCount = 256,        // DirectInput's codes, and after them ours
        kNamedKeyCount = 121,
        kEventCount = 256,      // DirectInput keeps so many between two refreshes

        kControlKey = 0xe0,     // our keys: the left or the right one
        kShiftKey = 0xe1,
        kAltKey = 0xe2
    };

    virtual S32 GetEntity(U32 index, ISEntity *&entity) const;     // the index is the key's code
    virtual U32 GetEntityCount() const { return mEntityCount; }
    virtual U32 GetFirstDigitalEntity() const { return mFirstDigitalEntity; }
    virtual void Refresh();
    virtual void Resume();
    virtual S32 SetMode(U32) { return 9; }
    virtual void Suspend();

    static U32 ComputeModifierState(U32 key)
    {
        U32 state = 0;
        if (key == 0x2a || key == 0x36 || key == kShiftKey)
            state = kISShift;
        if (key == 0x38 || key == 0xb8 || key == kAltKey)
            state |= kISAlt;
        if (key == 0x1d || key == 0x9d || key == kControlKey)
            state |= kISControl;
        return state;
    }
    U32 GetModifierState() { return mModifierState; }
    S32 GetNumberOfKeysDown() { return mKeysDown; }
    bool GetShouldUpdate() { return mShouldUpdate || GetNumberOfKeysDown() > 0 || mLastKeysDown > 0; }

private:
    friend class ISKey;
    friend LLE_API S32 ISInitialize(HINSTANCE, GEWindow *, UResourceFile *, U32, U32);
    friend void ISShutdown(bool);

    ISKeyboard(IDirectInputDeviceA *device, const UString &name, UResourceFile *resources, U32 firstKeyName);
    virtual ~ISKeyboard();

    unsigned char *GetCurrentStatus() const { return mCurrentStatus; }
    unsigned char *GetLastStatus() const { return mLastStatus; }
    void RecomputeCurrentKeyState();

    IDirectInputDeviceA *mDevice;
    ISEntity **mEntities;       // 0 for codes without a key
    // How often each key went down or up: it's down when that's odd. The
    // difference between the two is what happened since the last refresh.
    unsigned char *mCurrentStatus;
    unsigned char *mLastStatus;
    U32 mModifierState;
    U32 mEntityCount;
    U32 mFirstDigitalEntity;
    S32 mKeysDown;
    S32 mLastKeysDown;
    unsigned char mCurrentStatusData[kKeyCount];
    unsigned char mLastStatusData[kKeyCount];
    bool mShouldUpdate;         // something happened at the last refresh
};

ASSERT_SIZE(ISKeyboard, 0x240);

#endif
