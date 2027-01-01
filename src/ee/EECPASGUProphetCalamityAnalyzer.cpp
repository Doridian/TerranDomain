#define U2DPOINT_INLINE
// EECPASGUProphetCalamityAnalyzer*: what a computer player's prophet thinks of
// the calamities that all epochs have. Those of the last epochs are in
// EECPASGUMechProphet.cpp.
#include "EECPASGUProphetCalamityAnalyzer.h"
#include "DbFamily.h"
#include "EEAIChokePoint.h"
#include "EEAIContinentManager.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEShuffle.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EmpireEarth.h"
#include "UnitFamilies.h"

#include <map>

#include "CalamityAnalyzers.inl"
#include "../common/Spend.h"
#include "../common/Fixes.h"

#pragma optimize("", off)
SPLASH_SORTER(EECPASGUProphet)
#pragma optimize("", on)

// (our name) the nearest first
class NearestTargetSorter {
public:
    NearestTargetSorter(const U2DPoint<S32> &tile) { mTile = tile; }
    bool operator()(EECPASTargetUnit *first, EECPASTargetUnit *second) const;

    U2DPoint<S32> mTile;
};

// It isn't optimised.
#pragma optimize("", off)
bool NearestTargetSorter::operator()(EECPASTargetUnit *first, EECPASTargetUnit *second) const
{
    bool result;
    S32 left = first->GetUnit()->GetTilePoint().DistanceToSquared(mTile);
    S32 right = second->GetUnit()->GetTilePoint().DistanceToSquared(mTile);

    result = left < right;
    return result;
}
#pragma optimize("", on)

// The middle of tiles; with isOne, the one of them that's nearest to it, the first
// of several.
U2DPoint<S32> FUN_00409065(const std::vector<U2DPoint<S32> > &points, bool isOne)
{
    GE2DPoint middle(0.0f, 0.0f);
    U2DPoint<S32> result(0, 0);
    U2DPoint<S32> nearest(0, 0);
    S32 count = points.size();

    SPEND(3, points.size());    // for the inliner: it leaves back() alone
    if (points.size() > 0) {
        S32 i;

        for (i = count - 1; i >= 0; i--) {
            middle.SetX(points[i].GetX() / (KEPT)count + middle.GetX());
            middle.SetY(points[i].GetY() / (KEPT)count + middle.GetY());
        }
        result.SetX((S32)middle.GetX());
        result.SetY((S32)middle.GetY());
        if (isOne) {
            if (std::find(points.begin(), points.end(), result) == points.end()) {
                nearest = points.back();

                S32 least = result.DistanceToSquared(nearest);

                for (i = points.size() - 2; i >= 0; i--) {
                    S32 distance = result.DistanceToSquared(points[i]);

                    if (distance <= least) {
                        nearest = points[i];
                        least = distance;
                    }
                }
                result = nearest;
            }
        }
    }
    return result;
}

// EECPASGUPCTargetIsUnitSetScreen*

EECPASGUPCTargetIsUnitSetScreenBase::EECPASGUPCTargetIsUnitSetScreenBase(EECPASGUProphet *prophet,
                                                                         EECPASGUProphetCalamityAnalyzerBase *analyzer,
                                                                         bool isInSet)
    : mProphet(prophet), mAnalyzer(analyzer), mIsInSet(isInSet)
{
}

bool EECPASGUPCTargetIsUnitSetScreenBase::FUN_00409c5b(EECPASTargetUnit *target) const
{
    bool isSo = true;

    if (mIsInSet) {
        EEUnitSet *set = mAnalyzer->mSet;

        if (set != NULL)
            isSo = set->FUN_0052bfa4(target->mUnit->mClass->GetIndex());
    }
    return isSo;
}

bool EECPASGUPCTargetIsUnitSetScreenOnlyBuildings::FUN_00409c5b(EECPASTargetUnit *target) const
{
    bool isSo = target->mUnit->mClass->Slot54();

    if (isSo && mIsInSet)
        isSo = mAnalyzer->GetSet()->FUN_0052bfa4(target->mUnit->mClass->GetIndex());
    return isSo;
}

