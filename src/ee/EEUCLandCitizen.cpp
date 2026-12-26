#include "EEUCLandCitizen.h"

#include "EEComplexUnit.h"
#include "EEPhysics.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"

void EEUCLandCitizen::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
    unit->FUN_006055bb();
    EEUCBasicCitizen::FUN_00604e69(unit);
}

void EEComplexUnit::FUN_006055bb()
{
    if (mUnknown27c == 0 && FUN_0049290c() != 0)
        FUN_005ef9ff();
}
