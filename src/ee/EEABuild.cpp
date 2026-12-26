#include "EEABuild.h"

#include "../lle/GE2DPoint.h"
#include "../lle/NESynchronousCommunications.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

void EEABuild::FUN_0040164c()
{
    if (mMessage != NULL) {
        DAT_0091984c->ProcessLocalUserInput(mMessage, kNESlotAll);
        mMessage = NULL;
    }
}

void EEABuild::FUN_004017e3(const GE2DPoint &point)
{
    GE2DPoint corner;
    float half = 0.0f;

    if (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, 32, 1, 1, 3, 0)) {
        EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(
            EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology)->GetMadeObject());
        if (unitClass != NULL) {
            S32 size = unitClass->mField_194;
            if (size > 1) {
                if (size & 1)
                    half = size * 0.5f - 0.5f;
                else
                    half = size * 0.5f;
            }
        }
        corner.SetX(point.GetX() - half);
        corner.SetY(point.GetY() - half);
        mMessage = new EEMBuildUnit(corner, mTechnology, mIsQueued);
        gUserInterfaceThread->FUN_0066192f(this);
    }
}

void EEABuild::FUN_004018c7(const GE2DPoint &point, S32 direction)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, 32, 1, 1, 3, 0)) {
        mMessage = new EEMBuildGate(point, mTechnology, direction, EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mPlayerNumber);
        gUserInterfaceThread->FUN_0066192f(this);
    }
}

void EEABuild::FUN_00401934(const GE2DPoint &start, const GE2DPoint &end)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, 32, 1, 1, 3, 0)) {
        mMessage = new EEMBuildWall(start, end, mTechnology, EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mPlayerNumber);
        gUserInterfaceThread->FUN_0066192f(this);
    }
}