bool EECPASGUPCTargetIsUnitSetScreenOnlyWonders::FUN_00409c5b(EECPASTargetUnit *target) const
{
    EETechTreeNode *node = target->mUnit->FUN_0040dce7();
    bool isSo = node != NULL && node->mData->mKind == kTechWonder;

    if (isSo && mIsInSet)
        isSo = mAnalyzer->GetSet()->FUN_0052bfa4(target->mUnit->mClass->GetIndex());
    return isSo;
}

bool EECPASGUPCTargetIsUnitSetScreenRangedUnits::FUN_00409c5b(EECPASTargetUnit *target) const
{
    EEComplexUnit *unit = target->mUnit;
    bool isSo = false;

    if (unit->mUpgrade->mRange > 1.0f && (!mIsInSet || mAnalyzer->GetSet()->FUN_0052bfa4(unit->mClass->GetIndex())))
        isSo = true;
    return isSo;
}

// EECPASGUProphetCalamityAnalyzerBase

EECPASGUProphetCalamityAnalyzerBase::EECPASGUProphetCalamityAnalyzerBase(EECPASGUProphet *prophet, S32 technology)
    : mTechnology(technology)
{
    mProphet = prophet;
    mSet = NULL;
    mCalamity = mProphet->GetUnit()->GetPlayer()->GetTechTree()->FUN_004019a1(mTechnology)->GetField_cc();
    EECalamityManager::Instance()->FindCalamityClass(mCalamity, mClass);
    mSet = DAT_00917570.FUN_0040dd73(mClass->FUN_004a8a2c());
    mPower = mClass->FUN_004a8a22();
    mValue = 0.0f;
    mTarget = NULL;
    mUnknown35 = false;
    mUnknown28 = 0;
    mUnknown2c = 0;
    mUnknown30 = 0;
    mFoundNone = false;
}

KEPT EECPASGUProphetCalamityAnalyzerBase::FUN_00409d13(float value)
{
    KEPT result = value;

    if (mPower != 0) {
        KEPT share = (KEPT)mProphet->mUnit->mPower / mPower;

        if (0.25f > share)
            share = 0.25f;
        if (2.0f < share)
            share = 2.0f;
        result = share * value;
    }
    return result;
}

bool EECPASGUProphetCalamityAnalyzerBase::FUN_00409d66()
{
    return mProphet->mUnit->mPower >= mPower;
}

void EECPASGUProphetCalamityAnalyzerBase::FUN_00409d7d()
{
    ClearTarget();
    mFoundNone = false;
    mValue = 0.0f;
    mTile.SetXY(0, 0);
    mUnknown28 = 0;
    mUnknown2c = 0;
    mUnknown30 = 0;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerBase::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
    if (targets.size() > 0) {
        std::sort(targets.begin(), targets.end(), NearestTargetSorter(mProphet->FUN_0040986c()->FUN_00409823()));
        found = targets[0]->mUnit;
    }
    return found;
}

void EECPASGUProphetCalamityAnalyzerBase::FUN_00409e5f(std::vector<EECPASTargetUnit *> &found,
                                                       const EECPASGUPCTargetIsUnitSetScreenBase &screen)
{
    const std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    found.clear();
    for (S32 i = targets.size() - 1; i >= 0; i--)
        if (const_cast<EECPASGUPCTargetIsUnitSetScreenBase &>(screen).FUN_00409c5b(targets[i]))
            found.push_back(targets[i]);
}

void EECPASGUProphetCalamityAnalyzerBase::FUN_004098ed(EEComplexUnit *target)
{
    if (target != mTarget) {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = target;
        if (mTarget != NULL)
            mTarget->Reference();
    }
}

// EECPASGUProphetCalamityAnalyzerVolcano

// The place is meant to be in the choke point, in the middle of the enemies, but
// isFound is never set: its caller has one of the buildings chosen after all
// (docs/BUGS.md).
KEPT EECPASGUProphetCalamityAnalyzerVolcano::FUN_00409ec0(float value, bool isToFind, bool &isFound)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;
    U2DPoint<S32> at;
    EEAIChokePoint *chokePoint = DAT_00917bc8.FUN_0040dd52(mProphet->mUnit);
    KEPT result = value;

    isFound = false;
    if (chokePoint != NULL) {
        result = value * 1.75f;
        if (isToFind) {
            tiles.resize(targets.size());
            for (S32 i = targets.size() - 1; i >= 0; i--)
                tiles[i] = targets[i]->mUnit->GetTilePoint();
            at = FUN_00409065(tiles, false);
            if (!chokePoint->FUN_0040dd2e(at) && !chokePoint->mHull.FUN_0040dda4(at))
                at = chokePoint->FUN_004113e2(at);
            if (CAN_CAST(at, NULL))
                mTile = at;
            else {
                at = chokePoint->FUN_004115b4();
                if (CAN_CAST(at, NULL))
                    mTile = at;
                else
                    result = 0.0f;
            }
#ifdef PORT
            isFound = result != 0.0f;
#endif
        }
    }
    return result;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerVolcano::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenOnlyBuildings(mProphet, this, true));
    if (targets.size() > 0)
        // the seed is only 0 or 1: docs/BUGS.md
        FUN_0040cfc7(targets, SHUFFLE_SEED());
    TAKE_LAST_TARGET(targets, found, (void)0);
    return found;
}

