#include "ISKeyboard.h"

#include "DirectInput.h"
#include "ErrorSystem.h"
#include "ISKey.h"
#include "UResourceFile.h"

#include <string.h>

ISKeyboard::ISKeyboard(IDirectInputDeviceA *device, const UString &name, UResourceFile *resources, U32 firstKeyName)
    : ISDevice(name)
{
    UWideString keyName;
    U32 codes[kNamedKeyCount] = {
        DIK_ESCAPE, DIK_1, DIK_2, DIK_3, DIK_4, DIK_5, DIK_6, DIK_7, DIK_8, DIK_9, DIK_0, DIK_MINUS, DIK_EQUALS,
        DIK_BACK, DIK_TAB, DIK_Q, DIK_W, DIK_E, DIK_R, DIK_T, DIK_Y, DIK_U, DIK_I, DIK_O, DIK_P, DIK_LBRACKET,
        DIK_RBRACKET, DIK_RETURN, DIK_LCONTROL, DIK_A, DIK_S, DIK_D, DIK_F, DIK_G, DIK_H, DIK_J, DIK_K, DIK_L,
        DIK_SEMICOLON, DIK_APOSTROPHE, DIK_GRAVE, DIK_LSHIFT, DIK_BACKSLASH, DIK_Z, DIK_X, DIK_C, DIK_V, DIK_B,
        DIK_N, DIK_M, DIK_COMMA, DIK_PERIOD, DIK_SLASH, DIK_RSHIFT, DIK_MULTIPLY, DIK_LMENU, DIK_SPACE, DIK_CAPITAL,
        DIK_F1, DIK_F2, DIK_F3, DIK_F4, DIK_F5, DIK_F6, DIK_F7, DIK_F8, DIK_F9, DIK_F10, DIK_NUMLOCK, DIK_SCROLL,
        DIK_NUMPAD7, DIK_NUMPAD8, DIK_NUMPAD9, DIK_SUBTRACT, DIK_NUMPAD4, DIK_NUMPAD5, DIK_NUMPAD6, DIK_ADD,
        DIK_NUMPAD1, DIK_NUMPAD2, DIK_NUMPAD3, DIK_NUMPAD0, DIK_DECIMAL, DIK_F11, DIK_F12, DIK_F13, DIK_F14, DIK_F15,
        DIK_KANA, DIK_CONVERT, DIK_NOCONVERT, DIK_YEN, DIK_NUMPADEQUALS, DIK_CIRCUMFLEX, DIK_AT, DIK_COLON,
        DIK_UNDERLINE, DIK_KANJI, DIK_STOP, DIK_AX, DIK_UNLABELED, DIK_NUMPADENTER, DIK_RCONTROL, DIK_NUMPADCOMMA,
        DIK_DIVIDE, DIK_SYSRQ, DIK_RMENU, DIK_PAUSE, DIK_HOME, DIK_UP, DIK_PRIOR, DIK_LEFT, DIK_RIGHT, DIK_END,
        DIK_DOWN, DIK_NEXT, DIK_INSERT, DIK_DELETE, DIK_LWIN, DIK_RWIN, DIK_APPS
    };
    UWideString names[kNamedKeyCount] = {
        "ESCAPE key", "1 key", "2 key", "3 key", "4 key", "5 key", "6 key", "7 key", "8 key", "9 key", "0 key",
        "MINUS key", "EQUALS key", "BACK key", "TAB key", "Q key", "W key", "E key", "R key", "T key", "Y key",
        "U key", "I key", "O key", "P key", "LBRACKET key", "RBRACKET key", "RETURN key", "CONTROL key (left)",
        "A key", "S key", "D key", "F key", "G key", "H key", "J key", "K key", "L key", "SEMICOLON key",
        "APOSTROPHE key", "GRAVE key", "SHIFT key (left)", "BACKSLASH key", "Z key", "X key", "C key", "V key",
        "B key", "N key", "M key", "COMMA key", "PERIOD key", "SLASH key", "SHIFT key (right)", "MULTIPLY key",
        "ALT key (left)", "SPACE key", "CAPITAL key", "F1 key", "F2 key", "F3 key", "F4 key", "F5 key", "F6 key",
        "F7 key", "F8 key", "F9 key", "F10 key", "NUMLOCK key", "SCROLL key", "NUMPAD7 key", "NUMPAD8 key",
        "NUMPAD9 key", "SUBTRACT key", "NUMPAD4 key", "NUMPAD5 key", "NUMPAD6 key", "ADD key", "NUMPAD1 key",
        "NUMPAD2 key", "NUMPAD3 key", "NUMPAD0 key", "DECIMAL key", "F11 key", "F12 key", "F13 key", "F14 key",
        "F15 key", "KANA key", "CONVERT key", "NOCONVERT key", "YEN key", "NUMPADEQUALS key", "CIRCUMFLEX key",
        "AT key", "COLON key", "UNDERLINE key", "KANJI key", "STOP key", "AX key", "UNLABELED key",
        "NUMPADENTER key", "CONTROL key (right)", "NUMPADCOMMA key", "DIVIDE key", "SYSRQ key", "ALT key (right)",
        "Pause key", "HOME key", "UP key", "PRIOR key", "LEFT key", "RIGHT key", "END key", "DOWN key", "NEXT key",
        "INSERT key", "DELETE key", "LWIN key", "RWIN key", "APPS key"
    };
    U32 i;

    mDevice = device;
    mEntityCount = kKeyCount;
    mModifierState = 0;
    mKeysDown = 0;
    mLastKeysDown = 0;
    mCurrentStatus = mCurrentStatusData;
    mLastStatus = mLastStatusData;
    memset(mCurrentStatusData, 0, sizeof(mCurrentStatusData));
    memset(mLastStatusData, 0, sizeof(mLastStatusData));
    mEntities = new ISEntity *[kKeyCount];
    memset(mEntities, 0, kKeyCount * sizeof(ISEntity *));
    if (resources != NULL) {
        for (i = 0; i < kNamedKeyCount; i++) {
            resources->GetString(firstKeyName + i, keyName);
            mEntities[codes[i]] = new ISKey(this, codes[i], keyName);
        }
    } else {
        for (i = 0; i < kNamedKeyCount; i++)
            mEntities[codes[i]] = new ISKey(this, codes[i], names[i]);
    }
    Resume();
    for (i = 0; i < kKeyCount; i++) {
        mCurrentStatusData[i] = 0;
        mLastStatusData[i] = 0;
    }
    mEntities[kControlKey] = new ISExtendedKey(dynamic_cast<const ISKey *>(mEntities[DIK_LCONTROL]),
                                               dynamic_cast<const ISKey *>(mEntities[DIK_RCONTROL]), kControlKey);
    mEntities[kShiftKey] = new ISExtendedKey(dynamic_cast<const ISKey *>(mEntities[DIK_LSHIFT]),
                                             dynamic_cast<const ISKey *>(mEntities[DIK_RSHIFT]), kShiftKey);
    mEntities[kAltKey] = new ISExtendedKey(dynamic_cast<const ISKey *>(mEntities[DIK_LMENU]),
                                           dynamic_cast<const ISKey *>(mEntities[DIK_RMENU]), kAltKey);
    mFirstDigitalEntity = 0;
    mShouldUpdate = false;
    Suspend();
}

