#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEActiveGroup.h"

#include "../common/Fixes.h"
#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEAutoPathRequest.h"
#include "EEFormation.h"
#include "EEGroupPathRequest.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUCBasicPriest.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGExplore.h"
#include "EEUGGather.h"
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUGPatrol.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "../common/Spend.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#include "../aoc/Powers.h"
#include "UnitClassRows.h"
#endif

#include <algorithm>
#include <float.h>

const U32 kUnitClass42 = 0x42;              // moves without a speed of its own
const U32 kUnitClass5a = 0x5a;
const U32 kUnitClassb6 = 0xb6;
const U32 kUnitClass182 = 0x182;
const U32 kUnitClass1ff = 0x1ff;
const U32 kUnitClass294 = 0x294;
const S32 kPartDistance = 10;               // tiles between units that go the same way

// A place of the formation or a unit, by its index, and how far it is from the
// line that the units go along. (Our names, as those of the three below.)
typedef std::pair<U32, float> EEAGDistance;
typedef std::pair<U32, EEComplexUnit *> EEAGPlace;      // the index in the group, and the unit

struct EEAGNearer {
    bool operator()(const EEAGDistance &left, const EEAGDistance &right) const { return left.second < right.second; }
};

// The slower first, of those the bigger, then by where they are in the group.
class EEAGSlower {
public:
    EEAGSlower(bool isForward) { mIsForward = isForward; }

    bool operator()(const EEAGPlace &left, const EEAGPlace &right) const
    {
        EEUnitClass *leftClass = left.second->GetClass();
        EEUnitClass *rightClass = right.second->GetClass();
        bool isBefore = false;

        if (leftClass->GetSpeed() < rightClass->GetSpeed()) {
            isBefore = true;
        } else if (leftClass->GetSpeed() == rightClass->GetSpeed()) {
            if (leftClass->GetInnerCollisionSphere() == rightClass->GetInnerCollisionSphere()) {
                if (mIsForward == true)
                    isBefore = left.first < right.first;
                else
                    isBefore = left.first > right.first;
            } else {
                isBefore = leftClass->GetInnerCollisionSphere() > rightClass->GetInnerCollisionSphere();
            }
        }
        return isBefore;
    }

private:
    bool mIsForward;
};

bool EEAGIncreasingVelocityUnitSorter::FUN_005db33d(EEComplexUnit *const &left, EEComplexUnit *const &right) const
{
    bool isBefore;

    if (left->mUpgrade == right->mUpgrade)
        isBefore = left->mHitPoints < right->mHitPoints;
    else if (left->mUpgrade->GetSpeed() < right->mUpgrade->GetSpeed())
        isBefore = true;
    else
        isBefore = false;
    return isBefore;
}

EEActiveGroup::EEActiveGroup(EEPlayer *player) : EEGroup(player)
{
    mGoal = NULL;
    mUnknown6c = 5000;
    mUnknownb4 = false;
    mUnknownb5 = false;
    mUnknownb6 = false;
    FUN_005dce49();
}

EEActiveGroup::~EEActiveGroup()
{
    EEActiveGroup::FUN_005f6dfc();
    FUN_004c00c2();
    mUnknown48.clear();
    mUnknown58.clear();
}

void EEActiveGroup::FUN_005db455(EEComplexUnit *unit, bool isLeaving)
{
    EEUnitClass *unitClass = unit->mClass;

    if (unit->mHitPoints > 0 && unitClass != NULL && unitClass->mIndex != kUnitClass182) {
        if (isLeaving) {
            EEActiveGroup *group = unit->GetPlayer()->FUN_005567b9(unit);
            if (group != NULL)
                group->FUN_005f6e9e(unit);
        }
        unit->FUN_005e15a6(this);
        EEGroup::FUN_005f62fd(unit);
        FUN_005dce49();
    }
}

bool EEActiveGroup::FUN_005db4b8(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEGroupPart *> parts;
    bool isAsked = false;
    GE3DPoint location;
    U2DPoint<S32> to;

    mGoal->FUN_0060aaf0(location);
    to.SetXY(UMFloor(location.GetX()), UMFloor(location.GetY()));
    if (units.size() > 0) {
        FUN_005f70a3(units, parts, kPartDistance, true);
        for (S32 i = parts.size() - 1; i >= 0; i--) {
            FUN_005f670a(parts[i]->mUnits.front()->GetTilePoint(), to, *parts[i]);
            delete parts[i];
            parts[i] = NULL;
        }
        isAsked = parts.size() != 0;
    }
    return isAsked;
}

