// A computer player's groups in space.
#define U2DPOINT_INLINE
#include "EECPASGSpace.h"

#include "../ee/EEAIContinent.h"
#include "../ee/EEAIContinentManager.h"
#include "../ee/EEAIFOContinentScreen.h"
#include "../ee/EEAIGraphPathGoalModifiers.h"
#include "../ee/EECPAGOrder.h"
#include "../ee/EECPAttackCommander.h"
#include "../ee/EECPAttackGroup.h"
#include "../ee/EECPCivilizationManager.h"
#include "../ee/EECPCombatManager.h"
#include "../ee/EECPCombatStrategy.h"
#include "../ee/EECPUnitRequirement.h"
#include "../ee/EECPUnitSelectionGroup.h"
#include "../ee/EECPUnitSelector.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEComputerPlayer.h"
#include "../ee/EEPathManager.h"
#include "../ee/EEPhysics.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUGAttackUnit.h"
#include "../ee/EEUGLocation.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitClassUpgrade.h"
#include "../ee/EEWorld.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitClassRows.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace {

const U32 kFighterUpdateTime = 3000;
const S32 kSpaceEpoch = 14;

// the area of space that a tile is in, 0 for none
U16 GetSpaceArea(const U2DPoint<S32> &tile)
{
    return DAT_00917bc8.FUN_00425f9f(tile, EEAIContinentManager::kFindSpaceAreas);
}

// for a unit in another one, that of the other
U16 GetSpaceArea(EEComplexUnit *unit)
{
    return GetSpaceArea((unit->mUnknown1d8 != NULL ? unit->mUnknown1d8 : unit)->GetTilePoint());
}

typedef std::map<U16, std::vector<EECPAttackSubGroupUnit *> > UnitsBySpace;

// those outside of carriers
void SortBySpace(const std::vector<EECPAttackSubGroupUnit *> &units, UnitsBySpace &areas)
{
    for (EECPAttackSubGroupUnit *unit : units)
        if (unit->mUnit->mUnknown1d8 == NULL)
            areas[GetSpaceArea(unit->mUnit)].push_back(unit);
}

bool IsOnRunway(EEComplexUnit *unit)
{
    S32 state = unit->GetState();

    return state == kStateTakeoff || state == kStateTaxi || state == kStateContinueToTaxi
        || (state >= kStateDescend && state <= kStateContinueToBrake);
}

bool IsOnMap(EEComplexUnit *unit)
{
    return EEWorld::DAT_00918300.GetMap()->FUN_004039ac(unit->mTileX, unit->mTileY) != NULL;
}

// whether it has landed: one that's on no tile is in its carrier
bool IsStanding(EEComplexUnit *unit)
{
    return IsOnMap(unit) && (unit->mVelocity == 0.0f || unit->GetLocation().GetZ() == unit->mTile->mHeight);
}

// whether a fighter can have a new order
bool IsWaiting(EEComplexUnit *unit)
{
    return unit->mCurrentGoal == NULL && unit->GetState() != kStateCircle
        && (unit->mFlightTime > 0 || unit->mUnknown1d8 != NULL);
}

}

template <class Base> bool SpaceGroup<Base>::FUN_0045bd56()
{
    bool isDone = EECPAttackSubGroup::FUN_0045bd56();

    if (isDone && this->mUnits.size() > 1) {
        UnitsBySpace areas;

        SortBySpace(this->mUnits, areas);
        if (areas.size() > 1) {
            EECPAGOrder order;

            order.mKind = kOrderSplit;
            order.FUN_00441f22(this);
            order.mIsSet = true;
            this->mGroup->mOrders.push_back(order);
        }
    }
    this->FUN_0045d7bb();
    return isDone;
}

template <class Base> void SpaceGroup<Base>::FUN_0045bfc9(std::vector<EEComplexUnit *> &units)
{
    UnitsBySpace areas;

    if (this->mUnits.size() < 2)
        return;
    SortBySpace(this->mUnits, areas);
    if (areas.size() > 1) {
        const std::vector<EECPAttackSubGroupUnit *> *most = NULL;

        for (const UnitsBySpace::value_type &area : areas)
            if (most == NULL || area.second.size() > most->size())
                most = &area.second;
        for (S32 i = most->size() - 1; i >= 0; i--)
            units.push_back((*most)[i]->mUnit);
    } else if (units.empty()) {
        for (S32 i = this->mUnits.size() / 2 - 1; i >= 0; i--)
            units.push_back(this->mUnits[i]->mUnit);
    }
}