bool EECPASGUProphetCalamityAnalyzerVolcano::Slot18()
{
    U32 count = mProphet->mGroup->mTargets.size();
    bool isSo = false;

    if (count >= mProphet->mGroup->FUN_00409870() || count >= 5 || mProphet->FUN_00463b77()) {
        isSo = count > 8 || mProphet->mGroup->mTargetStats.mBuildings > 0;
        if (!isSo) {
            isSo = DAT_00917bc8.FUN_0040dd52(mProphet->mUnit) != NULL;
            if (!isSo && mProphet->mGroup->mTargets.size() > 0) {
                EEComplexUnit *enemy = mProphet->mGroup->mTargets.back()->mUnit;

                isSo = enemy->GetPlayer()->FUN_00556a8c(enemy) != NULL;
            }
        }
    }
    return isSo;
}

KEPT EECPASGUProphetCalamityAnalyzerVolcano::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    bool isFound = false;
    KEPT value = 1.0f;
    KEPT random = gPhysicsThread->FUN_005531a8(0.45f, 0.95f);

    value = value * random;
    value = FUN_0040a3a0(value * (mProphet->mUnknown64 + 0.65f));
    value = FUN_00409ec0(value, true, isFound);
    if (value != 0.0f && !isFound && FUN_00409dac() == NULL)
        value = 0.0f;
    mValue = value;
    return (float)value;
}

KEPT EECPASGUProphetCalamityAnalyzerVolcano::FUN_0040a3a0(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.25f;
    return result;
}

// EECPASGUProphetCalamityAnalyzerEarthquake

KEPT EECPASGUProphetCalamityAnalyzerEarthquake::FUN_0040a3cf(float value)
{
    std::vector<EECPASTargetUnit *> targets;
    KEPT result = value;

    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenOnlyBuildings(mProphet, this, true));
    if (targets.size() > 0) {
        EEComplexUnit *enemy = targets.front()->mUnit;
        EETown *town = enemy->GetPlayer()->FUN_00556a8c(enemy);

        if (town != NULL) {
            EEPlayer *player = targets.front()->mUnit->GetPlayer();
            U32 worth = town->mUnknown78;

            EETown *largest = town;

            const std::vector<EETown *> &towns = player->mTowns;

            for (S32 i = player->FUN_0040dcce() - 1; i >= 0; i--)
                if (towns[i] != NULL && towns[i]->mUnknown78 > worth) {
                    largest = NULL;
                    break;
                }
            if (largest != NULL)
                result = value * 1.35f;
        }
    }
    return result;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerEarthquake::FUN_00409dac()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(25, targets.size());
    if (mProphet->mGroup->mTargetStats.mWonders > 0) {
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenOnlyWonders(mProphet, this, true));
        if (targets.size() > 0) {
            std::sort(targets.begin(), targets.end(), NearestTargetSorter(mProphet->FUN_0040986c()->FUN_00409823()));
#ifdef PORT
            if (IsFixed(kFixCalamitiesHitTheMost))
                std::reverse(targets.begin(), targets.end());       // the nearest is taken first
#endif
            TAKE_LAST_TARGET(targets, found, (void)0);
        }
    }
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenOnlyBuildings(mProphet, this, true));
        if (targets.size() > 0) {
            TAKE_MIDDLE_TARGET(tiles, targets, found);
        }
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerEarthquake::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    KEPT value = 1.0f;
    KEPT random = gPhysicsThread->FUN_005531a8(0.35f, 0.7f);

    value = value * random;
    value = FUN_00407f7b(value);
    value = FUN_0040a3cf(value);
    if (mProphet->mGroup->mTargetStats.mWonders > 0)
        value = value * 1.45f;
    KEPT result = value;
    if (FUN_00409dac() == NULL)
        result = 0.0f;
    mValue = result;
    return result;
}

