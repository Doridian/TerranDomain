#include "EEACalamity.h"

#include "../lle/GETransformation.h"
#include "../lle/NESynchronousCommunications.h"
#include "EECalamityClass.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

void EEACalamity::FUN_00401b59(const GE2DPoint &mouse)
{
    GETransformation camera(EEWorld::DAT_00918300.mUnknown1c);
    GE3DPoint seen;
    GE3DPoint location;
    RTSTile *tile;
    S32 x;
    S32 y;

    bool isOnMap = FUN_0066322b(mouse, tile, mX, mY, true);
    EEWorld::DAT_00918300.FUN_0052e64e(mouse, seen);
    camera.Apply(seen, location);
    mTargetID = mCalamity->FUN_004a8a26(location, mX, mY, isOnMap);
    EEUnit *target = EEWorld::DAT_00918300.GetUnit(mTargetID);
    if (target != NULL) {
        x = target->mTileX;
        y = target->mTileY;
    } else {
        x = mX;
        y = mY;
    }
    mMessage = new EEMCastCalamity(mUnitID, mTargetID, x, y, mTechnology);
    FUN_00663100(mouse, target);
    gUserInterfaceThread->FUN_0066192f(this);
}

S32 EEACalamity::FUN_00401c47(const GE2DPoint &mouse)
{
    GETransformation camera(EEWorld::DAT_00918300.mUnknown1c);
    GE3DPoint seen;
    GE3DPoint location;
    RTSTile *tile;
    S32 x;
    S32 y;

    EEUnit *caster = EEWorld::DAT_00918300.GetUnit(mUnitID);
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mSelection;
    mReason = 1;
    if (caster != NULL && caster->mComplexUnit != NULL) {
        bool isOnMap = FUN_0066322b(mouse, tile, mX, mY, true);
        EEWorld::DAT_00918300.FUN_0052e64e(mouse, seen);
        camera.Apply(seen, location);
        EEUnit *target = EEWorld::DAT_00918300.GetUnit(mCalamity->FUN_004a8a26(location, mX, mY, isOnMap));
        if (target == NULL) {
            target = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, 0);
            if (target != NULL)
                target->FUN_004fcad3();
        }
        if (target != NULL) {
            x = target->mTileX;
            y = target->mTileY;
        } else {
            x = mX;
            y = mY;
        }
        U32 count = selection->FUN_0055d82a();
        EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology);
        for (U32 i = 0; i < count && mReason != 0; i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (node->FUN_005befcb(unit->mClass->mIndex))
                mReason = mCalamity->FUN_004a8952(unit, location, x, y, isOnMap, target);
        }
    }
    return mReason;
}

// the same code as others, which the linker folds
void EEACalamity::FUN_004aef89(U32 unitID)
{
    mUnitID = unitID;
}

void EEACalamity::FUN_0040164c()
{
    if (mMessage != NULL) {
        DAT_0091984c->ProcessLocalUserInput(mMessage, kNESlotAll);
        mMessage = NULL;
    }
}
