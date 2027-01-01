#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "DbFamily.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EEAIPathSubSector.h"
#include "EECPAGOrder.h"
#include "EECPAttackCommander.h"
#include "EECPAttackFormation.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCombatManager.h"
#include "EECPPersonnel.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitFamilies.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"
#include "../common/Spend.h"

#include <algorithm>
#include <map>

const U32 kNearPlace = 64;                      // squared
const U32 kNotFar = 900;                        // squared, too
const U32 kRowForSubmarines = 3;                // of dbfamily: a submarine that does harm by it attacks buildings

// (our name) what ships look for
struct IsSeaTarget {
    IsSeaTarget(EECPAttackSubGroup *group, EEPlayer *player, bool isAll, bool isSubmarine, bool withBuildings, bool withWalls)
        : mGroup(group), mPlayer(player), mIsAll(isAll), mIsSubmarine(isSubmarine), mWithBuildings(withBuildings),
          mWithWalls(withWalls)
    {
        mEnemy = group->mTask.GetPlayerNumber();
    }

    bool operator()(EEComplexUnit *unit) const
    {
        if (unit->mPlayer != mPlayer && unit->mHitPoints > 0)
            return FUN_00446124(unit);
        return false;
    }
    bool FUN_00446124(EEComplexUnit *unit) const;
    bool FUN_004462ad(EEComplexUnit *unit) const;                   // the same for submarines

    EECPAttackSubGroup *mGroup;         // 0
    EEPlayer *mPlayer;                  // 4    whose group it is
    S32 mEnemy;                         // 8    the number of whom it's to attack
    bool mIsAll;                        // c    those of his other enemies too
    bool mIsSubmarine;                  // d
    bool mWithBuildings;                // e    only for submarines
    bool mWithWalls;                    // f
};

EECPASGSea::EECPASGSea(EECPAttackGroup *group, S32 kind) : EECPAttackSubGroup(group, kind)
{
}

EECPASGSea::~EECPASGSea()
{
}

void EECPASGSea::FUN_00459980(std::vector<U32> &classes, std::vector<U32> &units, U16 area, S32 town)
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

bool EECPASGSea::FUN_0045a524(U2DPoint<S32> &tile, bool withLocked, bool isNow)
{
    return EECPAttackSubGroup::FUN_0045a524(tile, withLocked, isNow);
}

S32 EECPASGSea::FUN_0045b1c9()
{
    return mTargets.size() + mLesserTargets.size();
}

S32 EECPASGSea::FUN_0044e836()
{
    S32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mUnit != NULL && mUnits[i]->mUnit->mClass->mField_224 == kFamily21)
            count++;
    return count;
}

bool EECPASGSea::FUN_0045bd56()
{
    SubGroupUnitsByArea areas;
    SubGroupUnitsByArea::iterator at;
    EECPAGOrder order;
    bool isDone = EECPAttackSubGroup::FUN_0045bd56();

    SPEND(8, mUnits.size());
    if (isDone && mUnits.size() > 1) {
        FUN_0045b9bd(areas, true);
        if (areas.size() > 1) {
            order.mKind = kOrderSplit;
            order.FUN_00441f22(this);
            order.mIsSet = true;
            mGroup->mOrders.push_back(order);
        }
        for (at = areas.begin(); at != areas.end(); ++at)
            delete (*at).second;
    }
    FUN_0045d7bb();
    return isDone;
}

void EECPASGSea::Slot158(const U2DRectangle<S32> &area, bool isAll)
{
    std::vector<EEComplexUnit *> units;

    if (FUN_00488b73(area, units, IsSeaTarget(this, mUnknown190, isAll, false, false, mUnknown1e1), true) != 0) {
        mTargets.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EECPASTargetUnit *target = EECPASTargetUnit::FUN_0045b4a7(units[i]);
            EEUnitClass *unitClass = units[i]->mClass;

            if (unitClass->mIsInSet9 && !unitClass->mUnknown61e)
                mLesserTargets.push_back(target);
            else {
                mTargets.push_back(target);
                if (unitClass->mUnknown61e || unitClass->mClassType == kClassGate
                    || (target->mUnit->FUN_0040dce7() != NULL
                        && target->mUnit->FUN_0040dce7()->mData->mKind == kTechWonder)) {
                    target = EECPASTargetUnit::FUN_0045b4a7(units[i]);
                    mLesserTargets.push_back(target);
                }
            }
        }
    }
}

