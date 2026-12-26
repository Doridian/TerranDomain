// EEAEManager: the area effects, db\dbareaeffect.dat, and what they do to all
// units. Every two seconds it finds anew which unit stands in which.
#ifndef EE_EEAEMANAGER_H
#define EE_EEAEMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEAreaEffect.h"
#include "UReferenceContainer.h"

#include <vector>

class EEComplexUnit;
class EEUnitAreaEffectList;
class FSFileSpec;
class GE2DPoint;

class EEAEManager {
public:
    EEAEManager();
    virtual ~EEAEManager();
    virtual void Slot4(S32) {}
    virtual S32 Slot8() { return 0; }

    EEAreaEffectTemplate *GetAreaEffect(U32 index) { return mAreaEffects[index]; }

    S32 FUN_0066396a(FSFileSpec &file);         // loads the table
    void FUN_00663d5a();                        // empties it
    EEAreaEffect *FUN_00663a5f(U32 index, EEComplexUnit *unit);         // a new one, for a unit
    void FUN_00663cd4(U32 index);               // references the effect's media
    void FUN_00663d94(U32 index);               // lets go of them

    void FUN_00663dbd(float milliseconds);      // a tick, every other second
    void FUN_0066393e();                        // the parts of it: no unit stands in any,
    void FUN_0066379c();                        // all those near one do,
    void FUN_00663d43();                        // but only in the strongest of a kind;
    void FUN_00663dfc(float milliseconds);      // who makes them has a tick,
    void FUN_00663cff();                        // mActive is made anew,
    void FUN_00663e1c(float milliseconds);      // and who stands in them has one
    void FUN_00663955();                        // empties mActive

    // gives a unit's effects, the farthest of which reaches so far, to those around it
    void FUN_006637b3(float reach, const GE2DPoint &at, U32 player, EEUnitAreaEffectList &effects, EEComplexUnit *unit);

    // whether a place is in an effect of a kind that is for a player's units (but
    // for those listed), or, if isAgainst, that is against them
    bool FUN_00663bc8(S32 kind, float x, float y, U32 player, bool isAgainst, UReferenceContainer<EEAreaEffect *> *but);
    bool FUN_00663c7b(S32 kind, S32 x, S32 y, U32 player, bool isAgainst);
    bool FUN_00663ca0(S32 kind, S32 x, S32 y, U32 player);      // that is for them
    bool FUN_00663cba(S32 kind, S32 x, S32 y, U32 player);      // that is against them

    std::vector<EEAreaEffectTemplate *> mAreaEffects;   // 4 NULL for a deleted row
    UReferenceContainer<EEAreaEffect *> mActive;        // 14 those of all units
};

ASSERT_SIZE(EEAEManager, 0x28);

extern EEAEManager DAT_00917548;

#endif