void EEActiveGroup::FUN_005db641()
{
    std::vector<EEFormationSlot> slots;
    std::vector<EEAGDistance> slotOrder;
    std::vector<EEAGDistance> unitOrder;
    std::vector<EEComplexUnit *> queued;
    std::vector<EEComplexUnit *> airports;
    U2DRectangle<float> bounds;
    EEUnitGoal *goal = NULL;
    EEFormation *formation = mFormation;
    U2DPoint<S32> tile;
    U2DPoint<S32> from;
    GE3DPoint location;
    GE3DPoint destination;
    GE3DPoint unitLocation;
    U2DPoint<float> to;
    U2DPoint<float> nearest;
    float unitX = 0.0f;
    float unitY = 0.0f;
    float slotX = 0.0f;
    float slotY = 0.0f;
    float radius = 0.0f;
    float yaw = 0.0f;
    U32 idleCount = 0;
    U32 facingCount = 0;
    bool isTurned = false;
    bool isUnloading = false;
    U32 count;
    U32 i;
    EEComplexUnit *unit;

    mGoal->FUN_0060aaf0(destination);
    switch (mGoal->mKind) {
    case kGoalUnloadTransport:
        count = FUN_0055d82a();
        for (i = 0; i < count; i++) {
            unit = FUN_0055d81b(i);
            if (IsPlaneClass(unit->GetClass()->GetClassType()) && unit->GetUnknown1d8() != NULL) {
                if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(new EEUGLocation(destination, mGoal->GetUnknown1c(), true, false, 0.0f, false, 0), 0);
                    unit->FUN_004412d4(new EEUGLocation(destination, mGoal->GetUnknown1c(), true, false, 0.0f, false, 0), 1);
                } else {
                    unit->FUN_005e9664(0);
                    unit->FUN_005e9664(1);
                    unit->FUN_004412d4(new EEUGLocation(destination, mGoal->GetUnknown1c(), true, false, 0.0f, false, 0), 0);
                    unit->FUN_004412d4(new EEUGLocation(destination, mGoal->GetUnknown1c(), true, false, 0.0f, false, 0), 1);
                }
                unit->GetGoalQueue(1).FUN_005f5b43(1);
                FUN_005f6e9e(unit);
                count = FUN_0055d82a();
                i--;
            }
        }
        break;
    case kGoalLocation: {
        EEUGLocation *order = dynamic_cast<EEUGLocation *>(mGoal);
        count = FUN_0055d82a();
        for (i = 0; i < count; i++) {
            unit = FUN_0055d81b(i);
            if (IsPlaneClass(unit->GetClass()->GetClassType()) && unit->GetUnknown1d8() != NULL) {
                if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(new EEUGLocation(destination, order->GetUnknown1c(), order->GetIsForcedMove(), false,
                                                        0.0f, false, 0), 0);
                    unit->FUN_004412d4(new EEUGLocation(destination, order->GetUnknown1c(), order->GetIsForcedMove(), false,
                                                        0.0f, false, 0), 1);
                } else {
                    unit->FUN_005e9664(0);
                    unit->FUN_005e9664(1);
                    unit->FUN_004412d4(new EEUGLocation(destination, order->GetUnknown1c(), order->GetIsForcedMove(), false,
                                                        0.0f, false, 0), 0);
                    unit->FUN_004412d4(new EEUGLocation(destination, order->GetUnknown1c(), order->GetIsForcedMove(), false,
                                                        0.0f, false, 0), 1);
                }
                unit->GetGoalQueue(1).FUN_005f5b43(1);
                FUN_005f6e9e(unit);
                count = FUN_0055d82a();
                i--;
            }
        }
        break;
    }
    }

    if (FUN_0055d82a() == 0)
        return;

    switch (mGoal->mKind) {
    case kGoalLocation:
        isTurned = true;
        yaw = dynamic_cast<EEUGLocation *>(mGoal)->GetYaw();
        break;
    case kGoalUnloadTransport: {
        EEUGUnloadTransport *order = dynamic_cast<EEUGUnloadTransport *>(mGoal);
        if (FUN_0055d82a() > 0) {
            tile = order->GetUnloadTile();
            isTurned = true;
            unit = FUN_0055d81b(0);
            from.SetXY(unit->GetTileX(), unit->GetTileY());
            yaw = from.FUN_005df3d5(tile);
        }
        break;
    }
    default:
        isTurned = false;
        yaw = 0.0f;
        break;
    }
    formation->SetLocation(destination);
    if (isTurned)
        formation->SetFacing(yaw);
    formation->FUN_004d7e0b(this, slots);

    U32 slotCount = slots.size();
    for (i = 0; i < slotCount; i++) {
        slotX += slots[i].mLocation.GetX();
        slotY += slots[i].mLocation.GetY();
    }
    float slotTotal = (KEPT)slotCount;
    slotX /= slotTotal;
    slotY /= slotTotal;

    count = FUN_0055d82a();
    for (i = 0; i < count; i++) {
        unit = FUN_0055d81b(i);
        if (i != 0) {
            bounds.Extend(U2DPoint<float>(unit->GetX(), unit->GetY()));
        } else {
            bounds.SetTopLeft(U2DPoint<float>(unit->GetX(), unit->GetY()));
            bounds.SetBottomRight(U2DPoint<float>(unit->GetX(), unit->GetY()));
        }
        radius = unit->GetClass()->GetInnerCollisionSphere() < radius ? radius : unit->GetClass()->GetInnerCollisionSphere();
        unitX += unit->GetX();
        unitY += unit->GetY();
    }
    float speed = mSpeed.mAverage;
    unit = NULL;
    unitX /= (KEPT)FUN_0055d82a();
    unitY /= (KEPT)FUN_0055d82a();

    if (!mUnknownb6 || radius >= 1.0f || speed <= 0.5f) {
        to.SetXY(destination.GetX(), destination.GetY());
        nearest = bounds.FUN_005dfafc(to);
        float distance = nearest.DistanceToSquared(to);
        KEPT width = bounds.GetWidth();
        float height = bounds.GetHeight();
        float size = width > height ? width : height;
        if (!bounds.FUN_0040ddc6(to) && size * size < distance) {
            // far away: the units keep the order in which they stand across the way there
            std::vector<float> distances;
            KEPT x = (float)(slotX - unitX);
            KEPT y = unitY - slotY;
            KEPT across0 = UMAbs(x);
            KEPT along0 = UMAbs(y);
#ifdef PORT
            KEPT length = along0 + across0;
#endif
            x /= along0 + across0;
            across0 = UMAbs(x);
            along0 = UMAbs(y);
#ifdef PORT
            if (IsFixed(kFixFormationsAreSortedStraight))
                y = (float)(y / length);
            else
#endif
            y = (float)(y / (across0 + along0));
            x = (float)x;
            float least = FLT_MAX;
            float most = FLT_MIN;
            float alongX = y * 0.1f;
            float alongY = x * -0.1f;
            count = slots.size();
            slotOrder.reserve(count);
            distances.reserve(count);
            for (i = 0; i < count; i++) {
                float across = UMAbs(slots[i].mLocation.GetX() * y + slots[i].mLocation.GetY() * x);
                float along = UMAbs(slots[i].mLocation.GetX() * alongY + slots[i].mLocation.GetY() * alongX);
                slotOrder.push_back(std::make_pair(i, along + across));
                distances.push_back(along);
                if (least >= along)
                    least = along;
                if (most <= along)
                    most = along;
            }
            std::sort(slotOrder.begin(), slotOrder.end(), EEAGNearer());

            least = FLT_MAX;
            most = FLT_MIN;
            distances.clear();
            count = FUN_0055d82a();
            unitOrder.reserve(count);
            for (i = 0; i < count; i++) {
                float across = UMAbs(FUN_0055d81b(i)->GetX() * y + FUN_0055d81b(i)->mModel.GetLocation().GetY() * x);
                float along = UMAbs(FUN_0055d81b(i)->GetX() * alongY + FUN_0055d81b(i)->mModel.GetLocation().GetY() * alongX);
                unitOrder.push_back(std::make_pair(i, along + across));
                distances.push_back(along);
                if (least >= along)
                    least = along;
                if (most <= along)
                    most = along;
            }
            std::sort(unitOrder.begin(), unitOrder.end(), EEAGNearer());

            count = slotOrder.size();
#ifdef PORT
            if (count > unitOrder.size())
                count = unitOrder.size();
#endif
            for (i = 0; i < count; i++)
                slots[slotOrder[i].first].mUnit = FUN_0055d81b(unitOrder[i].first);
        } else {
            // near: each takes the place that's nearest to it, the slowest first
            std::deque<U32> free;
            std::vector<EEAGPlace> places;
            GE3DPoint place;
            U2DPoint<S32> center(UMFloor(destination.GetX()), UMFloor(destination.GetY()));
            S32 index;

            places.resize(mUnits.size(), EEAGPlace());
            for (index = mUnits.size() - 1; index >= 0; index--) {
                places[index].first = index;
                places[index].second = mUnits[index];
                mUnits[index]->FUN_00616b0c(place);
                if (FUN_0062d460(place, destination) <= kUMHalfPi)
                    facingCount++;
            }
            std::sort(places.begin(), places.end(), EEAGSlower(facingCount >= mUnits.size() / 2));

            S32 freeCount = slots.size();
            free.resize(freeCount, 0);
            for (index = 0; index < freeCount; index++)
                free[index] = index;
            U32 placeCount = places.size();
            for (i = 0; i < placeCount; i++) {
                float least = FLT_MAX;
                S32 best = -1;
                places[i].second->FUN_00616b0c(unitLocation);
                for (index = free.size() - 1; index >= 0; index--) {
                    KEPT distance = unitLocation.DistanceToSquared(slots[free[index]].mLocation);
                    if (distance < least || best == -1) {
                        least = distance;
                        best = index;
                    }
                }
                slots[free[best]].mUnit = places[i].second;
                free.erase(free.begin() + best);
            }
        }
    }

    if (GetUnknownb5() == true)
        queued.reserve(slotCount);
    for (i = 0; i < slotCount; i++) {
        location = slots[i].mLocation;
        unit = slots[i].mUnit;
        if (unit == NULL)
            continue;
        unit->SetUnknown298(i);
        unit->SetUnknown2dc((S32)((KEPT)i / slotTotal * 4.0f));
        if (unit->GetCurrentGoal() == NULL)
            idleCount++;

        switch (mGoal->mKind) {
        case kGoalUnloadTransport:
#ifdef PORT
            if ((unit->GetClass()->FUN_00404b37() || IsParatrooperPlane(unit->GetClass()))
                && unit->GetComplexUnit()->FUN_0042e347() > 0) {
#else
            if (unit->GetClass()->FUN_00404b37() && unit->GetComplexUnit()->FUN_0042e347() > 0) {
#endif
                goal = new EEUGUnloadTransport(unit, UMFloor(location.GetX()), UMFloor(location.GetY()), true);
                if (dynamic_cast<EEUGUnloadTransport *>(goal)->FUN_00615cbc()) {
                    isUnloading = true;
                    break;
                }
                delete goal;
            }
            goal = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
            break;
        case kGoalLocation: {
            EEUGLocation *order = dynamic_cast<EEUGLocation *>(mGoal);
            goal = new EEUGLocation(location, order->GetUnknown1c(), order->GetIsForcedMove(), order->GetShouldFace(),
                                    slots[i].mFacing, false, 1);
            break;
        }
        }

        if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
            if (goal->mKind == kGoalLocation)
                dynamic_cast<EEUGLocation *>(goal)->SetGroupPathState(0);
        } else {
            goal->SetUnknown1d(true);
            if (GetUnknownb5())
                queued.push_back(unit);
        }

        if (unit->GetClass()->GetField_224() == 15) {
            goal->FUN_0060aaf0(destination);
            bool isFirst = false;
            if (GetUnknownb5()) {
                U32 x = UMFloorUnsigned(destination.GetX());
                U32 y = UMFloorUnsigned(destination.GetY());
                if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL
                    && EEWorld::DAT_00918300.GetMap()->GetTile(x, y)->GetHeight() >= 0.0f) {
                    if (unit->FUN_005e154f(1) == NULL)
                        isFirst = true;
                    unit->FUN_004412d4(goal, 1);
                    if (isFirst) {
                        unit->FUN_005efcf0(kStateAirportOpen);
                        unit->GetClass()->FUN_0061ad41(unit);
                    }
                } else {
                    if (unit->FUN_005e154f(0) == NULL)
                        isFirst = true;
                    unit->FUN_004412d4(goal, 0);
                    if (isFirst) {
                        unit->FUN_005efcf0(kStatePrepareToMove);
                        unit->GetClass()->FUN_0061ad41(unit);
                    }
                }
            } else {
                U32 x = UMFloorUnsigned(destination.GetX());
                U32 y = UMFloorUnsigned(destination.GetY());
                if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL
                    && EEWorld::DAT_00918300.GetMap()->GetTile(x, y)->GetHeight() >= 0.0f) {
                    unit->FUN_005e9664(1);
                    unit->FUN_005f05bd(goal, false, 1);
                    unit->FUN_005efcf0(kStateAirportOpen);
                    unit->GetClass()->FUN_0061ad41(unit);
                } else {
                    unit->FUN_005eae25(0);
                    unit->FUN_005e9664(0);
                    unit->FUN_005f05bd(goal, false, 0);
                    unit->FUN_005efcf0(kStatePrepareToMove);
                    unit->GetClass()->FUN_0061ad41(unit);
                }
            }