// The original compares the space that the first unit is in with the water that the place is in, so a ship can go to
// no place in space.
template <class Base> bool SpaceGroup<Base>::FUN_0045c8ba(const EECPILocation &place)
{
    return this->mUnits.empty() || GetSpaceArea(place.mTile) == GetSpaceArea(this->mUnits[0]->mUnit);
}

template <class Base> bool SpaceGroup<Base>::FUN_0045eb9b(const EECPAGTask &task)
{
    if (!task.mUnknown30 || task.mUnknown28 != kTaskGuard)
        return task.mUnknown30;

    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(task.mLocation.mTile.GetX(), task.mLocation.mTile.GetY());

    return continent != NULL && continent->mKind == kContinentSpace;
}

template <class Base> void SpaceGroup<Base>::Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    EERouteFactors factors(0.0f);

    this->FUN_0045b045(from, to, &factors.mForest);
    this->mPassable.mIsPassable[kPathAreaWall] = true;
    this->mPassable.mIsPassable[kPathAreaGate] = true;
    this->mWay.clear();
    this->FUN_0045a2a7();

    // its EEAIGPGModifierSpaceRoutePlanner has the same functions
    EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner *modifier =
        new EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner(this, factors);

    this->mSearch = DAT_00917d00.FUN_004a15e7(this->mPlayer->GetPlayerNumber(), from, to, this->mPassable, 2, -1, modifier,
                                              false);
    this->mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    modifier->Dereference();
}

template class SpaceGroup<EECPASGSea>;
template class SpaceGroup<EECPASGSeaTransport>;

// It flies to its target, and attacks by itself from there.
void EECPASGSpaceFighter::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
    EEComplexUnit *fighter = unit->mUnit;

    if (unit->FUN_004447a1())
        return;
    if (target->mUnknown1d8 != NULL)
        target = target->mUnknown1d8;
    unit->SetTarget(target);
    if (!IsOnMap(fighter)) {
        unit->mUnknown81 = true;
        fighter->FUN_005efcf0(kStateInitialAttackState);

        EEUnitGoal *goal = new EEUGAttackUnit(fighter, target, true);

        if (!FUN_0045cbea(fighter, goal, false, fighter->GetState()))
            delete goal;
        return;
    }

    bool isStanding = IsStanding(fighter);

    if (!isStanding && (IsOnRunway(fighter) || (fighter->mUpgrade->mFlightTime != 0 && fighter->mFlightTime == 0)))
        return;
    unit->mUnknown81 = false;

    EEUnitGoal *goal = new EEUGLocation(GE2DPoint((KEPT)target->mTileX, (KEPT)target->mTileY), true, false, false, 0.0f,
                                        false, 0);

    if (!FUN_0045cbea(fighter, goal, false, isStanding ? kStateTakeoff : kStatePrepareToMove))
        delete goal;
}

void EECPASGSpaceFighter::FUN_0045b4fb()
{
    for (EECPAttackSubGroupUnit *unit : mUnits) {
        EEComplexUnit *home = unit->mUnit->mUnknown1d4 != NULL ? unit->mUnit->mUnknown1d4 : unit->mUnit->mUnknown1d8;

        unit->mUnit->FUN_005e9664(0);
        if (home != NULL)
            for (S32 i = home->FUN_004446d3() - 1; i >= 0; i--)
                home->FUN_005e9664(i);
    }
    EECPAttackSubGroup::FUN_0045b4fb();
}

bool EECPASGSpaceFighter::FUN_0045cbea(EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state)
{
    if (unit == NULL || unit->mHitPoints <= 0 || unit->mUnknown33b
        || (unit->mTileX == kOffTheMap && unit->mUnknown1d8 == NULL))
        return false;
    unit->FUN_005f05bd(goal, isBefore, 0);
    unit->EnterState(state);
    return true;
}

void EECPASGSpaceFighter::FUN_0045e6d1(U32 state, U32 time)
{
    switch (state) {
    case kGroupIdle:
        mState = state;
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        TakeNewUnits();
        break;
    case kGroupAsks:
        mState = state;
        break;
    case kGroupLeaves:
        mState = state;
        FUN_0045cc81();
        break;
    case kGroupState4001:
        mState = state;
        GoToTask(time);
        break;
    case kGroupGuards:
        mState = state;
        FUN_0045e672(time);
        break;
    case kGroupAttacks:
        mState = state;
        FUN_00459c62(time);
        break;
    default:
        EECPASGSpaceship::FUN_0045e6d1(state, time);
    }
}

