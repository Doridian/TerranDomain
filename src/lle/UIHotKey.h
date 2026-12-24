// UIHotKey: a key, with others that have to be held, and what it does (lle's
// exports). Those of the UI's database wait here to be copied into a form's
// group.
#ifndef LLE_UIHOTKEY_H
#define LLE_UIHOTKEY_H

#include "InputSystem.h"
#include "ISKeyboard.h"
#include "TMTimer.h"
#include "UIEntity.h"

#include <vector>

class FSFileSpec;
class ISEntity;
class UIEvent;
class UIForm;
class UWideString;

class LLE_API UIHotKey : public UIEntity {
public:
    enum {
        kModifierCount = 3,
        kNoKey = 0x7fff             // in the database, and for the form's AddHotKey
    };

    UIHotKey() : UIEntity(kEntityHotKey)
    {
        mKey = 0;
        mModifiers[0] = 0;
        mModifiers[1] = 0;
        mModifiers[2] = 0;
        mDoublePressedEvent = 0;
        mJustPressedEvent = 0;
        mPressedEvent = 0;
        mJustUnpressedEvent = 0;
        mForm = 0;
        CalculateKeyCount();
        mModifierState = 0;
        mAlwaysFire = false;
        mIsEnabled = true;
    }
    UIHotKey(UIForm *form, const UIHotKey &other) : UIEntity(kEntityHotKey)
    {
        mKey = other.mKey;
        mModifiers[0] = other.mModifiers[0];
        mModifiers[1] = other.mModifiers[1];
        mModifiers[2] = other.mModifiers[2];
        mDoublePressedEvent = 0;
        mJustPressedEvent = 0;
        mPressedEvent = 0;
        mJustUnpressedEvent = 0;
        SetDoublePressedEvent(other.mDoublePressedEvent);
        SetJustPressedEvent(other.mJustPressedEvent);
        SetJustUnpressedEvent(other.mJustUnpressedEvent);
        SetPressedEvent(other.mPressedEvent);
        mForm = form;
        mKeyCount = other.mKeyCount;
        mIsEnabled = other.mIsEnabled;
        mModifierState = other.mModifierState;
        mAlwaysFire = other.mAlwaysFire;
    }
    virtual ~UIHotKey()
    {
        SetDoublePressedEvent(0);
        SetJustPressedEvent(0);
        SetJustUnpressedEvent(0);
        SetPressedEvent(0);
    }

    // at most one of them; whether it did. No other modifiers may be held than
    // its own
    virtual bool FireEvents();

    static S32 CreateHotKeys(FSFileSpec &file);
    static void DeleteHotKeys();
    static UIHotKey *GetHotKey(U32 index) { return sHotKey[index]; }
    static U32 GetHotKeyCount() { return sHotKey.size(); }
    static U32 GetPressedPollAmount() { return sPressedPollAmount; }
    static void UpdatePressedPollAmount() { sPressedPollAmount = sPressedPoll.Poll(); }

    bool GetAlwaysFire() const { return mAlwaysFire; }
    void GetHotKeyName(UWideString &name);
    U32 GetKeyCount() const { return mKeyCount; }
    void SetAlwaysFire(bool alwaysFire) { mAlwaysFire = alwaysFire; }
    void SetDoublePressedEvent(UIEvent *event);
    void SetEnabled(bool isEnabled) { mIsEnabled = isEnabled; }
    void SetForm(UIForm *form) { mForm = form; }
    void SetJustPressedEvent(UIEvent *event);
    void SetJustUnpressedEvent(UIEvent *event);
    void SetKey(U32 key)
    {
        gISKeyboard->GetEntity(key, mKey);
        CalculateKeyCount();
    }
    void SetModifier(U32 key, unsigned char index);
    void SetPressedEvent(UIEvent *event);       // as long as it's held

private:
    friend class UIForm;

    void CalculateKeyCount();

    ISEntity *mKey;
    ISEntity *mModifiers[kModifierCount];       // or 0
    UIEvent *mDoublePressedEvent;
    UIEvent *mJustPressedEvent;
    UIEvent *mJustUnpressedEvent;
    UIEvent *mPressedEvent;
    UIForm *mForm;
    U32 mModifierState;                         // ISKeyboard's, of the modifiers
    U32 mKeyCount;
    bool mIsEnabled;
    bool mAlwaysFire;                           // even while a control has the keyboard

    static std::vector<UIHotKey *> sHotKey;     // the database's: 0 for those without an ID
    static TMPoll sPressedPoll;
    static U32 sPressedPollAmount;
};

ASSERT_SIZE(UIHotKey, 0x38);

#endif
