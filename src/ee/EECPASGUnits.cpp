// The units of a computer player's groups that have little of their own:
// planes, ships, transports and priests.
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPASTargetUnit.h"
#include "EEComputerPlayer.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "../aoc/ComputerAttacks.h"
#include "../aoc/Paratroopers.h"
#endif

// (our name) whether a plane can have a new order: it's in the air with fuel,
// or in its airport, and does nothing yet
#define IS_WAITING_PLANE(unit) \
    ((unit)->mCurrentGoal == NULL && (unit)->GetState() != kStateCircle \
        && ((unit)->mFlightTime > 0 || (unit)->mUnknown1d8 != NULL))

EECPASGUAirBomber::EECPASGUAirBomber(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitBomber;
}

EECPASGUAirBomber::EECPASGUAirBomber(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitBomber;
}

EECPASGUAirBomber::~EECPASGUAirBomber()
{
}

bool EECPASGUAirBomber::FUN_0046286f()
{
    U2DPoint<S32> from;
    EECPASTargetUnit *target = FUN_004620df(false, from);

#ifdef PORT
    if (target != NULL && IsParatrooperPlane(mUnit->mClass))
        return DropsAtTarget(this, target->mUnit);
#endif
    if (target != NULL && mUnit->mClass->FUN_00622017(kStateInitialAttackState) != NULL) {
        bool isNew = mTarget != target->mUnit;

        if (!isNew) {
            EEUnitGoal *current = mUnit->mUnknown1ec;
            EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);

            if (goal == NULL || goal->GetTargetUnit() != target->mUnit)
                isNew = true;
        }
        // not while it's near the one that it attacks
        if (isNew && mTarget != NULL && mTarget->mHitPoints > 0 && !(mUnit->FUN_00406d5e(mTarget) > 100.0f))
            isNew = false;
        if (isNew) {
            SetTarget(target->mUnit);
            mGroup->FUN_00459ca3(this, mTarget->GetComplexUnit(), from);
        }
    }
    return mTarget != NULL;
}

void EECPASGUAirBomber::FUN_00462981()
{
}

bool EECPASGUAirBomber::FUN_00463d1f(EECPASTargetUnit *target)
{
    return EECPAttackSubGroupUnit::FUN_00463d1f(target);
}

bool EECPASGUAirBomber::FUN_0046441c()
{
    return true;
}

void EECPASGUAirBomber::FUN_004637de(U32 time)
{
    switch (mState) {
    case 0:
        if (FUN_0046428a(3, time))
            FUN_00463688(800, time);
        else if (IS_WAITING_PLANE(mUnit) && mGroup->mTask.mUnknown30) {
            if (mGroup->mTask.mTarget != NULL
                && mGroup->mUnknown190->IsEnemy((EEPlayer *)mGroup->mTask.mTarget->mPlayer)) {
                U2DPoint<S32> from;

                mGroup->FUN_00459ca3(this, mGroup->mTask.mTarget, from);
            } else
                mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
        }
        break;
    case 700:
        if (mUnit->mUnknown1d8 != NULL || mUnit->mTileX != kOffTheMap) {
            if (IS_WAITING_PLANE(mUnit) && mGroup->mTask.mUnknown30)
                mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
            FUN_00463688(0, time);
        }
        break;
    default:
        EECPAttackSubGroupUnit::FUN_004637de(time);
        break;
    }
    mNextUpdate = time + 1000;
}

EECPASGUAircraftCarrier::EECPASGUAircraftCarrier(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitCarrier;
}

EECPASGUAircraftCarrier::EECPASGUAircraftCarrier(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitCarrier;
}

EECPASGUAircraftCarrier::~EECPASGUAircraftCarrier()
{
}

bool EECPASGUAircraftCarrier::FUN_0046286f()
{
    return false;
}

EECPASGUAirFighter::EECPASGUAirFighter(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitFighter;
}

EECPASGUAirFighter::EECPASGUAirFighter(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)     // the original forgets mKind
{
}

EECPASGUAirFighter::~EECPASGUAirFighter()
{
}

void EECPASGUAirFighter::FUN_00462981()
{
}

bool EECPASGUAirFighter::FUN_00463d1f(EECPASTargetUnit *target)
{
    return EECPAttackSubGroupUnit::FUN_00463d1f(target);
}

bool EECPASGUAirFighter::FUN_0046441c()
{
    return true;
}

void EECPASGUAirFighter::FUN_004637de(U32 time)
{
#ifdef PORT
    Reference();                // its group may let go of it below, and this goes on (docs/BUGS.md)
#endif
    if (mUnit->mTileX == kOffTheMap && mState != 700)
        mState = 700;
    switch (mState) {
    case 0:
        if (FUN_0046428a(3, time))
            FUN_00463688(800, time);
        else if (IS_WAITING_PLANE(mUnit) && mGroup->mTask.mUnknown30)
            mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
        break;
    case 700:
        if (mUnit->mUnknown1d8 != NULL || mUnit->mTileX != kOffTheMap) {
            if (IS_WAITING_PLANE(mUnit) && mGroup->mTask.mUnknown30)
                mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
            FUN_00463688(0, time);
        }
        break;
    default:
        EECPAttackSubGroupUnit::FUN_004637de(time);
        break;
    }
    mNextUpdate = time + 1000;
#ifdef PORT
    Dereference();
#endif
}

