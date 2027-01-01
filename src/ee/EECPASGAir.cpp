#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "DbFamily.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCombatManager.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EETown.h"
#include "EEUGAttackUnit.h"
#include "EEUGLocation.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFamilies.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"
#include "../common/Spend.h"

const U32 kAirUpdateTime = 3000;
const float kSafeFlight = 0.9f;                 // how much of its flight time a plane may use
const float kSecond = 0.001f;
const float kChanceOfPrejudice36 = 0.1f;

// (our names) the rows of dbfamily that decide which bombers get a prejudice
enum {
    kRowForFighters = 20,
    kRowForBombers = 32,
    kRowForBombersToo = 36
};

// sets the costs to zero in place, not by a call
#pragma intrinsic(memset)

// (our name) what a group in the air looks for
struct IsAirTarget {
    IsAirTarget(EECPAttackSubGroup *group, EEPlayer *player, bool isAll)
        : mGroup(group), mPlayer(player), mIsAll(isAll)
    {
        mEnemy = group->mTask.GetPlayerNumber();
    }

    bool operator()(EEComplexUnit *unit) const
    {
        if (unit->mPlayer != mPlayer && unit->mHitPoints > 0)
            return FUN_00446026(unit);
        return false;
    }
    bool FUN_00446026(EEComplexUnit *unit) const;

    EECPAttackSubGroup *mGroup;         // 0
    EEPlayer *mPlayer;                  // 4    whose group it is
    S32 mEnemy;                         // 8    the number of whom it's to attack
    bool mIsAll;                        // c    those of his other enemies too
};

// (our names) whether a plane takes off or lands, and can't be sent anywhere
#define IsOnRunway(unit) \
    ((unit)->GetState() == kStateTakeoff || (unit)->GetState() == kStateTaxi || (unit)->GetState() == kStateContinueToTaxi \
        || (unit)->GetState() == kStateDescend || (unit)->GetState() == kStateContinueToDescend || (unit)->GetState() == kStateBrake \
        || (unit)->GetState() == kStateContinueToBrake)

// whether it stands: a plane that's on no tile flies, or is in its airport
inline bool IsStanding(EEComplexUnit *unit, bool isPlane, bool isOnMap)
{
    return (!isPlane || isOnMap) && (unit->mVelocity == 0.0f || unit->GetLocation().GetZ() == unit->mTile->mHeight);
}

EECPASGAir::EECPASGAir(EECPAttackGroup *group, S32 kind) : EECPAttackSubGroup(group, kind)
{
}

EECPASGAir::~EECPASGAir()
{
}

void EECPASGAir::FUN_00459980(std::vector<U32> &classes, std::vector<U32> &units, U16 area, S32 town)
{
    if (mUnknown188 != NULL) {
        mGroup->mCommander->mPersonnel->FUN_00482908(mUnknown188->mNumber);
        mUnknown188->Dereference();
    }

    EETown *where = NULL;

    if (town != 0)
        where = mPlayer->FUN_0055706e(town);
    if (where == NULL)
        mUnknown188 = mGroup->mCommander->mPersonnel->FUN_00482f68(classes, units, area);
    else
        mUnknown188 = mGroup->mCommander->mPersonnel->FUN_00483038(classes, units, town, where->mHull.GetCenter());
    if (mUnknown188 != NULL && mUnknown190->mCombatManager->mUnknown61)
        mUnknown188->mUntil = gPhysicsThread->mTime + 300000;
}

bool EECPASGAir::FUN_004422e8()
{
    bool isSo = false;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (EEWorld::DAT_00918300.GetMap()->GetTile(mUnits[i]->mUnit->mTileX, mUnits[i]->mUnit->mTileY) == NULL) {
            isSo = true;
            break;
        }
    return isSo;
}

void EECPASGAir::FUN_00459b93(const EECPAGTask &task)
{
    EECPAttackSubGroup::FUN_00459b93(task);
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        mUnits[i]->mUnknown81 = true;
}