#ifdef PORT
        } else if (IsConquest() && unit->GetClass()->GetIndex() == kUnitClass42) {
            SetAirportGoal(unit, goal, GetUnknownb5());
            if (!GetUnknownb5()) {
                unit->FUN_005efcf0(kStateAirportOpen);
                unit->GetClass()->FUN_0061ad41(unit);
            }
            airports.push_back(unit);
#endif
        } else if (unit->GetClass()->GetIndex() == kUnitClass42) {
            if (GetUnknownb5()) {
                if (unit->FUN_005e154f(3) != NULL)
                    unit->FUN_004412d4(goal, 3);
                else
                    unit->FUN_005f05bd(goal, false, 3);
                if (unit->FUN_005e154f(2) != NULL)
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 2);
                else
                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 2);
                if (unit->FUN_005e154f(1) != NULL)
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                else
                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 1);
            } else {
                unit->FUN_005eae25(3);
                unit->FUN_005e9664(3);
                unit->FUN_005f05bd(goal, false, 3);
                unit->FUN_005eae25(2);
                unit->FUN_005e9664(2);
                unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 2);
                unit->FUN_005eae25(1);
                unit->FUN_005e9664(1);
                unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 1);
                unit->FUN_005efcf0(kStateAirportOpen);
                unit->GetClass()->FUN_0061ad41(unit);
            }
            airports.push_back(unit);
        } else if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
            unit->FUN_004412d4(goal, 0);
        } else {
            unit->FUN_005eae25(0);
            unit->FUN_005e9664(0);
            unit->FUN_005f05bd(goal, false, 0);
            if (IsPlaneClass(unit->GetClass()->GetClassType())) {
                location.SetZ(unit->GetClass()->GetField_1d4() + location.GetZ());
                if (unit->GetState() == kStateIdle) {
                    unit->FUN_005efcf0(kStateTakeoff);
                    unit->GetClass()->FUN_0061ad41(unit);
                } else {
                    unit->FUN_005efcf0(kStatePrepareToMove);
                    unit->GetClass()->FUN_0061ad41(unit);
                }
            } else {
                unit->FUN_005efcf0(kStatePrepareToMove);
                unit->GetClass()->FUN_0061ad41(unit);
            }
        }
    }

    for (i = 0; i < airports.size(); i++)
        FUN_005f6e9e(airports[i]);
    if (mGoal->mKind == kGoalUnloadTransport)
        FUN_004b12a2(this, NULL, mPlayer->GetPlayerNumber(), isUnloading ? kEffectUnload : kEffectMove, 0);
    if (!GetUnknownb5() || idleCount != 0) {
        if (!GetUnknownb5())
            FUN_005db4ae();
        else if (!queued.empty())
            FUN_005db4b8(queued);
    }
}