bool IsSeaTarget::FUN_00446124(EEComplexUnit *unit) const
{
    bool isSo = false;
    EEUnitClass *unitClass = unit->mClass;

    if (mIsSubmarine)
        isSo = FUN_004462ad(unit);
    else if (!unit->mUnknown33b
        && (((EEPlayer *)unit->mPlayer)->mPlayerNumber == mEnemy || (mIsAll && mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)))
        && EEUUGetIsUnitClassTargetable(unitClass)) {
        bool isWorthIt = true;

        if (unitClass->Slot54() && !unit->FUN_005f3487()) {
            if (unitClass->mIsInSet9) {
                if (!unitClass->mUnknown61e || !mWithWalls) {
                    // walls only where ships get to
                    isWorthIt = false;
                    if (mWithWalls && mGroup->mUnknown190->mDifficulty != 0) {
                        EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(unit);

                        if (continent != NULL)
                            isWorthIt = std::binary_search(continent->mShore.begin(), continent->mShore.end(), unit->GetTilePoint());
                    }
                }
            } else
                isWorthIt = unitClass->mIndex != kUnitAirportPart;
        }
        if (isWorthIt
            && (!unitClass->mField_245
                || (unitClass->mAttack != 0 && unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit))) {
            isSo = true;
            // a computer player that is hard sees all
            if (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer->mComputerPlayer))
                isSo = FUN_00631b64(unit, mPlayer, true);
        } else
            isSo = false;
    }
    return isSo;
}

bool IsSeaTarget::FUN_004462ad(EEComplexUnit *unit) const
{
    EEUnitClass *unitClass = unit->mClass;
    bool isSo = false;

    if (!unit->mUnknown33b
        && (((EEPlayer *)unit->mPlayer)->mPlayerNumber == mEnemy || (mIsAll && mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)))
        && EEUUGetIsUnitClassTargetable(unitClass)) {
        isSo = true;
        if (unitClass->Slot54()) {
            if (unitClass->mIndex == kUnitAirportPart || unit->FUN_005f3487())
                isSo = false;
            else
                isSo = mWithBuildings;
        }
        if (isSo == true) {
            if (!unitClass->mField_245
                || (unitClass->mAttack != 0 && unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)) {
                isSo = true;
                if (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer->mComputerPlayer))
                    isSo = FUN_00631b64(unit, mPlayer, true);
            } else
                isSo = false;
        }
    }
    return isSo;
}

bool EECPASGSea::FUN_0045c8ba(const EECPILocation &place)
{
    bool isSo = true;

    if (mUnits.size() > 0) {
        U16 area = DAT_00917bc8.FUN_00425f9f(mUnits[0]->mUnit->GetTilePoint(), 1);

        isSo = DAT_00917bc8.FUN_00425f9f(place.mTile, 1) == area;
    }
    return isSo;
}

bool EECPASGSea::FUN_0044eb3b(const EECPILocation &place)
{
    return EECPAttackSubGroup::FUN_0045c821(place);
}

bool EECPASGSea::FUN_0045c821(const EECPILocation &place)
{
    EEAIPathSubSector *there = place.FUN_0044f641();
    U2DPoint<S32> at;
    bool isHere = FUN_0045a524(at, true, false);

    if (isHere && at.GetX() != kOffTheMap) {
        EEAIPathSubSector *here = DAT_00917bc8.FUN_0044f62e(at);

        if (here != NULL) {
            if (here == there || (U32)at.DistanceToSquared(place.mTile) <= kNearPlace)
                isHere = true;
            else {
                isHere = false;
                if (here->FUN_0041e7c3(there))
                    isHere = FUN_0045c762();
                else if (there == NULL)
                    isHere = true;
                else if (!mPassable.mIsPassable[there->mKind])
                    isHere = (U32)at.DistanceToSquared(place.mTile) <= kNotFar;
            }
        }
    }
    return isHere;
}

