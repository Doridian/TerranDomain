// UIESliderChange: shows a slider's value in a label (lle's exports).
#ifndef LLE_UIESLIDERCHANGE_H
#define LLE_UIESLIDERCHANGE_H

#include "UIEvent.h"
#include "UWideString.h"

#include <map>

class UITextLabel;

class LLE_API UIESliderChange : public UIEvent {
public:
    UIESliderChange(UITextLabel *label, float modifier, S32 offset)
    {
        mLabel = label;
        mModifier = modifier;
        mOffset = offset;
    }
    virtual ~UIESliderChange() { mLabel = 0; }

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    // shown in place of the number
    void AddString(float value, UWideString text) { mStrings.insert(std::make_pair(value, text)); }
    void SetModifier(float modifier) { mModifier = modifier; }
    void SetOffset(S32 offset) { mOffset = offset; }

private:
    // a class of its own: its constructor is a function of its own in the game's code (our name)
    class StringMap : public std::map<float, UWideString> {};

    StringMap mStrings;
    UITextLabel *mLabel;
    S32 mOffset;
    float mModifier;                            // what the slider's value is multiplied by
};

ASSERT_SIZE(UIESliderChange, 0x24);

#endif