void EECPASGAir::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
    GE2DPoint at(0.0f, 0.0f);
    EEComplexUnit *enemy = target;

    if (target->mUnknown1d8 != NULL)
        enemy = target->mUnknown1d8;

    bool isOnMap = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(unit->mUnit->mTileX, unit->mUnit->mTileY) != NULL;
    bool isPlane = unit->mUnit->mClass->mClassType == kClassAirplane;
    bool isStanding = IsStanding(unit->mUnit, isPlane, isOnMap);

    if (!unit->FUN_004447a1()) {
        unit->SetTarget(enemy);
        if (isPlane && !isOnMap) {
            unit->mUnknown81 = true;
            unit->mUnit->FUN_005efcf0(kStateInitialAttackState);

            EEUnitGoal *goal = new EEUGAttackUnit(unit->mUnit, enemy, true);

            if (!FUN_0045cbea(unit->mUnit, goal, false, unit->mUnit->GetState()) && goal != NULL)
                delete goal;
        } else if ((!IsOnRunway(unit->mUnit)
                       && (unit->mUnit->mUpgrade->mFlightTime == 0 || unit->mUnit->mFlightTime != 0))
            || isStanding) {
            EEUnitGoal *goal;

            unit->mUnknown81 = false;
            if (unit->mUnit->mClass->mField_224 == 12 || unit->mUnit->mClass->mField_224 == 23) {
                at.SetX((KEPT)enemy->mTileX);
                at.SetY((KEPT)enemy->mTileY);
                goal = new EEUGLocation(at, true, false, false, 0.0f, false, 0);
            } else
                goal = new EEUGAttackUnit(unit->mUnit, enemy, true);
            if (!FUN_0045cbea(unit->mUnit, goal, false, isPlane && isStanding ? kStateTakeoff : kStatePrepareToMove) && goal != NULL)
                delete goal;
        }
    }
}

bool EECPASGAir::FUN_0045ad9b()
{
    U2DPoint<S32> at;

    FUN_0045a524(at, true, false);
    mUnknowne4.mTile = at;
    return true;
}

void EECPASGAir::FUN_0045b4fb()
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        mUnits[i]->mUnit->FUN_005e9664(0);

        EEComplexUnit *home = mUnits[i]->mUnit->mUnknown1d4;

        if (home == NULL)
            home = mUnits[i]->mUnit->mUnknown1d8;
        if (home != NULL)
            for (S32 j = home->FUN_004446d3() - 1; j >= 0; j--)
                home->FUN_005e9664(j);
    }
    EECPAttackSubGroup::FUN_0045b4fb();
}

bool EECPASGAir::FUN_0045bd56()
{
    EECPIntelligencePlayerFile *file = mGroup->mCommander->GetFile(mGroup->mTask.mPlayer);
    float reach = (KEPT)mReach;

    SPEND(15, mUnits.size());
    while (!mUnknown188->FUN_00444767()) {
        EEComplexUnit *unit = mUnknown188->FUN_00444760();

        mUnknown188->FUN_00482028();
        if (unit != NULL) {
            KEPT sight = file->FUN_0047d0d9(unit->mUpgrade->mLineOfSight);

            if (sight > reach)
                reach = sight;

            EECPAttackSubGroupUnit *made = FUN_00455331(unit, this, false);

            made->Slot48();
            mUnits.push_back(made);
        }
    }
    mReach = (S32)reach;
    FUN_0045aa2f();
    mGroup->mCommander->mPersonnel->FUN_00482908(mUnknown188->mNumber);
    mUnknown188->Dereference();
    mUnknown188 = NULL;
    FUN_0045d7bb();
    return true;
}

void EECPASGAir::FUN_004427cb(U32 time)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        mUnits[i]->mUnknown78 = time;
        mUnits[i]->mUnknown81 = true;
    }
    if (mTask.mUnknown30)
        FUN_0045d53b(mTask.mLocation);
}

void EECPASGAir::Slot158(const U2DRectangle<S32> &area, bool isAll)
{
    std::vector<EEComplexUnit *> units;

    if (FUN_00488b73(area, units, IsAirTarget(this, mUnknown190, isAll), true) != 0) {
        mTargets.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--)
            mTargets.push_back(EECPASTargetUnit::FUN_0045b4a7(units[i]));
    }
}

bool IsAirTarget::FUN_00446026(EEComplexUnit *unit) const
{
    bool isSo = false;
    EEUnitClass *unitClass = unit->mClass;

    if (!unit->mUnknown33b
        && (((EEPlayer *)unit->mPlayer)->mPlayerNumber == mEnemy || (mIsAll && mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)))
        && EEUUGetIsUnitClassTargetable(unitClass)) {
        if (unitClass->Slot54()
            && ((unitClass->mIsInSet9 && !unitClass->mUnknown61e) || unitClass->mIndex == kUnitAirportPart
                || unit->FUN_005f3487()))
            isSo = false;
        else if (!unitClass->mField_245
            || (unitClass->mAttack != 0 && unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)) {
            isSo = true;
            // a computer player that is hard sees all
            if (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer->mComputerPlayer))
                isSo = FUN_00631b64(unit, mPlayer, true);
        } else
            isSo = false;
    }
    return isSo;
}