void EEActiveGroup::FUN_005dce49()
{
    SPEND(4, kNoItems.size());
    mUnknownb0 = DAT_00917bb0.GetField_0(49);
    mSpeed.mAverage = 0.0f;
    mSpeed.mHighest = 0.0f;
    mSpeed.mLowest = FLT_MAX;
    mAcceleration.mAverage = 0.0f;
    mAcceleration.mHighest = 0.0f;
    mAcceleration.mLowest = FLT_MAX;
    mMaxAngularVelocity.mAverage = 0.0f;
    mMaxAngularVelocity.mHighest = 0.0f;
    mMaxAngularVelocity.mLowest = FLT_MAX;
    mAngularAcceleration.mAverage = 0.0f;
    mAngularAcceleration.mHighest = 0.0f;
    mAngularAcceleration.mLowest = FLT_MAX;
    mPerSpeed = 0.0f;
    mPerAcceleration = 0.0f;
    mPerMaxAngularVelocity = 0.0f;
    mPerAngularAcceleration = 0.0f;
    if (FUN_0055d82a() > 0) {
        for (U32 i = 0; i < FUN_0055d82a(); i++) {
            EEUnitClassUpgrade *upgrade = FUN_0055d81b(i)->mUpgrade;
            mSpeed.mAverage += upgrade->GetSpeed();
            mAcceleration.mAverage += upgrade->GetAcceleration();
            mMaxAngularVelocity.mAverage += upgrade->GetMaxAngularVelocity();
            mAngularAcceleration.mAverage += upgrade->GetAngularAcceleration();
            if (upgrade->GetSpeed() > mSpeed.mHighest)
                mSpeed.mHighest = upgrade->GetSpeed();
            if (upgrade->GetSpeed() < mSpeed.mLowest)
                mSpeed.mLowest = upgrade->GetSpeed();
            if (upgrade->GetAcceleration() > mAcceleration.mHighest)
                mAcceleration.mHighest = upgrade->GetAcceleration();
            if (upgrade->GetAcceleration() < mAcceleration.mLowest)
                mAcceleration.mLowest = upgrade->GetAcceleration();
            if (upgrade->GetMaxAngularVelocity() > mMaxAngularVelocity.mHighest)
                mMaxAngularVelocity.mHighest = upgrade->GetMaxAngularVelocity();
            if (upgrade->GetMaxAngularVelocity() < mMaxAngularVelocity.mLowest)
                mMaxAngularVelocity.mLowest = upgrade->GetMaxAngularVelocity();
            if (upgrade->GetAngularAcceleration() > mAngularAcceleration.mHighest)
                mAngularAcceleration.mHighest = upgrade->GetAngularAcceleration();
            if (upgrade->GetAngularAcceleration() < mAngularAcceleration.mLowest)
                mAngularAcceleration.mLowest = upgrade->GetAngularAcceleration();
        }
        mSpeed.mAverage /= FUN_0055d82a();
        mAcceleration.mAverage /= FUN_0055d82a();
        mMaxAngularVelocity.mAverage /= FUN_0055d82a();
        mAngularAcceleration.mAverage /= FUN_0055d82a();
        if (mSpeed.mAverage > mSpeed.mLowest * mUnknownb0)
            mSpeed.mAverage = mSpeed.mLowest * mUnknownb0;
        if (mAcceleration.mAverage > mAcceleration.mLowest * mUnknownb0)
            mAcceleration.mAverage = mAcceleration.mLowest * mUnknownb0;
        if (mMaxAngularVelocity.mAverage > mMaxAngularVelocity.mLowest * mUnknownb0)
            mMaxAngularVelocity.mAverage = mMaxAngularVelocity.mLowest * mUnknownb0;
        if (mAngularAcceleration.mAverage > mAngularAcceleration.mLowest * mUnknownb0)
            mAngularAcceleration.mAverage = mAngularAcceleration.mLowest * mUnknownb0;
        mPerSpeed = mSpeed.mAverage > 0.0f ? 1.0f / mSpeed.mAverage : 0.0f;
        mPerAcceleration = mAcceleration.mAverage > 0.0f ? 1.0f / mAcceleration.mAverage : 0.0f;
        mPerMaxAngularVelocity = mMaxAngularVelocity.mAverage > 0.0f ? 1.0f / mMaxAngularVelocity.mAverage : 0.0f;
        mPerAngularAcceleration = mAngularAcceleration.mAverage > 0.0f ? 1.0f / mAngularAcceleration.mAverage : 0.0f;
    }
}

void EEActiveGroup::FUN_005dd18b(EESelectedGroup *source, S32 order, EEActiveGroupKind kind)
{
    U32 count = source->FUN_0055d82a();

    FUN_004c00c2();
    mUnknown48.clear();
    mUnknown58.clear();
    FUN_005f6dfc();
    mUnknown6c = 5000;
    mGoal = NULL;
    FUN_005f707b(source->mFormation);
    if (order == 0)
        source->FUN_005f95d3();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = source->FUN_0055d81b(i);
        if (unit->mIsValid && unit->mHitPoints > 0 && FUN_005dd2d8(unit, kind)) {
            if (unit->mActiveGroup != NULL)
                unit->mActiveGroup->FUN_005f6e9e(unit);
#ifdef PORT
            // it wouldn't be taken in
            if (unit->mClass->mIndex == kUnitClass182 && IsFixed(kFixLastUnitLeavesItsGroup))
                continue;
#endif
            unit->FUN_005e15a6(this);
            FUN_005f62fd(unit);
        }
    }
    FUN_005dce49();
    switch (order) {
    case 1:
        FUN_005dfd39(EEAGIncreasingVelocityUnitSorter());
        break;
    }
}

void EEActiveGroup::FUN_005dd27c()
{
    U32 count = FUN_0055d82a();

    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit != NULL)
            unit->FUN_005e95d2();
    }
}

void EEActiveGroup::FUN_005dd2aa()
{
    FUN_004c00c2();
    mPlayer->mUnknown854.push_back(this);
    Reference();
    mUnknownb4 = true;
}

bool EEActiveGroup::FUN_005dd2d8(EEComplexUnit *unit, EEActiveGroupKind kind)
{
    bool isOfKind = false;

    switch (kind) {
    case kActiveAll:
        isOfKind = true;
        break;
    case kActiveInAir:
        isOfKind = (unit->mClass->mTerrain & kUnitInAir) != 0;
        break;
    case kActiveOnLand:
        isOfKind = (unit->mClass->mTerrain & kUnitOnLand) || unit->mClass->Slot54();
        break;
    case kActiveOnWater:
        isOfKind = (unit->mClass->mTerrain & kUnitOnWater) && unit->mClass->mClassType != kClassSubmergedNaval;
        break;
    case kActiveSubmerged:
        isOfKind = (unit->mClass->mTerrain & kUnitOnWater) && unit->mClass->mClassType == kClassSubmergedNaval;
        break;
#ifdef PORT
    case kActiveInSpace:
        isOfKind = (unit->mClass->mTerrain & kUnitInSpace) != 0;
        break;
#endif
    }
    return isOfKind;
}

KEPT EEActiveGroup::FUN_005dd355(EEComplexUnit *unit)
{
    return mUnknownb6 ? mSpeed.mAverage : unit->mUpgrade->mSpeed;
}

