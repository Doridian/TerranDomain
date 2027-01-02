#include "EEUCLand.h"

#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEHerd.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUnitGoal.h"
#include "EEWheel.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#include "../aoc/Paratroopers.h"
#endif
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#endif

void EEUCLand::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->SetResource(mField_198);
    if (unit->mResource != 0)
        unit->SetResourceAmount(mField_19c);
}

void EEUCLand::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints > 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

void EEUCLand::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

#ifdef PORT
    if (IsConquest())
        unit->RechargePower();
#endif

    if (unit->mUnknown200 != NULL || unit->GetPlayer()->mPlayerNumber == 0 || EEHerd::FUN_0049e237(unit)) {
        FUN_006256fb(unit);
        return;
    }
    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap) {
        mPhysicsModel->FUN_00549f82(unit);
        unit->FUN_0060086a();
    }
    unit->FUN_006054ad();
    FUN_00606844(unit);
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateFaceLocation:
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
    if (mIsInSet81) {
        unit->FUN_00600822();
        EEUnitGoal *goal = unit->mCurrentGoal;
        if (goal != NULL && goal->mKind == kGoalHealUnit)
            goal->FUN_0060d7a5(unit);
    }
    if (REGENERATION(unit, this) != 0)
        FUN_00625b47(unit);
    FUN_006048ab(unit);
}

void EEComplexUnit::FUN_006054ad()
{
    U32 count = mWheelCount;

    for (U32 i = 0; i < count; i++)
        mWheels[i]->FUN_00628935(this);
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCLand::Slot10()
{
    return true;
}

#ifdef PORT
// aoc:006138c0
void EEUCLand::FUN_0061ad41(EEComplexUnit *unit)
{
    if (unit->GetState() == kStateSpecialLocation && mIndex == kRadioMan) {
        unit->SetPhysicsAction(1);
        unit->FUN_005efd6d(11, -1, false);
        CallParatroopers(unit);
    }
    if (unit->GetState() == kStateResourcesRotting)
        LeaveBlood(unit);
    EEUnitClass::FUN_0061ad41(unit);
}
#endif