bool EECPASGAir::FUN_0045c8ba(const EECPILocation &place)
{
    EECPILocation there(place);
    bool isSo = false;

    SPEND(12, mUnits.size());
    if (!(mUnits.size() > 0) || !there.FUN_0047c537())
        isSo = true;
    else
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i]->mUnit;

            if (unit->mClass->mClassType == kClassHelicopter) {
                isSo = true;
                break;
            }

            EEUnitClassUpgrade *upgrade = unit->mUpgrade;
            S32 time = upgrade->mFlightTime;
            EEComplexUnit *home = unit->mUnknown1d8;

            if (time > 0 && upgrade->mSpeed > 0.0f) {
                const float &speed = upgrade->mSpeed;
                float reach = (KEPT)(time / 1000) * speed * kSafeFlight * ((KEPT)(time / 1000) * speed * kSafeFlight);

#ifdef PORT
                if (home == NULL)
                    home = unit->mUnknown1d4;
                if (home == NULL)
                    continue;
#endif
                if (home->FUN_004446ae(there.mTile.GetX(), there.mTile.GetY()) <= reach) {
                    isSo = true;
                    break;
                }
            }
        }
    return isSo;
}

S32 EECPASGAir::FUN_004429fa(const EECPILocation &place)
{
    S32 count = FUN_00409870();

    for (U32 i = 0; i < FUN_00409870(); i++) {
        EEComplexUnit *unit = FUN_00409883(i);
        EEUnitClassUpgrade *upgrade = unit->mUpgrade;
        EEComplexUnit *home = unit->mUnknown1d8;

        if (home == NULL)
            home = unit->mUnknown1d4;
        if (home != NULL && home->mTileX != kOffTheMap) {
            S32 time = upgrade->mFlightTime;

            if (time > 0 && upgrade->mSpeed > 0.0f) {
                const float &speed = upgrade->mSpeed;
                float reach = (KEPT)time * kSecond * speed * kSafeFlight * ((KEPT)time * kSecond * speed * kSafeFlight);

                if (home->FUN_004446ae(place.mTile.GetX(), place.mTile.GetY()) >= reach)
                    count--;
            }
        }
    }
    return count;
}

bool EECPASGAir::FUN_0045cbea(EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state)
{
    bool isDone = false;

    if (unit != NULL && unit->mHitPoints > 0 && !unit->mUnknown33b && (unit->mTileX != kOffTheMap || unit->mUnknown1d8 != NULL)) {
        unit->FUN_005f05bd(goal, isBefore, 0);
        unit->EnterState(state);
        isDone = true;
    }
    return isDone;
}

void EECPASGAir::FUN_00442b2b()
{
    bool isNew = mUnknown188 != NULL;

    SPEND(9, mUnits.size());
    if (mUnknown188 != NULL)
        FUN_0045bd56();
    if (!mTask.mUnknown30)
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i]->mUnit;

            mUnits[i]->FUN_00406d8f();
            mUnits[i]->mUnknown81 = true;
            if (!isNew && EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY) != NULL)
                unit->SetFlightTime(0);
        }
}

void EECPASGAir::FUN_0045cc81()
{
    SPEND(9, mUnits.size());
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1()) {
            if (mUnits[i]->mUnit->mUnknown1d8 == NULL)
                mUnits[i]->mUnit->SetFlightTime(0);
            else
                mUnits[i]->mUnit->mUnknown1d8->FUN_005e9664(0);
            mUnits[i]->mUnit->FUN_005e9664(0);
        }
    EECPAttackSubGroup::FUN_0045cc81();
}

void EECPASGAir::FUN_0045e6d1(U32 state, U32 time)
{
    U32 old = mState;

    mState = state;
    switch (state) {
    case kGroupIdle:
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        FUN_00442b2b();
        break;
    case kGroupAsks:
        break;
    case kGroupLeaves:
        FUN_0045cc81();
        break;
    case kGroupState4001:
        FUN_004427cb(time);
        break;
    case kGroupGuards:
        FUN_0045e672(time);
        break;
    case kGroupAttacks:
        FUN_00459c62(time);
        break;
    default:
        mState = old;
        EECPAttackSubGroup::FUN_0045e6d1(state, time);
    }
}