// EECPASGUProphetCalamityAnalyzerFire

EEComplexUnit *EECPASGUProphetCalamityAnalyzerFire::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(5, targets.size());
    TAKE_SPLASH_TARGET(targets, found, EECPASGUProphet, (void)0);
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
        SORT_AND_TAKE(targets, found, EECPASGUProphet, (void)0);
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerFire::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;
    KEPT random = gPhysicsThread->FUN_005531a8(0.75f, 0.95f);

    value = value * random;
    value = FUN_00407f7b(value);
    value = FUN_0040ac9d(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerFire::FUN_0040ac9d(float value)
{
    KEPT result = value;
    S32 most = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    SPEND(10, targets.size());
    MOST_NEIGHBOURS(targets, most)
    if (most > 0)
        result = (most * 0.75f + 1.0f) * value;
    return result;
}

// EECPASGUProphetCalamityAnalyzerPlague

EEComplexUnit *EECPASGUProphetCalamityAnalyzerPlague::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(9, targets.size());
    TAKE_SPLASH_TARGET(targets, found, EECPASGUProphet, SPEND(1, targets.back()));
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenRangedUnits(mProphet, this, true));
        SORT_AND_TAKE(targets, found, EECPASGUProphet, SPEND(1, targets.back()));
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerPlague::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;

    value = FUN_0040b0ef(value);
    value = FUN_0040b0c0(value);
    value = FUN_0040b115(value);
    value = FUN_0040b186(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerPlague::FUN_0040b0c0(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.02f;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerPlague::FUN_0040b0ef(float value)
{
    return gPhysicsThread->FUN_005531a8(0.45f, 0.9f) * value;
}

KEPT EECPASGUProphetCalamityAnalyzerPlague::FUN_0040b115(float value)
{
    KEPT result = value;
    S32 citizens = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    COUNT_CITIZENS(targets, citizens);
    if (citizens > 0)
        result = (citizens * 0.055f + 1.0f) * value;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerPlague::FUN_0040b186(float value)
{
    KEPT result = value;
    S32 most = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    for (S32 i = targets.size() - 1; i >= 0; i--) {
        SPEND(1, targets[i]);
        if (mSet->FUN_0052bfa4(targets[i]->mUnit->mClass->mIndex)) {
            SPEND(2, targets[i]);
            if (targets[i]->mUnknownc > 0) {
                S32 more = most > targets[i]->mUnknownc ? most : targets[i]->mUnknownc;

                most = more;
            }
        }
    }
    if (most > 0)
        result = (most * 0.15f + 1.0f) * value;
    return result;
}

// EECPASGUProphetCalamityAnalyzerFamine

EEComplexUnit *EECPASGUProphetCalamityAnalyzerFamine::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(5, targets.size());
    TAKE_SPLASH_TARGET(targets, found, EECPASGUProphet, (void)0);
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenRangedUnits(mProphet, this, true));
        SORT_AND_TAKE(targets, found, EECPASGUProphet, (void)0);
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerFamine::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;
    KEPT random = gPhysicsThread->FUN_005531a8(0.45f, 0.9f);

    value = value * random;
    value = FUN_00407f7b(value);
    value = FUN_0040b5f7(value);
    value = FUN_0040b668(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerFamine::FUN_0040b5f7(float value)
{
    KEPT result = value;
    S32 citizens = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    COUNT_CITIZENS(targets, citizens);
    if (citizens > 0)
        result = (citizens * 0.035f + 1.0f) * value;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerFamine::FUN_0040b668(float value)
{
    KEPT result = value;
    S32 most = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    SPEND(10, targets.size());
    MOST_NEIGHBOURS(targets, most)
    if (most > 0)
        result = (most * 0.25f + 1.0f) * value;
    return result;
}

// EECPASGUProphetCalamityAnalyzerHurricane

KEPT EECPASGUProphetCalamityAnalyzerHurricane::FUN_0040b710(float value)
{
    std::vector<EECPASTargetUnit *> targets;
    KEPT result = value;

    if (mProphet->mGroup->mTargetStats.mOnWater > 0) {
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
        for (S32 i = targets.size() - 1; i >= 0; i--)
            result += targets[i]->mUnit->mUnknown332;
    }
    return result;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerHurricane::FUN_00409dac()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(5, targets.size());
    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
    if (targets.size() > 0) {
        TAKE_MIDDLE_TARGET(tiles, targets, found);
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerHurricane::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;
    KEPT random = gPhysicsThread->FUN_005531a8(0.6f, 1.0f);

    value = value * random;
    value = FUN_0040b813(value);
    value = FUN_0040b710(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerHurricane::FUN_0040b813(float value)
{
    KEPT result = value;
    EECPAttackSubGroup *group = mProphet->mGroup;

    if (group->mTargetStats.mOnWater > 0 && group->mTargets.size() > 0)
        result = value * (group->mTargetStats.mOnWater * 0.28f);
    return result;
}

// EECPASGUProphetCalamityAnalyzerNegativeMorale

KEPT EECPASGUProphetCalamityAnalyzerNegativeMorale::Slot20(EEComplexUnit *&target)
{
    BEST_TARGET(target, true, Slot24);
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerNegativeMorale::FUN_00409dac()
{
    EEComplexUnit *target = NULL;

    Slot20(target);
    return target;
}

KEPT EECPASGUProphetCalamityAnalyzerNegativeMorale::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    EEComplexUnit *target = NULL;
    float value;

    mFoundNone = false;
    value = gPhysicsThread->FUN_005531a8(0.45f, 1.0f);
    KEPT worth = Slot20(target);
    if (target != NULL)
        value = value * 0.45f + worth;
    else
        value = 0.0f;
    if (value < 0.12f) {
        FIND_NONE();
    }
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerNegativeMorale::Slot24(EEComplexUnit *target)
{
    KEPT value = 0.0f;

    if (target != NULL) {
        if (mClass->FUN_004a8952(mProphet->GetUnit(), GE3DPoint(target->GetTileX() + 0.5f, target->GetTileY() + 0.5f, 0.0f), target->GetTileX(), target->GetTileY(), true, target) == 0) {
            EEUnitClass *unitClass = target->mClass;
            EECPAttackSubGroupUnit *aim;

            value = (float)(AT_MOST(target->mUnknown332, 27) * 0.06f);
            if (unitClass->mField_224 == kFamily3)
                value = (float)(value + 0.18f);
            if (unitClass->mClassType == kClassNavalBuilding)
                value = (float)(value + 0.1f);
            if (unitClass->mUnknown61f)
                value = (float)(value + 0.23f);
            if (mProphet->mGroup->mStats.mUnknown34 == unitClass->mField_224)
                value = (float)(value + 0.33f);
            aim = mProphet->mGroup->FUN_0045cf87(target);
            if (aim != NULL) {
                if (aim == mProphet)
                    value += 0.18f;
                else if (aim->mUnknown80)
                    value += 0.23f;
            }
            value += AT_MOST_ONE(target->mUpgrade->mAttack * (float)(1.0f / 310.0f)) * 0.32f;
        }
    }
    return value;
}

// when they are worth looking at

bool EECPASGUProphetCalamityAnalyzerFire::Slot18()
{
    ENOUGH_AND(mBuildings);
}

bool EECPASGUProphetCalamityAnalyzerEarthquake::Slot18()
{
    ENOUGH_AND(mBuildings);
}

bool EECPASGUProphetCalamityAnalyzerPlague::Slot18()
{
    ENOUGH_AND(mUnknownc);
}

bool EECPASGUProphetCalamityAnalyzerFamine::Slot18()
{
    ENOUGH_AND(mUnknownc);
}

bool EECPASGUProphetCalamityAnalyzerHurricane::Slot18()
{
    ENOUGH_AND(mOnWater);
}

bool EECPASGUProphetCalamityAnalyzerNegativeMorale::Slot18()
{
    U32 count = mProphet->mGroup->mTargets.size();

    if (count >= 2 || count >= mProphet->mGroup->FUN_00409870() || mProphet->FUN_00463b77())
        return true;
    return false;
}

// the same for each of these, which the linker folds
KEPT EECPASGUProphetCalamityAnalyzerEarthquake::FUN_00407f7b(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.05f;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerFire::FUN_00407f7b(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.05f;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerFamine::FUN_00407f7b(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.05f;
    return result;
}