void EECPASGSea::FUN_0045e6d1(U32 state, U32 time)
{
    U32 old = mState;

    mState = state;
    switch (state) {
    case kGroupIdle:
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        break;
    case kGroupSplits:
        FUN_0045bb4c(true);
        break;
    case kGroupGoes:
        mUnknowncc = mTask.mLocation;
        FUN_0045d347();
        break;
    case kGroupState5000:
        break;
    case kGroupState6000:
        FUN_0045f70e(time);
        break;
    case kGroupGuards:
        FUN_0045e672(time);
        break;
    case kGroupState6003:
    case kGroupState6004:
        FUN_0045bbb7(false);
        break;
    case kGroupFollows:
        FUN_0045ec4e(time);
        break;
    default:
        mState = old;
        EECPAttackSubGroup::FUN_0045e6d1(state, time);
    }
}

void EECPASGSea::FUN_0045eb89(U32 time)
{
    bool isDone;

    if (mNextTargets <= time && mUnits.size() > 0)
        FUN_0045be53(true);
    else
        FUN_0045ef78(time);
    FUN_0045f154(time);
    switch (mState) {
    case kGroupIdle:
        if (!FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupAsks, time);
        else if (FUN_0045e888(kGroupIfSplit, time))
            FUN_0045e6d1(kGroupSplits, time);
        else if (!FUN_0045edf6(time)) {
            // what its task is for, though the group on its own wouldn't do it
            isDone = false;
            if (mTask.mUnknown30)
                switch (mTask.mUnknown28) {
                case kTaskGuard:
                case kTaskGuardPlace:
                case kTaskGuardUnit:
                    FUN_0045e6d1(kGroupGuards, time);
                    isDone = true;
                    break;
                case kTaskAttack:
                    FUN_0045e6d1(kGroupAttacks, time);
                    isDone = true;
                    break;
                case kTaskFor6003:
                    FUN_0045e6d1(kGroupState6003, time);
                    isDone = true;
                    break;
                case kTaskFor6005:
                    FUN_0045e6d1(kGroupState6005, time);
                    isDone = true;
                    break;
                case kTaskAttackUnit:
                case kTaskKillUnit:
                    FUN_0045e6d1(kGroupFollows, time);
                    isDone = true;
                    break;
                case kTaskReturn:
                    FUN_0045e6d1(kGroupReturns, time);
                    isDone = true;
                    break;
                }
            if (!isDone) {
                if (FUN_0045e888(kGroupIfHasTargets, time))
                    FUN_0045e6d1(kGroupFights, time);
                else if (FUN_0045e888(kGroupIfReturns, time))
                    FUN_0045e6d1(kGroupReturns, time);
                else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
                    FUN_0045e6d1(kGroupIdle, time);
            }
        }
        break;
    case kGroupAsks:
        if (FUN_0045e888(kGroupIfNoneCame, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasUnits, time))
            FUN_0045e6d1(kGroupGathers, time);
        break;
    case kGroupGathers:
        if (!FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupReturns, time);
        else if (FUN_0045e888(kGroupIfGathered, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupSplits:
        if (FUN_0045e888(kGroupIfAlways, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupGoes:
        break;
    case kGroupFights:
        if (!FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupIdle, time);
        else
            FUN_0045edf6(time);
        break;
    case kGroupGuards:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfTargetNear, time))
            FUN_0045e6d1(kGroupPatrols, time);
        break;
    case kGroupFollows:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (FUN_0045e888(kGroupIfNever, time))
            FUN_0045e6d1(kGroupFollows, time);
        else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupReturns:
        if (FUN_0045e888(kGroupIfHome, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        break;
    case kGroupAttacks:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (FUN_0045e888(kGroupIfGuards, time))
            FUN_0045e6d1(kGroupGuards, time);
        else if (FUN_0045e888(kGroupIfTarget, time))
            FUN_0045e6d1(kGroupFollows, time);
        else if (FUN_0045e888(kGroupIfAttackOver, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
#ifdef PORT
    case kGroupPatrols:                 // as on land
        if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupGuards, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
#endif
    default:
        FUN_0045e6d1(kGroupIdle, time);
    }
    mNextUpdate = time;
}

bool EECPASGSea::FUN_0045ccc3()
{
    S32 count = FUN_0044e836();

    if (count != 0 && count != FUN_00409870())
        return true;
    return false;
}

bool EECPASGSea::FUN_0045eb9b(const EECPAGTask &task)
{
    bool isSo = task.mUnknown30;

    if (isSo == true && task.mUnknown28 == kTaskGuard) {
        isSo = false;

        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(task.mLocation.mTile.GetX(), task.mLocation.mTile.GetY());

        if (continent != NULL)
            isSo = continent->mKind == kContinentWater;
    }
    return isSo;
}

S32 EECPASGSea::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    return EECPAttackSubGroup::FUN_0045cfea(major, minor, file);
}

void EECPASGSea::FUN_0045d53b(const EECPILocation &place)
{
    EECPAttackSubGroup::FUN_0045d53b(place);
}

void EECPASGSea::Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    EERouteFactors factors(0.0f);

    FUN_0045b045(from, to, &factors.mForest);
    mPassable.mIsPassable[kPathAreaWall] = true;
    mPassable.mIsPassable[kPathAreaGate] = true;
    mWay.clear();
    FUN_0045a2a7();

    EEAIGPGModifierSeaRoutePlanner *modifier = new EEAIGPGModifierSeaRoutePlanner(mPlayer->GetPlayerNumber(), this, factors);

    mSearch = DAT_00917d00.FUN_004a15e7(mPlayer->GetPlayerNumber(), from, to, mPassable, 2, -1, modifier, false);
    mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    modifier->Dereference();
}

bool EECPASGSea::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case kGroupIfGuards:
        if (mTask.mUnknown30)
            switch (mTask.mUnknown28) {
            case kTaskGuard:
            case kTaskGuardPlace:
            case kTaskGuardUnit:
                isSo = true;
            }
        break;
    default:
        isSo = EECPAttackSubGroup::FUN_0045e888(condition, time);
    }
    return isSo;
}

bool EECPASGSea::FUN_0045f234(U32 time)
{
    bool isSo = EEWorld::DAT_00918300.GetInfluence()->FUN_004446ef(mTask.GetPlayerNumber(), mTask.mLocation.mTile) != 0;

#ifdef PORT
    if (mPlayer->PlaysFair())
        isSo = mPlayer->GetKnownStrength(mTask.GetPlayerNumber(), mTask.mLocation.mTile, 0) != 0;
#endif
    return isSo;
}

bool EECPASGSea::FUN_0045f4f5(U32 time)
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
                    mNextGuard = gPhysicsThread->FUN_005531c2(5000, 35000) + time;
            }
            break;
        case kTaskGuardUnit:
            mNextGuard = gPhysicsThread->FUN_005531c2(5000, 35000) + time;
            if (mTask.mTarget == NULL || mTask.mTarget->mHitPoints <= 0)
                goesOn = false;
            break;
        default:
            if (gPhysicsThread->mRandom.Generate() > 0.35f && (mTask.mUnknown2c == 1 || mTask.mUnknown2c == 0))
                goesOn = false;
            else
                mNextGuard = gPhysicsThread->FUN_005531c2(5000, 35000) + time;
        }
    return goesOn;
}