void EECPASGAir::FUN_0045eb89(U32 time)
{
    if (mNextTargets <= time && mUnits.size() > 0)
        FUN_0045be53(true);
    else
        FUN_0045ef78(time);
    FUN_0045f154(time);
    switch (mState) {
    case kGroupIdle:
        if (!FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupAsks, time);
        else if (!FUN_0045edf6(time)) {
            if (FUN_0045e888(kGroupIfReturns, time))
                FUN_0045e6d1(kGroupLeaves, time);
            else if (FUN_0045e888(kGroupIfTaskGoesOn, time))
                FUN_0045e6d1(kGroupState4001, time);
            else
                FUN_0045e6d1(kGroupIdle, time);
        }
        break;
    case kGroupAsks:
        if (FUN_0045e888(kGroupIfNoneCame, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasUnits, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupLeaves:
        break;
    case kGroupSplits:
        if (FUN_0045e888(kGroupIfAlways, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState4001:
        if (!FUN_0045edf6(time) && !FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupGuards:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (!FUN_0045e888(kGroupIfHasTargets, time) && FUN_0045e888(kGroupIfTargetNear, time))
            FUN_0045e6d1(kGroupPatrols, time);
        break;
    case kGroupFollows:
        if (FUN_0045e888(kGroupIfNever, time))
            FUN_0045e6d1(kGroupFollows, time);
        else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfNotThere, time))
            FUN_0045e6d1(kGroupState4001, time);
        break;
    case kGroupReturns:
        break;
    case kGroupPatrols:
        if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupGuards, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupAttacks:
        if (FUN_0045e888(kGroupIfAttackOver, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    }
    mNextUpdate = time + kAirUpdateTime;
}

bool EECPASGAir::FUN_00443050(const EECPILocation &place)
{
    bool isSo = FUN_004429fa(place) != 0;

    return isSo;
}

S32 EECPASGAir::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    EECPILocation unused;

    return EECPAttackSubGroup::FUN_0045cfea(major, minor, file);
}

void EECPASGAir::FUN_0045d347()
{
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mUnknowncc.mTile) != NULL)
        FUN_0045d53b(mUnknowncc);
}

bool EECPASGAir::FUN_004430b6(bool withAll, bool isOneEach, bool isDropped)
{
    bool isSo = false;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--)
        mUnits[i]->mUnknown74 = 0;
    for (i = mTargets.size() - 1; i >= 0; i--) {
        if (isSo && !withAll)
            return isSo;
        mTargets[i]->mUnknown10 = 0;
        for (S32 j = mUnits.size() - 1; j >= 0 && (!isSo || !isOneEach); j--)
            if (mUnits[j]->FUN_00463b0d(mTargets[i])) {
                mTargets[i]->mUnknown10++;
                isSo = true;
            }
    }
    if (withAll && isDropped)
        for (i = mTargets.size() - 1; i >= 0; i--)
            if (mTargets[i]->mUnknown10 == 0) {
                EECPASTargetUnit *target = mTargets[i];

                mTargets.erase(mTargets.begin() + i);
                EECPASTargetUnit::FUN_0045b4cb(target);
            }
    return isSo;
}

void EECPASGAir::FUN_0045b045(const U2DPoint<S32> &from, const U2DPoint<S32> &to, float *costs)
{
    memset(costs, 0, kWayCosts * sizeof(float));
}

void EECPASGAir::FUN_0045d53b(const EECPILocation &place)
{
    GE2DPoint point(0.0f, 0.0f);
    EECPILocation there(place);
    bool isForced = mTask.mUnknown30 && mTask.mUnknown2c != 3;

    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL
        && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        there.FUN_0047c879();
    point.SetX((KEPT)there.mTile.GetX());
    point.SetY((KEPT)there.mTile.GetY());
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) != NULL)
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (!mUnits[i]->FUN_004447a1()) {
                EECPAttackSubGroupUnit *unit = mUnits[i];
                bool isOnMap = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(unit->mUnit->mTileX, unit->mUnit->mTileY) != NULL;
                bool isPlane = unit->mUnit->mClass->mClassType == kClassAirplane;
                bool isStanding = IsStanding(unit->mUnit, isPlane, isOnMap);

                if (isPlane && !isOnMap) {
                    unit->mUnit->FUN_005efcf0(kStatePrepareToMove);
                    unit->mUnit->FUN_005efcf0(kStatePrepareToMove);

                    EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

                    if (!FUN_0045cbea(unit->mUnit, goal, false, unit->mUnit->GetState()) && goal != NULL)
                        delete goal;
                } else if (!IsOnRunway(unit->mUnit)) {
                    EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

                    if (!FUN_0045cbea(unit->mUnit, goal, false, isPlane && isStanding ? kStateTakeoff : kStatePrepareToMove)
                        && goal != NULL)
                        delete goal;
                }
            }
}

