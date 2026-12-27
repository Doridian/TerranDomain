// EEUnitAction: a state of a unit AI script (*.tai): what a unit of a class
// does, and its triggers, which say what comes next. docs/UNITAI.md.
#ifndef EE_EEUNITACTION_H
#define EE_EEUNITACTION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"

#include <map>
#include <vector>

class EEUnitAction;
class EEUnitTrigger;
class EEComplexUnit;

typedef std::map<U32, EEUnitAction *> EEUnitActionMap;

class EEUnitAction {
public:
    EEUnitAction(U32 state)
    {
        mState = state;
        mName = FUN_00619a3a(state);
    }
    virtual ~EEUnitAction();

    static U32 FUN_006199eb(const char *name);                      // a state's number, 0 (Invalid) for none
    static const UString &FUN_00619a3a(U32 state);                  // its name
    static EEUnitActionMap *FUN_00619ac0(const UString &script);    // reads the script, the first time
    static void FUN_0061a020();                                     // deletes all scripts

    // Takes the trigger, in the place of one with the same condition when it
    // has only one; without a state that one goes
    void FUN_00618ed9(EEUnitTrigger *trigger);
    void FUN_00619a57(EEUnitActionMap *&actions);                   // the triggers find their actions
    // evaluates the triggers: 0 when none is so, 1 with a new state, 2 when the order is done
    S32 FUN_00619ff5(EEComplexUnit *unit, EEUnitAction **action);

    EEUnitTrigger *GetTrigger(U32 index) { return mTriggers[index]; }

    std::vector<EEUnitTrigger *> mTriggers;
    UString mName;
    U32 mState;

    static std::map<UString, U32> DAT_00941868;                     // the states by their names
    static std::map<U32, UString> DAT_00941858;                     // and their names

private:
    static void FUN_00618e11(const char *name, U32 state);
    static void FUN_00619030();                                     // registers every state
    static void FUN_00619a84(EEUnitActionMap *actions);
    static void FUN_00619b9d(const UString &script, EEUnitActionMap *&actions);     // reads a file

    static std::map<UString, EEUnitActionMap *> DAT_00941878;       // the scripts read
};

ASSERT_SIZE(EEUnitAction, 0x28);

#endif