void EECPASGSpaceFighter::Go(EECPAttackSubGroupUnit *unit, const GE2DPoint &point, bool isForced)
{
    EEComplexUnit *fighter = unit->mUnit;
    S32 state;

    if (!IsOnMap(fighter)) {
        fighter->FUN_005efcf0(kStatePrepareToMove);
        state = fighter->GetState();
    } else if (!IsOnRunway(fighter)) {
        state = IsStanding(fighter) ? kStateTakeoff : kStatePrepareToMove;
    } else {
        return;
    }

    EEUnitGoal *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

    if (!FUN_0045cbea(fighter, goal, false, state))
        delete goal;
}

void EECPASGSpaceFighter::FUN_0045d53b(const EECPILocation &place)
{
    EECPILocation there(place);
    bool isForced = mTask.mUnknown30 && mTask.mUnknown2c != 3;

    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        there.FUN_0047c879();
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        return;
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1())
            Go(mUnits[i], GE2DPoint((KEPT)there.mTile.GetX(), (KEPT)there.mTile.GetY()), isForced);
}

void EECPASGSpaceFighter::FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced)
{
    EECPILocation there(place);

    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        there.FUN_0047c879();
    if (unit != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) != NULL)
        Go(unit, GE2DPoint(there.mTile.GetX() + 0.5f, there.mTile.GetY() + 0.5f), isForced);
}

void EECPASGSpaceFighter::FUN_0045cc81()
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1()) {
            EEComplexUnit *fighter = mUnits[i]->mUnit;

            if (fighter->mUnknown1d8 == NULL)
                fighter->SetFlightTime(0);
            else
                fighter->mUnknown1d8->FUN_005e9664(0);
            fighter->FUN_005e9664(0);
        }
    EECPAttackSubGroup::FUN_0045cc81();
}

// The same as for planes (EECPASGAir)
void EECPASGSpaceFighter::FUN_0045eb89(U32 time)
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
        else if (FUN_0045e888(kGroupIfTargetNear, time))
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
        FUN_0045e6d1(FUN_0045e888(kGroupIfTaskGoesOn, time) ? kGroupGuards : kGroupIdle, time);
        break;
    case kGroupAttacks:
        if (FUN_0045e888(kGroupIfAttackOver, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    }
    mNextUpdate = time + kFighterUpdateTime;
}

void EECPASGSpaceFighter::GoToTask(U32 time)
{
    for (EECPAttackSubGroupUnit *unit : mUnits) {
        unit->mUnknown78 = time;
        unit->mUnknown81 = true;
    }
    if (mTask.mUnknown30)
        FUN_0045d53b(mTask.mLocation);
}

void EECPASGSpaceFighter::TakeNewUnits()
{
    bool isNew = mUnknown188 != NULL;

    if (isNew)
        FUN_0045bd56();
    if (mTask.mUnknown30)
        return;
    for (EECPAttackSubGroupUnit *unit : mUnits) {
        unit->FUN_00406d8f();
        unit->mUnknown81 = true;
        if (!isNew && unit->mUnit->mFlightTime != 0 && IsOnMap(unit->mUnit))
            unit->mUnit->SetFlightTime(0);
    }
}

EECPASGUSpace::EECPASGUSpace(EEComplexUnit *unit, EECPAttackSubGroup *group) : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitSpace;
}

EECPASGUSpace::EECPASGUSpace(EECPAttackSubGroup *group) : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitSpace;
}

void EECPASGUSpace::FUN_004637de(U32 time)
{
    if (mUnit->mClass->mClassType != kClassSpaceFighter) {
        EECPAttackSubGroupUnit::FUN_004637de(time);
        return;
    }
    Reference();                // its group may let go of it below, and this goes on (docs/BUGS.md)
    if (mUnit->mTileX == kOffTheMap)
        mState = 700;
    switch (mState) {
    case 0:
        if (FUN_0046428a(3, time))
            FUN_00463688(800, time);
        else if (IsWaiting(mUnit) && mGroup->mTask.mUnknown30)
            mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
        break;
    case 700:
        if (mUnit->mUnknown1d8 != NULL || mUnit->mTileX != kOffTheMap) {
            if (IsWaiting(mUnit) && mGroup->mTask.mUnknown30)
                mGroup->FUN_0045d55b(this, mGroup->mTask.mLocation, true);
            FUN_00463688(0, time);
        }
        break;
    default:
        EECPAttackSubGroupUnit::FUN_004637de(time);
        break;
    }
    mNextUpdate = time + 1000;
    Dereference();
}

EECPASGUSpaceCarrier::EECPASGUSpaceCarrier(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitSpaceCarrier;
}

EECPASGUSpaceCarrier::EECPASGUSpaceCarrier(EECPAttackSubGroup *group) : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitSpaceCarrier;
}