ISKeyboard::~ISKeyboard()
{
    for (U32 i = 0; i < mEntityCount; i++)
        delete mEntities[i];
    delete[] mEntities;
}

S32 ISKeyboard::GetEntity(U32 index, ISEntity *&entity) const
{
    if (index <= mEntityCount - 1) {
        entity = mEntities[index];
        return keseOK;
    }
    entity = NULL;
    return kErrorOutOfRange;
}

void ISKeyboard::Refresh()
{
    DIDEVICEOBJECTDATA events[kEventCount];
    DWORD count = kEventCount;

    mLastKeysDown = mKeysDown;
    memcpy(mLastStatusData, mCurrentStatusData, mEntityCount);
    if (mShouldUpdate) {
#ifndef PORT
        // ours too, though they aren't ISKeys
        for (U32 i = 0; i < mEntityCount; i++) {
#else
        for (U32 i = 0; i < kControlKey; i++) {
#endif
            if (mEntities[i] != NULL && ((ISKey *)mEntities[i])->mJustDoublePressed) {
                ((ISKey *)mEntities[i])->mJustDoublePressed = false;
                ((ISKey *)mEntities[i])->mPressTime = 0;
            }
        }
    }
    mShouldUpdate = false;
    HRESULT result = mDevice->GetDeviceData(sizeof(events[0]), events, &count, 0);
    if (result >= 0) {
        if (result == DI_BUFFEROVERFLOW) {
            mShouldUpdate = true;
            RecomputeCurrentKeyState();
        } else if (count > 0) {
            mShouldUpdate = true;
            // a full buffer never ends this
#ifdef PORT
            for (U32 i = 0; i < count; i++) {
#else
            for (unsigned char i = 0; i < count; i++) {
#endif
                U32 modifier = ComputeModifierState(events[i].dwOfs);
                if (events[i].dwData & 0x80) {
                    if ((mCurrentStatusData[events[i].dwOfs] & 1) == 0) {
                        mKeysDown++;
                        mCurrentStatusData[events[i].dwOfs]++;
                    }
                    if (events[i].dwOfs < DIK_APPS)
                        mModifierState |= modifier;
                } else {
                    if (mCurrentStatusData[events[i].dwOfs] & 1) {
                        mKeysDown--;
                        mCurrentStatusData[events[i].dwOfs]++;
                    }
#ifdef PORT
                    // not while the other one of its kind is down
                    mModifierState &= ~modifier;
                    for (U32 key = 0; modifier != 0 && key < DIK_APPS; key++)
                        if ((mCurrentStatusData[key] & 1) && ComputeModifierState(key) == modifier)
                            mModifierState |= modifier;
#else
                    if (events[i].dwOfs < DIK_APPS)
                        mModifierState ^= modifier;
#endif
                }
                if (mEntities[events[i].dwOfs] != NULL)
                    mEntities[events[i].dwOfs]->CheckForDoublePress();
            }
        }
    }
}

void ISKeyboard::RecomputeCurrentKeyState()
{
    unsigned char state[kKeyCount];
    DWORD count = INFINITE;

    memset(state, 0, sizeof(state));
    memset(mCurrentStatusData, 0, sizeof(mCurrentStatusData));
    memset(mLastStatusData, 0, sizeof(mLastStatusData));
    mModifierState = 0;
    if (mDevice->GetDeviceState(sizeof(state), state) >= 0) {
        // what's in the buffer is in the state already
        mDevice->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), NULL, &count, 0);
        mKeysDown = 0;
        for (int i = 0; i < mEntityCount; i++) {
            if ((state[i] & 0x80) == 0x80) {
                U32 modifier = ComputeModifierState(i);
                mCurrentStatusData[i] = 1;
                mKeysDown++;
                if (i < DIK_APPS)
                    mModifierState |= modifier;
            } else
                mCurrentStatusData[i] = 0;
            mLastStatusData[i] = mCurrentStatusData[i];
            if (mEntities[i] != NULL)
                mEntities[i]->CheckForDoublePress();
        }
    }
}

void ISKeyboard::Resume()
{
    if (mDevice->Acquire() == DI_OK) {
        mIsSuspended = false;
        RecomputeCurrentKeyState();
    }
}

void ISKeyboard::Suspend()
{
    mDevice->Unacquire();
    mIsSuspended = true;
}