KEPT EEActiveGroup::FUN_005dd373(EEComplexUnit *unit)
{
    return mUnknownb6 ? mAcceleration.mAverage : unit->mUpgrade->mAcceleration;
}

KEPT EEActiveGroup::FUN_005dd391(EEComplexUnit *unit)
{
    return mUnknownb6 ? mMaxAngularVelocity.mAverage : unit->mUpgrade->mMaxAngularVelocity;
}

KEPT EEActiveGroup::FUN_005dd3b2(EEComplexUnit *unit)
{
    return mUnknownb6 ? mAngularAcceleration.mAverage : unit->mUpgrade->mAngularAcceleration;
}

KEPT EEActiveGroup::FUN_005dd3d3(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerSpeed : unit->mUpgrade->mPerSpeed;
}

KEPT EEActiveGroup::FUN_005dd3f4(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerAcceleration : unit->mUpgrade->mPerAcceleration;
}

KEPT EEActiveGroup::FUN_005dd415(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerAngularAcceleration : unit->mUpgrade->mPerAngularAcceleration;
}

void EEActiveGroup::FUN_005dd436(EEUnitGoal *goal, bool unknownb5)
{
    mGoal = goal;
    mUnknownb5 = unknownb5;
    mUnknownb6 = goal->mKind == kGoalLocation && ((EEUGLocation *)goal)->mUseGroupMovement;
}

