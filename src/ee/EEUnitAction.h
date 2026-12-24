// EEUnitAction: a state of a unit AI script (*.tai): what a unit of a class
// does, and its triggers, which say what comes next. docs/UNITAI.md. It isn't
// decompiled yet, but for its layout.
#ifndef EE_EEUNITACTION_H
#define EE_EEUNITACTION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"

#include <map>
#include <vector>

class EEUnitAction;
class EEUnitTrigger;

typedef std::map<S32, EEUnitAction *> EEUnitActionMap;

class EEUnitAction {
public:
    EEUnitAction(S32 state);
    virtual ~EEUnitAction();

    static EEUnitActionMap *FUN_00619ac0(const UString &script);    // reads the script, the first time

    std::vector<EEUnitTrigger *> mTriggers;
    UString mName;
    S32 mState;
};

ASSERT_SIZE(EEUnitAction, 0x28);

#endif