// Its fighters get the order, too, those that are in it. (The original never deletes the goal that it copies.)
bool EECPASGUSpaceCarrier::FUN_0046286f()
{
    U2DPoint<S32> from;
    EECPASTargetUnit *target = FUN_004620df(false, from);

    if (target == NULL)
        return false;
    if (mTarget == target->mUnit) {
        EEUnitGoal *current = mUnit->mUnknown1ec;
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);

        if (goal == NULL && mUnit->FUN_004446d3() > 1)
            goal = dynamic_cast<EEUGAttackUnit *>(mUnit->FUN_005e154f(1));
        if (goal != NULL && goal->GetTargetUnit() == target->mUnit)
            return false;
    }
    SetTarget(target->mUnit);

    EEUGAttackUnit goal(mUnit, target->mUnit, true);

    mUnit->FUN_005e9664(1);
    mUnit->FUN_005f05bd(goal.FUN_0060a9cf(), false, 1);
    for (EEComplexUnit *fighter : mUnit->GetCargo())
        fighter->FUN_005f05bd(goal.FUN_0060a9cf(), false, 0);
    mUnit->EnterState(kStateAirportOpen);
    return true;
}

EECPAttackSubGroup *MakeSpaceGroup(EECPAttackGroup *group, S32 kind)
{
    switch (kind) {
    case kSubGroupSpace:
        return new EECPASGSpaceship(group, kind);
    case kSubGroupSpaceTransport:
        return new EECPASGSpaceTransport(group, kind);
    case kSubGroupSpaceFighter:
        return new EECPASGSpaceFighter(group, kind);
    }
    return NULL;
}

// A transport to another planet for those of a group that fit in one, from aoc:004579f4. NULL if there's none to be had
EECPASGTransport *EECPAttackGroup::MakeSpaceTransport(EECPASGLand *land, S32 needed)
{
    EEComputerPlayer *player = mCommander->mPlayer;
    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(land->mUnknown1f4.mTile.GetX(), land->mUnknown1f4.mTile.GetY());

    if (!EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap() || needed <= 0
        || player->mTechTree->GetCurrentEpoch() < kSpaceEpoch || (continent != NULL && continent->mKind == kContinentCliff))
        return NULL;

    S32 row = player->mCivilization->FUN_0046d327(false, false, true);
    EEUnitClass *unitClass = row != 0 ? EEUnitClass::DAT_009418a0[row] : NULL;

    if (unitClass == NULL || unitClass->mField_1b0 <= 0)
        return NULL;

    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPUnitSelectionGroup units;

    strategy.FUN_00473ca7();
    strategy.mSize = strategy.mLeft = (S32)std::ceil((float)needed / unitClass->mField_1b0);
    strategy.mUsesFavorites = false;
    strategy.mKind = kStrategyAttack;
    requirement.Clear();
    requirement.mClassType = kClassSpaceTransport;
    requirement.mKind = kUnitsSpecified;
    strategy.mRequirements.push_back(requirement);
    units.mPlayer = player;
    units.mEnemy = mTask.mPlayer;
    units.mStrategy = strategy.FUN_00473e71();
    player->mCombatManager->mUnitSelector->FUN_00494f0d(&units);
    if (units.mClasses.empty())
        return NULL;

    S32 room = 0;

    for (U32 chosen : units.mClasses)
        if (EEUnitClass::DAT_009418a0[chosen] != NULL)
            room += EEUnitClass::DAT_009418a0[chosen]->mField_1b0;
    if (room > 0 && room < needed)
        units.mClasses.push_back(units.mClasses.front());

    // the space between where it goes aboard and where ashore
    U16 space = 0;

    if ((land->mEmbark.GetX() != 0 || land->mEmbark.GetY() != 0) && (land->mLand.GetX() != 0 || land->mLand.GetY() != 0)) {
        std::vector<U16> spaces;
        U16 from = DAT_00917bc8.FUN_00412f4c(land->mEmbark.GetX(), land->mEmbark.GetY());
        U16 to = DAT_00917bc8.FUN_00412f4c(land->mLand.GetX(), land->mLand.GetY());
        EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID screen(from, to, true);

        DAT_00917bc8.FUN_00425a1c(from, to, spaces, screen);
        if (!spaces.empty())
            space = spaces[0];
    }

    std::vector<U32> onLand;

    for (U32 id : units.mUnits) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(id);

        if (unit != NULL && (unit->mClass->mTerrain & kUnitOnLand))
            onLand.push_back(id);
    }

    EECPASGSpaceTransport *made = new EECPASGSpaceTransport(this, kSubGroupSpaceTransport);

    made->FUN_00459980(units.mClasses, onLand, space, 0);
    made->FUN_00450cea(land);
    mSubGroups.push_back(made);
    return made;
}
