#include "EEAIFOUnitsToKillScoringBase.h"

#include "../lle/UFloat.h"
#include "EECPCivilizationManager.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EECPUnitManager.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EETechTree.h"
#include "EEUGGather.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "UnitAIWords.h"
#ifdef PORT
#include "../common/Edition.h"
#include "UnitClassRows.h"
#endif

const S32 kScoreBase = 10000;

// (our name) without its sign
inline KEPT Size(float value) { return value < 0.0f ? -value : value; }

S32 EEAIFOUnitsToKillScoringBase::FUN_0042cd06(EEComplexUnit *unit)
{
    float score = -unit->mClass->mField_370;

    // one on its way to be loaded, of an older technology, or damaged can rather go
    if (unit->mUnknown1ec != NULL && unit->mUnknown1ec->mKind == kGoalExplore && score != 0.0f)
        score += Size(score * 0.5f);
    if (unit->FUN_0040dce7() != NULL && unit->FUN_0040dce7()->FUN_005be74a() && score < 0.0f)
        score += Size(score * 0.65f);

    S32 hitPoints = unit->mUpgrade->mHitPoints;

    if (hitPoints > 0) {
        KEPT health = (KEPT)unit->mHitPoints / hitPoints;

        if (health < 0.5f)
            score += Size(health < 0.2f ? score * 0.7f : score * 0.35f);
    }
    return URoundUpS32(score);
}

S32 EEAIFOUnitsToKillScoringBase::FUN_0042ce13(EEComplexUnit *unit)
{
    S32 score = kScoreBase;

    if (unit->GetState() == kStateUnloadTransport) {
        if (unit->mVelocity == 0.0f)
            score = kScoreBase + 500;
    } else if (unit->GetState() == kStateIdle) {
        score = kScoreBase + 200;
    } else if (unit->mUnknown341) {
        score = kScoreBase + 100;
    }
    return unit->FUN_0042e347() + score;
}

S32 EEAIFOUnitsToKillScoringBase::FUN_0042ce80(EEComplexUnit *unit)
{
    EEUGGather *goal = dynamic_cast<EEUGGather *>(unit->GetUnknown1ec());
    S32 score = kScoreBase;

    if (unit->GetState() == kStateIdle) {
        score = kScoreBase + 70;
    } else if (goal != NULL) {
        if (unit->GetState() == kStateWaitForOpenPosition)
            score = kScoreBase + 60;
        if (goal->mResourceTarget != NULL)
            switch (goal->mResourceTarget->mResource) {
            case kFood:
                score += 10;
                break;
            case kWood:
                score += 40;
                break;
            case kStone:
                score += 30;
                break;
            case kGold:
                score += 15;
                break;
            case kIron:
                score += 20;
                break;
            }
    } else if (unit->mUnknown1ec != NULL && unit->mUnknown1ec->mKind == kGoalBuildRepair) {
        score = kScoreBase - 50;
    }
    return score;
}

EEAIFOUnitsToKillForMilitary::EEAIFOUnitsToKillForMilitary(EEComputerPlayer *player, S32 citizens, S32 transports,
                                                           S32 soldiers)
{
    mPopulation = -1;
    mPlayer = player;
    mCitizens = citizens;
    mTransports = transports;
    mSoldiers = soldiers;
}

bool EEAIFOUnitsToKillForMilitary::FUN_0042cf5e(EEComplexUnit *unit)
{
    bool result = false;

    if (unit->mHitPoints > 0 && unit->mClass->FUN_00605692() > 0 && unit->mUnknown2d8 != 0 && unit->mUnknown1d8 == NULL) {
        if (unit->mUnknown347)
            result = mCitizens > 0;
        else if (!unit->mClass->FUN_00404b37() && mSoldiers > 0)
#ifdef PORT
            result = !IsConquest() || unit->mClass->mIndex != kSpaceCarrier;
#else
            result = true;
#endif
    }
    return result;
}

S32 EEAIFOUnitsToKillForMilitary::FUN_0042cfb5(EEComplexUnit *unit)
{
    S32 result = 0;

    if (unit->mUnknown347)
        result = FUN_0042ce80(unit);
#ifdef PORT
    else if (IsConquest() && unit->mClass->mIndex == kSpaceCarrier)
        result = 0;
#endif
    else if (!unit->mClass->FUN_00404b37())
        result = FUN_0042cd06(unit);
    return result;
}

S32 FUN_0042d017(EEComputerPlayer *player, float *share, S32 *count)
{
    float now = 0.0f;
    float wanted = player->mCitizenShare;
    S32 surplus = 0;
    EECPUGatherCitizenUnitsCount gather(player, true, true);
    S32 population = player->FUN_00556ebc(0);
    S32 citizens = 0;

    player->mCivilization->mUnits->FUN_0048f18f(gather);
    if (population > 0) {
        now = (KEPT)gather.GetTotal() / population;

        S32 most = URoundUpS32(population * wanted);

        citizens = URoundUpS32(population * now);
        surplus = citizens - most;
    }
    *count = citizens;
    *share = now;
    return surplus;
}

S32 FUN_0042d0de(EEComputerPlayer *player)
{
    S32 count = 0;
    float share = 0.0f;

    return FUN_0042d017(player, &share, &count);
}