bool EECPASGSea::FUN_0045f6f5(U32 time)
{
    bool goesOn = false;

    if (mTask.mTarget != NULL && mTask.mTarget->mHitPoints > 0) {
        if (mTask.mUnknown2c != 3)
            goesOn = mNextFollow < time;
        else
            goesOn = true;
    }
    return goesOn;
}

void EECPASGSea::FUN_0045bcea(EECPILocation &place)
{
    U2DPoint<S32> at;

    FUN_0045a524(at, true, true);

    float facing = FUN_0062d563(at, place.mTile);

    mFormation->FUN_0045206d();
    mFormation->mUnknown18 = true;
    for (S32 i = mFormation->FUN_0040dd91() - 1; i >= 0; i--)
        mFormation->mNodes[i]->mUnknown6c = 2.0f;
    mFormation->FUN_00452c88(place, facing);
}

void EECPASGSea::FUN_0045bfc9(std::vector<EEComplexUnit *> &units)
{
    std::multimap<S32, EECPAttackSubGroupUnit *> families;
    std::multimap<S32, EECPAttackSubGroupUnit *>::iterator family;
    SubGroupUnitsByArea areas;
    SubGroupUnitsByArea::iterator at;
    S32 half = GetUnitCount() / 2U;
    bool isDone = false;
    S32 i;

    if (mUnits.size() > 1) {
        FUN_0045b9bd(areas, true);
        if (areas.size() > 1) {
            std::vector<EECPAttackSubGroupUnit *> *most = NULL;

            for (at = areas.begin(); at != areas.end(); ++at)
                if (most == NULL || (*at).second->size() > most->size())
                    most = (*at).second;
            if (most != NULL) {
                for (i = most->size() - 1; i >= 0; i--)
                    units.push_back((*most)[i]->GetUnit());
                isDone = true;
            }
        }
    }
    if (!isDone && (U32)GetUnitCount() > 1) {
        for (i = GetUnitCount() - 1; i >= 0; i--)
            families.insert(std::pair<S32, EECPAttackSubGroupUnit *>(FUN_00409883(i)->mClass->mField_224, FUN_004098ac(i)));
        for (family = families.begin(); family != families.end(); ++family)
            if ((*family).first == kFamily21)
                units.push_back((*family).second->GetUnit());
        if (units.size() == families.size() && units.size() > 1)
            units.pop_back();
        if (units.empty() && (S32)(FUN_00409870() - half) > 0)
            for (i = half - 1; i >= 0; i--) {
                EEComplexUnit *unit = FUN_00409883(i);

                if (unit != NULL)
                    units.push_back(unit);
            }
    }
    for (at = areas.begin(); at != areas.end(); ++at)
        delete (*at).second;
}

