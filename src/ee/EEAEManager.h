// EEAEManager: the area effects, db\dbareaeffect.dat. It isn't decompiled yet:
// this is only what the units need of it.
#ifndef EE_EEAEMANAGER_H
#define EE_EEAEMANAGER_H

#include "../common/Types.h"

#include <vector>

class EEAreaEffect;
class EEAreaEffectClass;
class EEComplexUnit;
class EEUnitAreaEffectList;
class GE2DPoint;

class EEAEManager {
public:
    EEAreaEffectClass *GetAreaEffect(U32 index) { return mAreaEffects[index]; }

    // a unit's effects are now there: the farthest reach, for a player's unit
    void FUN_006637b3(float reach, const GE2DPoint &at, U32 player, EEUnitAreaEffectList &effects, EEComplexUnit *unit);
    EEAreaEffect *FUN_00663a5f(S32 index, EEComplexUnit *unit);         // a new one, for a unit
    void FUN_00663955();                // drops all effects of units
    bool FUN_00663cba(S32 kind, S32 x, S32 y, U32 player);              // whether there's one on a tile
    bool FUN_00663ca0(S32 kind, S32 x, S32 y, U32 player);      // whether one of that kind, a player's, reaches a tile
    void FUN_00663cd4(U32 index);       // references the effect's media
    void FUN_00663d94(U32 index);       // lets go of them
    void FUN_00663dbd(float milliseconds);      // every other second

    U32 mUnknown0;
    std::vector<EEAreaEffectClass *> mAreaEffects;   // 4
};

extern EEAEManager DAT_00917548;

#endif