void EECPASGAir::FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced)
{
    GE2DPoint point(0.0f, 0.0f);
    EECPILocation there(place);

    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        there.FUN_0047c879();
    if (unit != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) != NULL) {
        point.SetX((KEPT)there.mTile.GetX() + 0.5f);
        point.SetY((KEPT)there.mTile.GetY() + 0.5f);

        bool isOnMap = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(unit->mUnit->mTileX, unit->mUnit->mTileY) != NULL;
        bool isPlane = unit->mUnit->mClass->mClassType == kClassAirplane;
        bool isStanding = IsStanding(unit->mUnit, isPlane, isOnMap);

        if (isPlane && !isOnMap) {
            unit->mUnit->FUN_005efcf0(kStatePrepareToMove);
            unit->mUnit->FUN_005efcf0(kStatePrepareToMove);

            EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

            if (!FUN_0045cbea(unit->mUnit, goal, false, unit->mUnit->GetState()) && goal != NULL)
                delete goal;
        } else if (!IsOnRunway(unit->mUnit)) {
            EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

            if (!FUN_0045cbea(unit->mUnit, goal, false, isPlane && isStanding ? kStateTakeoff : kStatePrepareToMove) && goal != NULL)
                delete goal;
        }
    }
}

void EECPASGAir::Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    EERouteFactors factors(0.0f);
    Passable_0061e60c all;
    Passable_0061e60c passable;

    passable.SetAll();
    mWay.clear();
    FUN_0045a2a7();
    FUN_0045b045(from, to, &factors.mForest);

    EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner *modifier =
        new EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner(this, factors);

    mSearch = DAT_00917d00.FUN_004a15e7(mPlayer->GetPlayerNumber(), from, to, passable, 2, -1, modifier, false);
    mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    if (modifier != NULL)
        modifier->Dereference();
}

void EECPASGAir::FUN_00443899(const std::vector<EECPILocation> &places, std::vector<EECPILocation> &targets)
{
    EEInfluenceTable *influence = EEWorld::DAT_00918300.GetInfluence();

    targets.clear();
    targets.reserve(places.size());
    for (S32 i = places.size() - 1; i >= 0; i--)
#ifdef PORT
        if (mPlayer->PlaysFair() ? mPlayer->GetKnownStrength(FUN_004447b7()->mPlayerNumber, places[i].mTile, 0) != 0
                                       && FUN_00443050(places[i])
                                 : influence->FUN_004446ef(FUN_004447b7()->mPlayerNumber, places[i].mTile) != 0
                                       && FUN_00443050(places[i]))
#else
        if (influence->FUN_004446ef(FUN_004447b7()->mPlayerNumber, places[i].mTile) != 0 && FUN_00443050(places[i]))
#endif
            targets.push_back(places[i]);
}

void EECPASGAir::Slot198()
{
    std::vector<EECPAttackSubGroupUnit *> bombers;
    std::vector<EECPAttackSubGroupUnit *> fighters;
    EECPAttackSubGroupUnitPrejudice forBuildings;
    EECPAttackSubGroupUnitPrejudice for13;
    EECPAttackSubGroupUnitPrejudice for14;
    float chance13 = gPhysicsThread->FUN_005531a8(0.15f, 0.4f);
    float chance14 = gPhysicsThread->FUN_005531a8(0.35f, 0.7f);
    S32 i;

    forBuildings.mUnknownc = 36;
    for13.mUnknown8 = 13;
    for14.mUnknown8 = 14;
    for (i = mUnits.size() - 1; i >= 0; i--) {
        mUnits[i]->mUnknown14.clear();
        if (!mUnits[i]->mUnit->mClass->FUN_00404b37()) {
            if (mUnits[i]->mKind == kSubGroupUnitBomber)
                bombers.push_back(mUnits[i]);
            else if (mUnits[i]->mKind == kSubGroupUnitFighter)
                fighters.push_back(mUnits[i]);
        }
    }
    for (i = bombers.size() - 1; i >= 0; i--) {
        if (DAT_008d200c[kRowForBombersToo][bombers[i]->mUnit->mClass->mAmmoType] > 0.0f
            && gPhysicsThread->FUN_004446a5() <= kChanceOfPrejudice36)
            bombers[i]->mUnknown14.push_back(forBuildings);
        if (DAT_008d200c[kRowForBombers][bombers[i]->mUnit->mClass->mAmmoType] > 0.0f
            && gPhysicsThread->FUN_004446a5() <= chance13)
            bombers[i]->mUnknown14.push_back(for13);
    }
    for (i = fighters.size() - 1; i >= 0; i--)
        if (DAT_008d200c[kRowForFighters][fighters[i]->mUnit->mClass->mAmmoType] > 0.0f
            && gPhysicsThread->FUN_004446a5() <= chance14)
            fighters[i]->mUnknown14.push_back(for14);
}