void EEActiveGroup::FUN_005dd463()
{
    GE3DPoint location;
    U32 count = FUN_0055d82a();
    bool isHealing = false;
    U32 i;
    S32 x;
    S32 y;

    if (count != 0)
    switch (mUnknown6c) {
    case kStateDisband:
        FUN_005dd2aa();
        break;
    case kStateDropoffResource: {
        EEUGGather *goal = dynamic_cast<EEUGGather *>(mGoal);
        EEComplexUnit *storage = goal->GetStorageTarget();
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335()) {
                if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                } else if (unit->GetResourceAmount() > 0 && storage->FUN_005e911a(unit, unit->GetResource())) {
                    EEUGGather *current = dynamic_cast<EEUGGather *>(unit->GetCurrentGoal());
                    unit->FUN_005f007a(NULL);
                    if (current == NULL)
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                    else
                        current->FUN_0061135d(storage);
                    unit->EnterState(kStateMoveToStorage);
                } else {
                    x = storage->GetTileX();
                    y = storage->GetTileY();
                    if (storage->GetClass()->GetField_194() > 1)
                        unit->FUN_0061680d(storage, &x, &y);
                    if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) == NULL) {
                        x = storage->GetTileX();
                        y = storage->GetTileY();
                    }
                    unit->FUN_005f05bd(new EEUGLocation(GE2DPoint((KEPT)x, (KEPT)y), true, true, false, 0.0f, false, 0),
                                       false, 0);
                    unit->EnterState(kStatePrepareToMove);
                }
            }
        }
        break;
    }
    case kStateGatherResource: {
        EEUGGather *goal = dynamic_cast<EEUGGather *>(mGoal);
        EEUnit *resource = goal->GetResourceTarget();
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335()) {
                if (DAT_00917bc8.FUN_004256be(unit, resource->GetTileX(), resource->GetTileY())) {
                    EEUGGather *current = dynamic_cast<EEUGGather *>(unit->GetCurrentGoal());
                    if (current == NULL || current->GetResourceTarget() != resource) {
                        if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        } else {
                            if (current != NULL && current->GetResourceTarget() != NULL && current->GetResourceTarget()->GetResource() != 3
                                && current->GetResourceTarget()->GetClass()->GetFamily() != 17)
                                unit->FUN_005f007a(NULL);
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                            unit->EnterState(kStateMoveToWaitingArea);
                        }
                    }
                } else if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(new EEUGLocation(GE2DPoint((KEPT)resource->GetTileX(), (KEPT)resource->GetTileY()), true,
                                                        true, false, 0.0f, false, 0), 0);
                } else {
                    unit->FUN_005f05bd(new EEUGLocation(GE2DPoint((KEPT)resource->GetTileX(), (KEPT)resource->GetTileY()), true,
                                                        true, false, 0.0f, false, 0), false, 0);
                    unit->EnterState(kStatePrepareToMove);
                }
            }
        }
        break;
    }
    case kStateAttackLocation: {
        EEUGAttackGround *goal = dynamic_cast<EEUGAttackGround *>(mGoal);
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335() && unit->GetClass()->GetField_3af()) {
                if (IsPlaneClass(unit->GetClass()->GetClassType()) && unit->GetUnknown1d8() != NULL) {
                    if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                        unit->GetGoalQueue(1).FUN_005f5b43(1);
                    } else {
                        unit->FUN_005e9664(0);
                        unit->FUN_005e9664(1);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                        unit->GetGoalQueue(1).FUN_005f5b43(1);
                    }
                } else if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                } else {
                    unit->FUN_005e9664(0);
                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                    unit->EnterState(kStatePrepareToMove);
                }
            }
        }
        break;
    }
    case kStateAttackEnemyUnit: {
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(mGoal);
        EEUnit *target = goal->GetTargetUnit();
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335()) {
                bool isAirport = unit->GetClass()->GetIndex() == kUnitClass42;
                bool isPlane = IsPlaneClass(unit->GetClass()->GetClassType());
                bool isOnGround = unit->GetVelocity() == 0.0f || unit->mModel.GetLocation().GetZ() == unit->GetTile()->GetHeight();
                bool isPriest = unit->GetClass()->GetIsPriest();
                bool isCarrier = unit->GetClass()->GetField_224() == 15;
                bool isInAirport = unit->GetUnknown1d8() != NULL;
#ifdef PORT
                if (isAirport && IsConquest()) {
                    SetAirportGoal(unit, goal->FUN_0060a9cf(), GetUnknownb5());
                    if (!GetUnknownb5())
                        unit->EnterState(kStateAirportOpen);
                } else
#endif
                if (isAirport) {
                    if (GetUnknownb5()) {
                        if (unit->FUN_005e154f(3) != NULL)
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 3);
                        else
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 3);
                        if (unit->FUN_005e154f(2) != NULL)
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 2);
                        else
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 2);
                        if (unit->FUN_005e154f(1) != NULL)
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                        else
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 1);
                    } else {
                        unit->FUN_005eae25(3);
                        unit->FUN_005e9664(3);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 3);
                        unit->FUN_005eae25(2);
                        unit->FUN_005e9664(2);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 2);
                        unit->FUN_005eae25(1);
                        unit->FUN_005e9664(1);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 1);
                        unit->EnterState(kStateAirportOpen);
                    }
                } else if (isPlane && isInAirport) {
                    if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                        unit->GetGoalQueue(1).FUN_005f5b43(1);
                    } else {
                        unit->FUN_005e9664(0);
                        unit->FUN_005e9664(1);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                        unit->GetGoalQueue(1).FUN_005f5b43(1);
                    }
                } else if (isPlane && isOnGround) {
                    if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                    } else {
                        unit->FUN_005e9664(0);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                        unit->EnterState(kStateTakeoff);
                    }
                } else if (isPriest) {
                    bool unknown;
                    EEUnit *complexTarget = target->GetComplexUnit();
                    EEUCBasicPriest *priest = dynamic_cast<EEUCBasicPriest *>(unit->GetClass());
#ifdef PORT
                    if (complexTarget != NULL && IsToConvert(unit, goal)
                        && unit->GetClass()->CanConvert(unit, complexTarget, &unknown)) {
#else
                    if (complexTarget != NULL && priest->FUN_00600381(unit, complexTarget, &unknown)) {
#endif
                        if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        } else {
                            unit->FUN_005e9664(0);
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                            unit->EnterState(kStateConvertEnemyUnit);
                        }
                    } else if (unit->FUN_004c02a3(target->GetClass())) {
                        if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                            unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                        } else {
                            unit->FUN_005e9664(0);
                            unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                            unit->EnterState(kStateInitialAttackState);
                        }
                    }
                } else if (isCarrier) {
                    if (GetUnknownb5() && unit->FUN_005e154f(1) != NULL) {
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                    } else {
                        unit->FUN_005e9664(1);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 1);
                        unit->EnterState(kStateAirportOpen);
                    }
                } else if (GetUnknownb5() && unit->GetCurrentGoal() != NULL) {
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                } else {
                    unit->FUN_005e9664(0);
                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                    unit->EnterState(kStateInitialAttackState);
                }
            }
        }
        goal->mAttackingUnit = NULL;
        break;
    }
    case kStateHealUnit: {
        EEUGHealUnit *goal = dynamic_cast<EEUGHealUnit *>(mGoal);
        goal->FUN_004a9a9e()->mModel.GetLocation().GetPosition(location);
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (IsPlaneClass(unit->GetClass()->GetClassType()) && unit->GetUnknown1d8() != NULL) {
                unit->FUN_005e9664(0);
                unit->FUN_005e9664(1);
                unit->FUN_004412d4(new EEUGLocation(location, false, true, false, 0.0f, false, 0), 0);
                unit->FUN_004412d4(new EEUGLocation(location, false, true, false, 0.0f, false, 0), 1);
                unit->GetGoalQueue(1).FUN_005f5b43(1);
            } else if (unit->GetUnknown335() && goal->FUN_004c209f(unit)) {
                unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                unit->EnterState(kStateHealUnit);
                isHealing = true;
            } else if (unit->GetUpgrade()->GetSpeed() > 0.0f) {
                unit->FUN_005f05bd(new EEUGLocation(location, false, true, false, 0.0f, false, 0), false, 0);
                unit->EnterState(kStatePrepareToMove);
            }
        }
        if (isHealing)
            FUN_004b12a2(this, goal->FUN_004a9a9e(), mPlayer->GetPlayerNumber(), kEffectPatrol, 0);
        else
            FUN_004b12a2(this, goal->FUN_004a9a9e(), mPlayer->GetPlayerNumber(), kEffectMove, 0);
        break;
    }
    case kStateUnloadTransport:
        mUnknownb6 = true;
    case kStatePrepareToMove:
        FUN_005db641();
        break;
    case kStateFindUnexploredArea: {
        EEUGExplore *goal = dynamic_cast<EEUGExplore *>(mGoal);
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335()) {
                bool isAirport = unit->GetClass()->GetIndex() == kUnitClass42;
                bool isPlane = IsPlaneClass(unit->GetClass()->GetClassType());
                bool isOnGround = unit->GetVelocity() == 0.0f || unit->mModel.GetLocation().GetZ() == unit->GetTile()->GetHeight();
                if (isPlane && unit->GetUnknown1d8() != NULL) {
                    unit->FUN_005e9664(0);
                    unit->FUN_005e9664(1);
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 0);
                    unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                    unit->GetGoalQueue(1).FUN_005f5b43(1);
                } else {
                    if (isAirport) {
                        x = unit->GetTileX();
                        y = unit->GetTileY();
                        EEUGExplore *copy;
                        unit->FUN_005eae25(3);
                        unit->FUN_005e9664(3);
                        copy = dynamic_cast<EEUGExplore *>(goal->FUN_0060a9cf());
                        copy->SetTileLocation(x, y);
                        unit->FUN_005f05bd(copy, false, 3);
                        unit->FUN_005eae25(2);
                        unit->FUN_005e9664(2);
                        copy = dynamic_cast<EEUGExplore *>(goal->FUN_0060a9cf());
                        copy->SetTileLocation(x, y);
                        unit->FUN_005f05bd(copy, false, 2);
                        unit->FUN_005eae25(1);
                        unit->FUN_005e9664(1);
                        copy = dynamic_cast<EEUGExplore *>(goal->FUN_0060a9cf());
                        copy->SetTileLocation(x, y);
                        unit->FUN_005f05bd(copy, false, 1);
                    } else {
                        unit->FUN_005eae25(0);
                        unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                    }
                    unit->EnterState(kStateFindUnexploredArea);
                    if (isAirport) {
                        unit->EnterState(kStateAirportOpen);
                    } else if (isPlane && isOnGround) {
                        unit->EnterState(kStateTakeoff);
                    }
                }
            }
        }
        break;
    }
    case kStateMoveToNextPatrolPoint: {
        EEUGPatrol *goal = dynamic_cast<EEUGPatrol *>(mGoal);
        for (i = 0; i < count; i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->GetUnknown335()) {
                if (IsPlaneClass(unit->GetClass()->GetClassType()) && unit->GetUnknown1d8() != NULL) {
                    EEComplexUnit *point = goal->GetCurrentPatrolPoint();
                    if (point == NULL)
                        point = goal->GetPatrolGroup()->FUN_0055d8ca();
                    point->mModel.GetLocation().GetPosition(location);
                    unit->FUN_005e9664(0);
                    unit->FUN_005e9664(1);
                    unit->FUN_004412d4(new EEUGLocation(location, true, true, false, 0.0f, false, 0), 0);
                    unit->FUN_004412d4(new EEUGLocation(location, true, true, false, 0.0f, false, 0), 1);
                    unit->GetGoalQueue(1).FUN_005f5b43(1);
                } else if (!unit->GetClass()->GetUnknown623()
                           && (!unit->GetUnknown341() || unit->GetClass()->FUN_00622017(kStateGetNextPatrolPoint) == NULL)) {
                    EEComplexUnit *point = goal->GetCurrentPatrolPoint();
                    if (point == NULL)
                        point = goal->GetPatrolGroup()->FUN_0055d8ca();
                    point->mModel.GetLocation().GetPosition(location);
                    unit->FUN_005f05bd(new EEUGLocation(location, true, true, false, 0.0f, false, 0), false, 0);
                    unit->EnterState(kStatePrepareToMove);
                } else {
                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                    unit->EnterState(kStateGetNextPatrolPoint);
                }
            }
        }
        break;
    }
    }
}

void EEActiveGroup::FUN_005f6dfc()
{
    U32 count = FUN_0055d82a();

    for (U32 i = 0; i < count; i++)
        FUN_0055d81b(i)->ClearActiveGroup();
    EEGroup::FUN_005f6dfc();
    FUN_005dce49();
}

