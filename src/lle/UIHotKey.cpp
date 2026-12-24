#include "UIHotKey.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "ISKey.h"
#include "UContainers.h"
#include "UIEvent.h"
#include "UIForm.h"

#include <algorithm>

std::vector<UIHotKey *> UIHotKey::sHotKey;
TMPoll UIHotKey::sPressedPoll(50);
U32 UIHotKey::sPressedPollAmount;

// a record of the table; the fields' names are ours
struct UIDbHotKey {
    U32 mIndex;
    S32 mID;
    char mName[100];
    U32 mModifiers[UIHotKey::kModifierCount];   // DirectInput's codes, and ISKeyboard's
    U32 mKey;
};

ASSERT_SIZE(UIDbHotKey, 0x7c);

S32 UIHotKey::CreateHotKeys(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            UIDbHotKey record;
            UIHotKey *hotKey;
            result = file.Read((unsigned char *)&record, sizeof(record), read);
            if (record.mID >= 0) {
                hotKey = new UIHotKey;
                if (record.mModifiers[0] != kNoKey) {
                    gISKeyboard->GetEntity(record.mModifiers[0], hotKey->mModifiers[0]);
                    hotKey->mModifierState |= ISKeyboard::ComputeModifierState(record.mModifiers[0]);
                } else {
                    hotKey->mModifiers[0] = 0;
                }
                if (record.mModifiers[1] != kNoKey) {
                    gISKeyboard->GetEntity(record.mModifiers[1], hotKey->mModifiers[1]);
                    hotKey->mModifierState |= ISKeyboard::ComputeModifierState(record.mModifiers[1]);
                } else {
                    hotKey->mModifiers[1] = 0;
                }
                if (record.mModifiers[2] != kNoKey) {
                    gISKeyboard->GetEntity(record.mModifiers[2], hotKey->mModifiers[2]);
                    hotKey->mModifierState |= ISKeyboard::ComputeModifierState(record.mModifiers[2]);
                } else {
                    hotKey->mModifiers[2] = 0;
                }
                result = gISKeyboard->GetEntity(record.mKey, hotKey->mKey);
                hotKey->CalculateKeyCount();
            } else {
                hotKey = 0;
            }
            sHotKey.push_back(hotKey);
        }
    }
    file.Close();
    return result;
}

void UIHotKey::DeleteHotKeys()
{
    UDeleteAll(sHotKey);
}

// "control + shift + key": the names of the keys without their last word
void UIHotKey::GetHotKeyName(UWideString &name)
{
    UString modifiers[kModifierCount];
    UString key;
    UString result;
    for (U32 i = 0; i < kModifierCount; i++) {
        if (mModifiers[i] != 0) {
            modifiers[i] = mModifiers[i]->GetName();
            modifiers[i] = modifiers[i].GetSubstring(0, modifiers[i].Find(" key"));
            modifiers[i] += " + ";
        } else {
            modifiers[i] = "";
        }
    }
    key = mKey->GetName();
    key = key.GetSubstring(0, key.Find(" key"));
    result = modifiers[0] + modifiers[1] + modifiers[2] + key;
    name = result;
}

void UIHotKey::CalculateKeyCount()
{
    mKeyCount = 0;
    if (mKey != 0)
        mKeyCount = 1;
    for (U32 i = 0; i < kModifierCount; i++)
        if (mModifiers[i] != 0)
            mKeyCount++;
}

void UIHotKey::SetDoublePressedEvent(UIEvent *event)
{
    if (mDoublePressedEvent != 0) {
        mDoublePressedEvent->Uninitialize();
        mDoublePressedEvent->Dereference();
    }
    mDoublePressedEvent = event;
    if (mDoublePressedEvent != 0) {
        mDoublePressedEvent->Reference();
        mDoublePressedEvent->Initialize();
    }
}

void UIHotKey::SetJustPressedEvent(UIEvent *event)
{
    if (mJustPressedEvent != 0) {
        mJustPressedEvent->Uninitialize();
        mJustPressedEvent->Dereference();
    }
    mJustPressedEvent = event;
    if (mJustPressedEvent != 0) {
        mJustPressedEvent->Reference();
        mJustPressedEvent->Initialize();
    }
}

void UIHotKey::SetJustUnpressedEvent(UIEvent *event)
{
    if (mJustUnpressedEvent != 0) {
        mJustUnpressedEvent->Uninitialize();
        mJustUnpressedEvent->Dereference();
    }
    mJustUnpressedEvent = event;
    if (mJustUnpressedEvent != 0) {
        mJustUnpressedEvent->Reference();
        mJustUnpressedEvent->Initialize();
    }
}

void UIHotKey::SetPressedEvent(UIEvent *event)
{
    if (mPressedEvent != 0) {
        mPressedEvent->Uninitialize();
        mPressedEvent->Dereference();
    }
    mPressedEvent = event;
    if (mPressedEvent != 0) {
        mPressedEvent->Reference();
        mPressedEvent->Initialize();
    }
}

void UIHotKey::SetModifier(U32 key, unsigned char index)
{
    mModifierState |= ISKeyboard::ComputeModifierState(key);
    gISKeyboard->GetEntity(key, mModifiers[index]);
    CalculateKeyCount();
}

bool UIHotKey::FireEvents()
{
    bool isFired = false;
    if (mIsEnabled) {
        if ((mModifiers[0] == 0 || mModifiers[0]->GetValue() != 0)
            && (mModifiers[1] == 0 || mModifiers[1]->GetValue() != 0)
            && (mModifiers[2] == 0 || mModifiers[2]->GetValue() != 0)) {
            U32 state = gISKeyboard->GetModifierState();
            // the key may be a modifier itself
            if (state == mModifierState || state == ISKeyboard::ComputeModifierState(((ISKey *)mKey)->GetIndex())) {
                if (mDoublePressedEvent != 0 && mKey->JustDoublePressed()) {
                    mDoublePressedEvent->ProcessEvent(mForm, this);
                    isFired = true;
                } else if (mJustPressedEvent != 0 && mKey->JustPressed()) {
                    mJustPressedEvent->ProcessEvent(mForm, this);
                    isFired = true;
                } else if (mPressedEvent != 0 && mKey->GetValue() > 0) {
                    mPressedEvent->ProcessEvent(mForm, this);
                    isFired = true;
                } else if (mJustUnpressedEvent != 0 && mKey->JustUnpressed()) {
                    mJustUnpressedEvent->ProcessEvent(mForm, this);
                    isFired = true;
                }
            }
        }
    }
    return isFired;
}
