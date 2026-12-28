// EEUnitClassImprovement: how often each thing about a unit class was improved
// by a player (dbupgrade), and what that makes of its numbers. It's a part of
// the player's EEUnitClassUpgrade.
#ifndef EE_EEUNITCLASSIMPROVEMENT_H
#define EE_EEUNITCLASSIMPROVEMENT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUCUpgradeTable.h"

class EEUnitClass;
class EEUnitClassUpgrade;
class FSFile;
class UWideString;

class EEUnitClassImprovement {
public:
    EEUnitClassImprovement();
    virtual ~EEUnitClassImprovement();

    bool FUN_006266b5(EEUnitClass *unitClass, U32 kind);            // whether it can be improved
    void FUN_006267ee(EEUnitClassUpgrade *upgrade, EEUnitClassImprovement *to);    // adds these to it
    float FUN_00626834(EEUnitClass *unitClass, U32 kind);           // the class's own number
    S32 FUN_00626954(U32 kind);                                     // its level
    void FUN_0062695f(EEUnitClassUpgrade *upgrade, S32 level, U32 kind, UWideString &text);
    void FUN_00626e74(EEUnitClass *unitClass, U32 kind, UWideString &text);     // its name
    U32 FUN_00626f9a(U32 kind);                                     // how much it counts in mTotal
    float FUN_00626fb0(EEUnitClass *unitClass, U32 kind);           // what one improvement adds
    S32 FUN_00626ff3(EEUnitClass *unitClass, U32 kind, S32 value, S32 least, S32 count, bool less);
    float FUN_00627030(EEUnitClass *unitClass, U32 kind, float value, float least, S32 count, bool less);
    void FUN_00627078(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade, U32 kind, S32 count);
    void FUN_00627412(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade);     // applies them all again
    S32 FUN_00627452(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade, U32 major, U32 minor, FSFile &file);
    S32 FUN_0062769b(U32 major, U32 minor, FSFile &file);

    U32 GetTotal() const { return mTotal; }

private:
    friend class GameState;             // port/StateHash.cpp

    S32 mLevels[kUpgradeCount];         // 4  from 1
    S32 mTotal;                         // 44
};

ASSERT_SIZE(EEUnitClassImprovement, 0x48);

#endif