void EEActiveGroup::FUN_005de44a()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && !unit->mClass->GetIsCitizen())
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005de49c()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        U32 index = unit->mClass->mIndex;
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mUnknown340
            && (unit->mUpgrade->mAttack != 0.0f || unit->mClass->mField_344 != 0 || index == kUnitClassb6
                || index == kUnitClass294 || index == kUnitClass1ff || index == kUnitClass5a
                || unit->mClass->GetIsPriest()))
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005de545(EEComplexUnit *target, S32 x, S32 y)
{
    EEActiveGroup *others = NULL;
    EEUnitClass *targetClass = target->mClass;
    U32 i;

    FUN_005de49c();
    i = 0;
    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        bool isShortSighted;
        if (unit->mUpgrade->GetRange() > unit->mUpgrade->GetLineOfSight())
            isShortSighted = true;
        else
            isShortSighted = false;
        if (unit->mHitPoints <= 0) {
            FUN_005f6e9e(unit);
        } else if ((
#ifdef PORT
                    (IsConquest() && (unit->mClass->mIndex == kMissileBaseOfPower || unit->mClass->mField_224 == 39)) ||
#endif
                    unit->mClass->mIndex == kUnitClass42 || unit->mClass->mField_224 == 15 || unit->FUN_004c02a3(targetClass)
                    || (unit->mClass->GetIsPriest() && FUN_0062d65d(unit, target->mComplexUnit)))
                   && (!isShortSighted || FUN_00631b64(target, unit->GetPlayer(), true))) {
            i++;
        } else {
            FUN_005f6e9e(unit);
            if (!unit->mClass->GetIsPriest() && !isShortSighted) {
                if (others == NULL)
                    others = new EEActiveGroup(mPlayer);
                others->FUN_005f62fd(unit);
            }
        }
    }
    if (others != NULL) {
        others->FUN_005dee09();
        if (others->FUN_0055d82a() > 0) {
            others->FUN_005f707b(mFormation);
            float toX = (KEPT)x;
            GEVector way;
            way.SetX(toX + 0.5f - others->FUN_004039d7()->GetX());
            float toY = (KEPT)y;
            way.SetY(toY + 0.5f - others->FUN_004039d7()->GetY());
            float yaw = UMArcTan2(-way.GetX(), way.GetY());
            others->FUN_005dd436(new EEUGLocation(GE2DPoint(toX, toY), true, true, true, yaw, false, 0),
                                 mUnknownb5);
            others->mUnknown6c = 8000;
            mPlayer->AddActiveGroup(others);
            others->FUN_005dd463();
            FUN_004b12a2(others, NULL, mPlayer->mPlayerNumber, kEffectMove, 0);
            if (others->FUN_0055d82a() > 0)
                mPlayer->FUN_00558f45(others->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, others->FUN_0055d82a() - 1)));
        }
    }
}

void EEActiveGroup::FUN_005de7cb()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (!unit->mClass->mField_3af)
            FUN_005f6e9e(unit);
        else
            i++;
    }
}

void EEActiveGroup::FUN_005de807()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->GetIsCitizen())
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005de859(EEComplexUnit *target)
{
    EEActiveGroup *others = NULL;
    EEComplexUnit *unit = NULL;
    EEActiveGroup *attackers = NULL;
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        unit = FUN_0055d81b(i);
        if (!(unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->GetIsCitizen())) {
            FUN_005f6e9e(unit);
            if (!(unit->mHitPoints > 0 && unit->mUpgrade->mSpeed > 0.0f))
                continue;
            if (!(target->mClass->mFamily == 17 && unit->FUN_004c02a3(target->mClass))) {
                if (others == NULL)
                    others = new EEActiveGroup(mPlayer);
                others->FUN_005f62fd(unit);
            } else {
                if (attackers == NULL)
                    attackers = new EEActiveGroup(mPlayer);
                attackers->FUN_005f62fd(unit);
            }
        } else {
            i++;
        }
    }
    if (others != NULL) {
        others->FUN_005f707b(mFormation);
        GEVector way;
        way.SetX(target->GetTileX() + 0.5f - others->FUN_004039d7()->GetX());
        way.SetY(target->GetTileY() + 0.5f - others->FUN_004039d7()->GetY());
        float yaw = UMArcTan2(-way.GetX(), way.GetY());
        others->FUN_005dd436(new EEUGLocation(GE2DPoint(target->mTileX + 0.5f, 0.5f + target->GetTileY()), true, true, true,
                                              yaw, false, 0),
                              mUnknownb5);
        others->mUnknown6c = 8000;
        mPlayer->AddActiveGroup(others);
        others->FUN_005dd463();
        FUN_004b12a2(others, NULL, mPlayer->mPlayerNumber, kEffectMove, 0);
        if (others->FUN_0055d82a() > 0)
            mPlayer->FUN_00558f45(others->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, others->FUN_0055d82a() - 1)));
    }
    if (attackers != NULL) {
        attackers->FUN_005dd436(new EEUGAttackUnit(attackers->FUN_004039d7(), target, true),
                                 mUnknownb5);
        attackers->mUnknown6c = 2001;
        mPlayer->AddActiveGroup(attackers);
        attackers->FUN_005dd463();
        FUN_004b12a2(attackers, target, mPlayer->mPlayerNumber, kEffectAttack, 0);
        if (attackers->FUN_0055d82a() > 0)
            mPlayer->FUN_00558f45(attackers->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, attackers->FUN_0055d82a() - 1)));
    }
}

void EEActiveGroup::FUN_005deb70(S32 x, S32 y)
{
    EEActiveGroup *others = NULL;
    GE2DPoint to;
    U32 i = 0;
    S32 toX = x;
    S32 toY = y;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->GetIsCitizen()) {
            i++;
        } else {
            FUN_005f6e9e(unit);
            if (unit->mHitPoints > 0 && unit->mUpgrade->mSpeed > 0.0f) {
                to.SetXY((KEPT)x, (KEPT)y);
                RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
                if (tile != NULL && unit->mTileX != -10000) {
                    for (RTSTileUnit *other = tile->mFirstUnit; other != NULL; other = other->mNext) {
                        if (((EEUnit *)other->mUnit)->mClass->mField_194 > 1 && !((EEUnit *)other->mUnit)->FUN_006167c7(unit)) {
                            unit->FUN_0061680d((EEUnit *)other->mUnit, &toX, &toY);
                            if (EEWorld::DAT_00918300.GetMap()->GetTile(toX, toY) != NULL) {
                                to.SetXY((KEPT)toX, (KEPT)toY);
                                break;
                            }
                        }
                    }
                }
                if (others == NULL)
                    others = new EEActiveGroup(mPlayer);
                others->FUN_005f62fd(unit);
            }
        }
    }
    if (others != NULL) {
        others->FUN_005f707b(mFormation);
        GEVector way;
        way.SetX(x + 0.5f - others->FUN_004039d7()->GetX());
        way.SetY(y + 0.5f - others->FUN_004039d7()->GetY());
        float yaw = UMArcTan2(-way.GetX(), way.GetY());
        others->FUN_005dd436(new EEUGLocation(to, true, true, true, yaw, false, 0),
                              mUnknownb5);
        others->mUnknown6c = 8000;
        mPlayer->AddActiveGroup(others);
        others->FUN_005dd463();
        FUN_004b12a2(others, NULL, mPlayer->mPlayerNumber, kEffectMove, 0);
        if (others->FUN_0055d82a() > 0)
            mPlayer->FUN_00558f45(others->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, others->FUN_0055d82a() - 1)));
    }
}