EECPASGUHelicopter::EECPASGUHelicopter(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitHelicopter;
}

EECPASGUHelicopter::EECPASGUHelicopter(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitHelicopter;
}

EECPASGUHelicopter::~EECPASGUHelicopter()
{
}

EECPASGUMechPriest::EECPASGUMechPriest(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPASGUPriest(unit, group)
{
    mKind = kSubGroupUnitMechPriest;
}

EECPASGUMechPriest::EECPASGUMechPriest(EECPAttackSubGroup *group)
    : EECPASGUPriest(group)
{
    mKind = kSubGroupUnitMechPriest;
}

EECPASGUMechPriest::~EECPASGUMechPriest()
{
}

void EECPASGUMechPriest::FUN_004637de(U32 time)
{
    EECPAttackSubGroupUnit::FUN_004637de(time);
}

EECPASGUPriest::EECPASGUPriest(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitPriest;
}

EECPASGUPriest::EECPASGUPriest(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitPriest;
}

EECPASGUPriest::~EECPASGUPriest()
{
}

// what is hurt least
KEPT EECPASGUPriest::FUN_004617c3(EECPASTargetUnit *target)
{
    KEPT share = (KEPT)target->mUnit->mHitPoints / target->mUnit->mUpgrade->mHitPoints;

    return 1.0f < share ? 1.0f : share;
}

EECPASTargetUnit *EECPASGUPriest::FUN_004620df(bool isAny, U2DPoint<S32> &from)
{
    EECPASTargetUnit *target = EECPAttackSubGroupUnit::FUN_004620df(isAny, from);

    if (target != NULL && !FUN_0062d65d(mUnit, target->mUnit))
        target = NULL;
    return target;
}

bool EECPASGUPriest::FUN_0046286f()
{
    U2DPoint<S32> from;
    EECPASTargetUnit *target = FUN_004620df(false, from);

    if (target != NULL && mUnit->mClass->FUN_00622017(kStateConvertEnemyUnit) != NULL) {
        bool isNew = mTarget != target->mUnit;

        if (!isNew) {
            EEUnitGoal *current = mUnit->mUnknown1ec;
            EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);

            if (goal == NULL || goal->GetTargetUnit() != target->mUnit)
                isNew = true;
        }
        if (isNew) {
            SetTarget(target->mUnit);
            mGroup->FUN_00459ca3(this, mTarget->GetComplexUnit(), from);
        }
    }
    return mTarget != NULL;
}

bool EECPASGUPriest::FUN_00463b0d(EECPASTargetUnit *target)
{
    bool isSo = EECPAttackSubGroupUnit::FUN_00463b0d(target);

    if (isSo && !FUN_0062d65d(mUnit, target->mUnit))
        isSo = false;
    return isSo;
}

EECPASGUSea::EECPASGUSea(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitSea;
}

EECPASGUSea::EECPASGUSea(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitSea;
}

EECPASGUSea::~EECPASGUSea()
{
}

void EECPASGUSea::FUN_004637de(U32 time)
{
    EECPAttackSubGroupUnit::FUN_004637de(time);
}

EECPASGUTransport::EECPASGUTransport(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitTransport;
}

EECPASGUTransport::EECPASGUTransport(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitTransport;
}

EECPASGUTransport::~EECPASGUTransport()
{
}

bool EECPASGUTransport::FUN_0046286f()
{
    return false;
}

void EECPASGUTransport::FUN_00463688(S32 state, U32 time)
{
    EECPAttackSubGroupUnit::FUN_00463688(state, time);
}

bool EECPASGUTransport::FUN_00463b0d(EECPASTargetUnit *target)
{
    return false;
}

// The share of its hit points is meant, but is divided as an integer: 0 as
// soon as it is hurt at all (docs/BUGS.md).
bool EECPASGUTransport::FUN_00463b77()
{
    bool isSo = false;

#ifdef PORT
    KEPT health = mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints;

    if (IsFixed(kFixTransportsEndureScratches))
        health = (KEPT)mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints;
    if (health < 0.85f) {
#else
    if ((KEPT)(mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints) < 0.85f) {
#endif
        isSo = mUnit->mUnknown1dc != NULL;
        if (!isSo)
            for (S32 i = mGroup->mTargets.size() - 1; i >= 0 && !isSo; i--) {
                EEUnitGoal *goal = mGroup->mTargets[i]->mUnit->mCurrentGoal;

                if (goal != NULL && goal->mKind == kGoalAttackUnit)
                    isSo = ((EEUGAttackUnit *)goal)->GetTargetUnit() == mUnit;
            }
    }
    return isSo;
}

bool EECPASGUTransport::FUN_0046428a(S32 condition, U32 time)
{
    return EECPAttackSubGroupUnit::FUN_0046428a(condition, time);
}

void EECPASGUTransport::FUN_004637de(U32 time)
{
    EECPAttackSubGroupUnit::FUN_004637de(time);
}