bool EECPASGAir::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo;

    switch (condition) {
    case kGroupIfHasUnits:
        isSo = FUN_00459aad();
        break;
    case kGroupIfTaskGoesOn:
        isSo = FUN_0045f1a3(time);
        break;
    case kGroupIf2000:
        isSo = FUN_0045f1a3(time);
        break;
    case kGroupIf2003:
        isSo = FUN_0045f1a3(time);
        break;
    case kGroupIf2001:
        isSo = FUN_0045b1c9() == 0;
        break;
    case kGroupIf2002:
        isSo = !FUN_0045f1a3(time);
        break;
    default:
        isSo = EECPAttackSubGroup::FUN_0045e888(condition, time);
    }
    return isSo;
}

bool EECPASGAir::FUN_0045f234(U32 time)
{
    bool isSo = EEWorld::DAT_00918300.GetInfluence()->FUN_004446ef(mTask.GetPlayerNumber(), mTask.mLocation.mTile) != 0;

#ifdef PORT
    if (mPlayer->PlaysFair())
        isSo = mPlayer->GetKnownStrength(mTask.GetPlayerNumber(), mTask.mLocation.mTile, 0) != 0;
#endif
    return isSo;
}

bool EECPASGAir::FUN_0045f4f5(U32 time)
{
    U2DRectangle<S32> area;
    bool goesOn = true;

    if (mNextGuard < time)
        switch (mTask.mUnknown28) {
        case kTaskGuardPlace:
            goesOn = false;
            if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTask.mLocation.mTile) != NULL) {
                area.SetTopLeft(EEWorld::DAT_00918300.GetInfluence()->FUN_0046138c(mTask.mLocation.mTile));
                area.SetBottomRight(area.GetTopLeft());

                U2DPoint<S32> from = area.GetTopLeft();

                area.SetTopLeft(U2DPoint<S32>(from.GetX() - 2, from.GetY() - 2));

                U2DPoint<S32> to = area.GetBottomRight();

                area.SetBottomRight(U2DPoint<S32>(to.GetX() + 2, to.GetY() + 2));
                goesOn = EEWorld::DAT_00918300.GetInfluence()->FUN_004a0651(mPlayer->GetPlayerNumber(), area, false) != 0;
#ifdef PORT
                if (mPlayer->PlaysFair())
                    goesOn = mPlayer->GetKnownStrength(-1, mTask.mLocation.mTile, 2) != 0;
#endif
                if (goesOn)
                    mNextGuard = gPhysicsThread->FUN_005531c2(15000, 180000) + time;
            }
            break;
        case kTaskGuardUnit:
            mNextGuard = gPhysicsThread->FUN_005531c2(15000, 180000) + time;
            if (mTask.mTarget == NULL || mTask.mTarget->mHitPoints <= 0)
                goesOn = false;
            break;
        default:
            if (gPhysicsThread->mRandom.Generate() > 0.65f && mTask.mUnknown2c == 1)
                goesOn = false;
            else
                mNextGuard = gPhysicsThread->FUN_005531c2(15000, 180000) + time;
        }
    return goesOn;
}

KEPT EECPASGAir::SlotA8()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardChokepointAirShare : 0.0f;
}

KEPT EECPASGAir::SlotB0()
{
    return 1.0f;
}

KEPT EECPASGAir::SlotB4()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardTownShare : 0.0f;
}

KEPT EEComplexUnit::FUN_004446ae(S32 x, S32 y)
{
    KEPT distanceX = mModel.GetLocation().GetX() - x;
    KEPT distanceY = mModel.GetLocation().GetY() - y;
    return distanceX * distanceX + distanceY * distanceY;
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
bool (IsAirTarget::*gIsAirTarget)(EEComplexUnit *) const = &IsAirTarget::operator();
#endif