void EEActiveGroup::FUN_005dee09()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0
            && (unit->mUpgrade->mSpeed != 0.0f || unit->mClass->mIndex == kUnitClass42))
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005dee6a(S32 x, S32 y)
{
    EEActiveGroup *others = NULL;
    GE2DPoint to;
    U32 i = 0;
    S32 toX = x;
    S32 toY = y;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
#ifdef PORT
        if (unit->mUnknown335 && unit->mHitPoints > 0 && (unit->mClass->FUN_00404b37() || IsParatrooperPlane(unit->mClass))) {
#else
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->FUN_00404b37()) {
#endif
            i++;
        } else {
            FUN_005f6e9e(unit);
            if (unit->mHitPoints > 0 && unit->mUpgrade->mSpeed > 0.0f) {
                to.SetXY((KEPT)x, (KEPT)y);
                RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
                if (tile != NULL && unit->mTileX != -10000) {
                    for (RTSTileUnit *other = tile->mFirstUnit; other != NULL; other = other->mNext) {
                        if (((EEUnit *)other->mUnit)->mClass->mField_194 > 1 && !((EEUnit *)other->mUnit)->FUN_006167c7(unit)) {
                            unit->FUN_0061680d((EEUnit *)other->mUnit, &toX, &toY);
                            if (EEWorld::DAT_00918300.GetMap()->GetTile(toX, toY) != NULL) {
                                to.SetXY((KEPT)toX, (KEPT)toY);
                                break;
                            }
                        }
                    }
                }
                if (others == NULL)
                    others = new EEActiveGroup(mPlayer);
                others->FUN_005f62fd(unit);
            }
        }
    }
    if (others != NULL) {
        others->FUN_005f707b(mFormation);
        GEVector way;
        way.SetX(x + 0.5f - others->FUN_004039d7()->GetX());
        way.SetY(y + 0.5f - others->FUN_004039d7()->GetY());
        float yaw = UMArcTan2(-way.GetX(), way.GetY());
        others->FUN_005dd436(new EEUGLocation(to, true, true, true, yaw, false, 0),
                              mUnknownb5);
        others->mUnknown6c = 8000;
        mPlayer->AddActiveGroup(others);
        others->FUN_005dd463();
        FUN_004b12a2(others, NULL, mPlayer->mPlayerNumber, kEffectMove, 0);
        if (others->FUN_0055d82a() > 0)
            mPlayer->FUN_00558f45(others->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, others->FUN_0055d82a() - 1)));
    }
}

void EEActiveGroup::FUN_005f6e9e(EEComplexUnit *unit)
{
#ifdef PORT
    // the unit's reference may be the last one
    struct Holder {
        Holder(EEActiveGroup *group) : mGroup(group) { if (mGroup != NULL) mGroup->Reference(); }
        ~Holder() { if (mGroup != NULL) mGroup->Dereference(); }
        EEActiveGroup *mGroup;
    } holder(IsFixed(kFixLastUnitLeavesItsGroup) ? this : NULL);
#endif
    EEGroup::FUN_005f6e9e(unit);
    unit->ClearActiveGroup();
    mLocations.erase(unit->GetUnitID());
    FUN_005dce49();
    if (mRequests.size() > 0) {
        EEGroupPathRequest *request = FUN_005f6627(unit);
        if (request != NULL) {
            request->FUN_005e14bf(unit->mUnitID);
            if (request->mUnits.size() == 0)
                FUN_005f6e52(request->mRequest->mID);
        }
    }
}

bool EEActiveGroup::FUN_005df185(const GE3DPoint &location)
{
    std::map<U32, GE3DPoint>::iterator i;
    bool isTaken = false;

    for (i = mLocations.begin(); i != mLocations.end(); ++i) {
        if (i->second == location) {
            isTaken = true;
            break;
        }
        RTSUnit *unit = EEWorld::DAT_00918300.FUN_0053b889(i->first);
        if (unit != NULL) {
            EEUnitClass *unitClass = ((EEComplexUnit *)unit)->mClass;
            if (location.DistanceToSquared(i->second)
                < (KEPT)(((EEComplexUnit *)unit)->FUN_005e7c22()->GetInnerCollisionSphere() * 0.5f) * (KEPT)(unitClass->GetInnerCollisionSphere() * 0.5f))
                isTaken = true;
        }
    }
    return isTaken;
}

bool EEActiveGroup::FUN_005df23d(const GE3DPoint &location)
{
    std::map<U32, GE3DPoint>::iterator i;
    bool isTaken = false;

    for (i = mLocations.begin(); i != mLocations.end(); ++i) {
        if (i->second == location) {
            isTaken = true;
            break;
        }
        GE2DPoint at;
        at.SetXY(i->second.GetX(), i->second.GetY());
        U2DPoint<S32> tile(at);
        GE2DPoint to;
        to.SetXY(location.GetX(), location.GetY());
        U2DPoint<S32> toTile(to);
        U2DPoint<S32> region = EEWorld::DAT_00918300.GetMap()->mUnitRegions->GetRegion(tile.GetX(), tile.GetY());
        U2DPoint<S32> toRegion;
        toRegion.SetXY(toTile.GetX() / EEWorld::DAT_00918300.GetMap()->mUnitRegions->mTilesPerRegion,
                       toTile.GetY() / EEWorld::DAT_00918300.GetMap()->mUnitRegions->mTilesPerRegion);
        if (toRegion.GetX() == region.GetX() && toRegion.GetY() == region.GetY())
            isTaken = true;
    }
    return isTaken;
}

void EEActiveGroup::FUN_005df33d(EEComplexUnit *unit, const GE3DPoint &location)
{
    mLocations[unit->GetUnitID()] = location;
}

void EEActiveGroup::FUN_005f912f()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        if (FUN_0055d81b(i)->mIsValid && FUN_0055d81b(i)->mHitPoints > 0)
            i++;
        else
            FUN_005f6e9e(FUN_0055d81b(i));
    }
    if (mRequests.size() > 0)
        FUN_005f7699();
    else if (FUN_0055d82a() == 0)
        FUN_005dd2aa();
}

void EEActiveGroup::FUN_005dfd39(EEAGIncreasingVelocityUnitSorter sorter)
{
    std::sort(mUnits.begin(), mUnits.end(), sorter);
}

void EEActiveGroup::FUN_005f62fd(EEComplexUnit *unit)
{
    FUN_005db455(unit, false);
}
