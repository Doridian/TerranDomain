// EESETSTrigger: the tab of the triggers on the scenario editor's page of the triggers (from RTTI). It
// shows two of a trigger's conditions and two of its effects.
#ifndef EE_EESETSTRIGGER_H
#define EE_EESETSTRIGGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EESETSBaseObject.h"

class EESETSTriggerUIComboBox;
class EESMTrigger;
class GEFont;
class UIButton;
class UICheckBox;
class UIComboBox;
class UIEditBox;
class UIEvent;
class UIForm;
class UITextLabel;

class EESETSTrigger : public EESETSBaseObject {
public:
    EESETSTrigger(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSTrigger();
    virtual void FUN_0056d787();
    virtual void FUN_0056d87c();
    virtual void FUN_0056d8a0();
    virtual void FUN_0056d8c4() {}
    virtual void FUN_0056d8d5();
    virtual void FUN_0056da2f(std::vector<UWideString> &names);
    virtual void FUN_0056d8e7();
    virtual void FUN_0056d919();
    virtual void FUN_0056da41();
    virtual void FUN_0056da64();
    virtual void FUN_0056d88e();
    virtual void FUN_0056dbe0();
    virtual void FUN_0056dc8d();

    void FUN_00586437(U32 id);                  // a connective was chosen: the control's number
    void FUN_00586a33(U32 id);                  // a condition or an effect is removed

    // others of the conditions and effects are shown
    void FUN_005604c4()
    {
        FUN_0056d919();
        mFirstCondition--;
        FUN_0056da64();
    }
    void FUN_005604db()
    {
        FUN_0056d919();
        mFirstEffect--;
        FUN_0056da64();
    }
    void FUN_005604f2()
    {
        FUN_0056d919();
        mFirstCondition++;
        FUN_0056da64();
    }
    void FUN_00560509()
    {
        FUN_0056d919();
        mFirstEffect++;
        FUN_0056da64();
    }

private:
    void FUN_00585fe4(bool isHidden);           // the controls of the second condition,
    void FUN_0058602f(bool isHidden);           // and effect
    void FUN_00586adf(UIComboBox *list, U32 connective);

    // these are our names. Of two, the second is what comes after the first
    UITextLabel *mIfLabel;                      // c
    UITextLabel *mThenLabel;                    // 10
    UITextLabel *mStatementLabel;               // 14
    UITextLabel *mDelayLabels[2];               // 18
    UITextLabel *mNotLabels[2];                 // 20
    UITextLabel *mHoldLabel;                    // 28 the seconds
    UITextLabel *mConditionPlaces[2];           // 2c their numbers
    UITextLabel *mEffectPlaces[2];              // 34
    UICheckBox *mNegations[2];                  // 3c
    EESETSTriggerUIComboBox *mConditions[2];    // 44
    UIComboBox *mConditionConnectives[2];       // 4c
    UIEditBox *mDelays[2];                      // 54
    EESETSTriggerUIComboBox *mEffects[2];       // 5c
    UIComboBox *mEffectConnectives[2];          // 64
    UIButton *mRemoveConditions[2];             // 6c
    UIButton *mRemoveEffects[2];                // 74
    UIButton *mConditionsUp;                    // 7c
    UIButton *mConditionsDown;                  // 80
    UIButton *mEffectsUp;                       // 84
    UIButton *mEffectsDown;                     // 88
    UICheckBox *mIsEnabled;                     // 8c
    UICheckBox *mHolds;                         // 90
    UICheckBox *mInCinematic;                   // 94
    UIEditBox *mHoldSeconds;                    // 98
    UICheckBox *mRepeats;                       // 9c
    UIEvent *mConnectiveEvent;                  // a0 those of the connectives, while nothing is written into them
    U32 mFirstCondition;                        // a4 that is shown
    U32 mFirstEffect;                           // a8
};

ASSERT_SIZE(EESETSTrigger, 0xac);

#endif
