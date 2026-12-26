// EEUnitTrigger: a trigger of a state of a unit AI script: what must be so, and
// the states that follow when it is and when it isn't. docs/UNITAI.md.
#ifndef EE_EEUNITTRIGGER_H
#define EE_EEUNITTRIGGER_H

#include "EEUnitAction.h"

class EEUnitTrigger {
public:
    EEUnitTrigger()
    {
        mUnknown34 = 0.0f;
        mTrueState = 0;
        mFalseState = 0;
        mIsAllOf = false;
        mUnknown38 = 0.0f;
        mTrueAction = NULL;
        mFalseAction = NULL;
        mIsAnyOf = true;
    }
    virtual ~EEUnitTrigger();

    static U32 FUN_00618b74(const char *name);          // a condition's number, 0 (Invalid) for none
    static const UString &FUN_00618bc3(U32 condition);  // its name

    U32 FUN_00575324() const { return mConditions.size(); }
    U32 GetCondition(U32 index) { return mConditions[index]; }
    void FUN_0061ab48(U32 condition)                    // adds it
    {
        mConditions.push_back(condition);
        mNames.push_back(FUN_00618bc3(condition));
    }
    void FUN_00618be0(EEUnitActionMap *&actions);       // finds its actions, and makes those that aren't there
    // 0 when nothing follows, 1 with a new action, 2 when the order is done
    S32 FUN_00618ccb(EEComplexUnit *unit, EEUnitAction **action);

    std::vector<UString> mNames;            // of the conditions
    std::vector<U32> mConditions;
    EEUnitAction *mTrueAction;              // 24
    EEUnitAction *mFalseAction;
    U32 mTrueState;                         // 2c  0 for none
    U32 mFalseState;
    float mUnknown34;                       // 100 with a state for true; nobody reads it
    float mUnknown38;                       // and for false
    bool mIsAnyOf;                          // 3c
    bool mIsAllOf;

private:
    static void FUN_00617c34(const char *name, U32 condition);
    static void FUN_00617cfc();             // registers every condition

    static std::map<UString, U32> DAT_00941848;     // the conditions by their names
    static std::map<U32, UString> DAT_00941838;     // and their names
};

ASSERT_SIZE(EEUnitTrigger, 0x40);

#endif
