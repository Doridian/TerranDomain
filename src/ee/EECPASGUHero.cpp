// EECPASGUHero: a hero of a computer player's group.
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "DbFamily.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "UnitAIWords.h"
#include "../common/Fixes.h"

EECPASGUHero::EECPASGUHero(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPASGUProphet(unit, group)
{
    mKind = kSubGroupUnitHero;
}

EECPASGUHero::EECPASGUHero(EECPAttackSubGroup *group)
    : EECPASGUProphet(group)
{
    mKind = kSubGroupUnitHero;
}

EECPASGUHero::~EECPASGUHero()
{
}

bool EECPASGUHero::FUN_0046286f()
{
    bool isSo = EECPASGUProphet::FUN_0046286f();

    if (!isSo && mUnit->mClass->FUN_00622017(kStateInitialAttackState) != NULL)
        isSo = EECPAttackSubGroupUnit::FUN_0046286f();
    return isSo;
}

void EECPASGUHero::FUN_00463688(S32 state, U32 time)
{
    EECPASGUProphet::FUN_00463688(state, time);
}

bool EECPASGUHero::FUN_00463b77()
{
    bool isSo = EECPAttackSubGroupUnit::FUN_00463b77();

    if (!isSo)
        isSo = Slot74();
    return isSo;
}

// It's nearly dead, and one that can hurt it is within seven tiles, or the square
// of the distance within twice that one's range (docs/BUGS.md).
// How near an enemy may come, by its range; for the square of a distance
#ifdef PORT
#define TWICE_THE_RANGE(range) \
    (IsFixed(kFixProphetsAndHeroesFleeInTime) ? ((range) + (range)) * ((range) + (range)) : (range) + (range))
#else
#define TWICE_THE_RANGE(range) (range) + (range)
#endif

bool EECPASGUHero::Slot74()
{
    bool isSo;

    if ((KEPT)mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints >= 0.25f)
        isSo = false;
    else {
        isSo = false;
        std::vector<EECPASTargetUnit *> &targets = mGroup->mTargets;

        for (S32 i = targets.size() - 1; i >= 0; i--) {
            EEComplexUnit *enemy = mGroup->mTargets[i]->mUnit;
            EEUnitClass *unitClass = mUnit->mClass;
            S32 ammoType = enemy->mClass->mAmmoType;
            S32 family = unitClass->mFamily;

            if (unitClass->FUN_00605664() && DAT_008d200c[family][ammoType] != 0.0f) {
                KEPT distance = mUnit->FUN_00406d5e(enemy);

                if (distance <= 49.0f || distance <= TWICE_THE_RANGE(enemy->mUpgrade->mRange))
                    isSo = true;
            }
        }
    }
    return isSo;
}

bool EECPASGUHero::FUN_0046428a(S32 condition, U32 time)
{
    bool isSo;

    switch (condition) {
    case 1:
        if (mUnit->mUnknown1ec != NULL && mUnit->mUnknown1ec->mKind == kGoalCastCalamity)
            isSo = EECPASGUProphet::FUN_0046428a(1, time);
        else
            isSo = EECPAttackSubGroupUnit::FUN_0046428a(1, time);
        break;
    default:
        isSo = EECPASGUProphet::FUN_0046428a(condition, time);
        break;
    }
    return isSo;
}

void EECPASGUHero::FUN_004637de(U32 time)
{
    EECPASGUProphet::FUN_004637de(time);
}