EECPASGSubmarine::EECPASGSubmarine(EECPAttackGroup *group, S32 kind) : EECPASGSea(group, kind), mUnknown1e4(false)
{
}

EECPASGSubmarine::~EECPASGSubmarine()
{
}

void EECPASGSubmarine::FUN_0045a1b0()
{
    mUnknown1e4 = false;
    EECPAttackSubGroup::FUN_0045a1b0();
}

bool EECPASGSubmarine::FUN_0045073e()
{
    mUnknown1e4 = false;
    for (S32 i = mUnits.size() - 1; i >= 0 && !mUnknown1e4; i--)
        mUnknown1e4 = DAT_008d200c[kRowForSubmarines][mUnits[i]->mUnit->mClass->mAmmoType] != 0.0f;
    return mUnknown1e4;
}

void EECPASGSubmarine::Slot158(const U2DRectangle<S32> &area, bool isAll)
{
    std::vector<EEComplexUnit *> units;

    if (FUN_00488b73(area, units, IsSeaTarget(this, mUnknown190, isAll, true, mUnknown1e4, mUnknown1e1), true) != 0) {
        mTargets.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--)
            mTargets.push_back(EECPASTargetUnit::FUN_0045b4a7(units[i]));
    }
}

void EECPASGSubmarine::FUN_0045d7bb()
{
    EECPAttackSubGroup::FUN_0045d7bb();
    FUN_0045073e();
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
bool (IsSeaTarget::*gIsSeaTarget)(EEComplexUnit *) const = &IsSeaTarget::operator();
#endif
