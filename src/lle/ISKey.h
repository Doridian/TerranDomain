// ISKey: a key of the keyboard (lle's exports). ISExtendedKey: one that is
// two, either shift key, say.
#ifndef LLE_ISKEY_H
#define LLE_ISKEY_H

#include "ErrorSystem.h"
#include "ISEntity.h"
#include "ISKeyboard.h"
#include "UWideString.h"

class LLE_API ISKey : public ISEntity {
public:
    virtual S32 GetDirectionNames(UString &, UString &) const { return kErrorFailed; }
    virtual const UWideString &GetName() const { return mName; }
    virtual S32 GetNormalizedValue() const { return GetValue() != 0 ? 0x7fff : 0; }
    virtual S32 GetValue() const { return mKeyboard->GetCurrentStatus()[mIndex] & 1; }
    virtual bool IsAnalog() const { return false; }
    virtual bool IsCalibrated() const { return false; }
    virtual bool JustDoublePressed() { return mJustDoublePressed; }
    virtual bool JustPressed() { return JustPressedAmount() > 0; }
    virtual bool JustUnpressed() { return JustUnpressedAmount() > 0; }
    virtual U32 JustPressedAmount()
    {
        unsigned char current = mKeyboard->GetCurrentStatus()[mIndex];
        unsigned char changes = current - mKeyboard->GetLastStatus()[mIndex];
        if ((changes & 1) == 0)
            return changes / 2;
        if (current & 1)
            return (changes - 1) / 2 + 1;
        return (changes - 1) / 2;
    }
    virtual U32 JustUnpressedAmount()
    {
        unsigned char current = mKeyboard->GetCurrentStatus()[mIndex];
        unsigned char changes = current - mKeyboard->GetLastStatus()[mIndex];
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
    friend class ISExtendedKey;
    friend class ISKeyboard;

    ISKey(ISKeyboard *keyboard, U32 index, const UWideString &name);
    ISKey(const ISKey *other);
    virtual ~ISKey();

protected:
    virtual void CheckForDoublePress();

public:
    virtual U32 GetIndex() const { return mIndex; }

private:
    UWideString mName;
    ISKeyboard *mKeyboard;
    U32 mIndex;                 // DirectInput's code (DIK_...)
    U32 mPressTime;             // 0 after a double press
    bool mJustDoublePressed;
};

class LLE_API ISExtendedKey : public ISEntity {
public:
    virtual S32 GetDirectionNames(UString &, UString &) const { return kErrorFailed; }
    virtual const UWideString &GetName() const { return mName; }
    virtual S32 GetNormalizedValue() const { return mFirst.GetNormalizedValue() | mSecond.GetNormalizedValue(); }
    virtual S32 GetValue() const { return mFirst.GetValue() | mSecond.GetValue(); }
    virtual bool IsAnalog() const { return false; }
    virtual bool IsCalibrated() const { return false; }
    virtual bool JustDoublePressed() { return mFirst.JustDoublePressed() || mSecond.JustDoublePressed(); }
    virtual bool JustPressed() { return mFirst.JustPressed() || mSecond.JustPressed(); }
    virtual bool JustUnpressed() { return mFirst.JustUnpressed() || mSecond.JustUnpressed(); }
    virtual U32 JustPressedAmount() { return JustPressed() ? 1 : 0; }
    virtual U32 JustUnpressedAmount() { return JustUnpressed() ? 1 : 0; }
    virtual bool NeedsCalibration() const { return false; }
    virtual S32 SetCalibration(ISCalibration &) { return kErrorFailed; }
    virtual S32 SetMode(U32) { return kErrorFailed; }

private:
    friend class ISKeyboard;

    ISExtendedKey(const ISKey *first, const ISKey *second, U32 index);
    virtual ~ISExtendedKey();

protected:
    virtual void CheckForDoublePress() {}

public:
    virtual U32 GetIndex() const { return mIndex; }

private:
    UWideString mName;
    ISKey mFirst;               // copies: nothing notes their double presses
    ISKey mSecond;
    U32 mIndex;                 // one of ours, after DirectInput's
};

ASSERT_SIZE(ISKey, 0x28);
ASSERT_SIZE(ISExtendedKey, 0x6c);

#endif
