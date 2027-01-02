#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUCBasicCitizen.h"

#include "../common/Fixes.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

#include <algorithm>
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#endif

const S32 kUnitForageBush = 55;

void EEUCBasicCitizen::FUN_0061ad41(EEComplexUnit *unit)
{
    EEUnitGoal *goal = unit->mCurrentGoal;

    switch (unit->GetState()) {
    case kStateFindNewStorage:
    case kStateFindStorage:
        if (goal != NULL)
            goal->FUN_0060ab08(unit);
        else if (unit->mResourceAmount > 0) {
            EEComplexUnit *storage = FUN_005ff597(unit, unit->GetState() == kStateFindNewStorage);
            if (storage != NULL)
                unit->FUN_005f05bd(new EEUGGather(NULL, storage, false), false, 0);
        }
        break;
    case kStateTaskSmartCitizen:
        if (goal != NULL && unit->GetPlayer()->Slot74())
            goal->FUN_0060ab08(unit);
        break;
    case kStateDying:
    case kStateResourcesRotting:
        unit->SetResourceAmount(0);
#ifdef PORT
        if (unit->GetState() == kStateResourcesRotting)
            LeaveBlood(unit);
#endif
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateIdle:
        unit->SetUnknown27c(0);
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateRepairBuilding:
    case kStateGatherResource:
    case kStateAddResourceToStorage:
    case kStateFindNewResource:
    case kStateWaitForBuildSiteToClear:
    case kStateConvertToLocationGoal:
    case kStateMoveToWaitingArea:
    case kStateNotifyWaitingCitizen:
    case kStateCheckForOpenPosition:
    case kStateWaitForOpenPosition:
    case kStateFindFarm:
    case kStateMoveToResource:
    case kStateMoveToStorage:
    case kStateMoveToRepairSite:
        if (goal != NULL)
            goal->FUN_0060ab08(unit);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

bool EEUCBasicCitizen::FUN_005fed5a(EEUnit *unit, U32 unitClass, GE2DPoint &place)
{
    std::vector<U2DPoint<S32> > tiles;
    EEUnitClass *built = DAT_009418a0[unitClass];
    S32 x = unit->mTileX;
    bool isFound = false;
    S32 y = unit->mTileY;

    for (S32 distance = 2; distance < 10; distance++) {
        if (isFound)
            break;
        FUN_00633338(x, y, distance, tiles);
        for (std::vector<U2DPoint<S32> >::iterator i = tiles.begin(); i != tiles.end() && !isFound; ++i) {
            if (DAT_00917bc8.IsOnMap(i->GetX(), i->GetY())) {
                U16 from = DAT_00917bc8.FUN_00425f9f(unit->FUN_00409823(), 2);
                if (from == DAT_00917bc8.FUN_00425f9f(*i, 2)
                    && FUN_0062e8d7(unit, unitClass, i->GetX(), i->GetY(), built->mField_194, built->mField_194, false)) {
                    isFound = true;
                    place.SetX((KEPT)i->GetX());
                    place.SetY((KEPT)i->GetY());
                }
            }
        }
    }
    return isFound;
}

// whether a unit is what is gathered: like the last one, or of the resource (1: any)
static bool FUN_005fee64(EEUnit *unit, EEUnit *last, U32 resource, bool withFamily17)
{
    bool isAnimal = last != NULL && (last->mClass->mFamily == 17 || last->mClass->mFamily == 18);
    bool isFarm = last != NULL && last->mClass->mIndex == kUnitFarm;
    bool isMine = last != NULL && last->mClass->mIndex == kUnitForageBush;

    return (resource == 1 || resource == 2 && isFarm && unit->mClass->mIndex == kUnitFarm
            || isAnimal && (unit->mClass->mFamily == 17 || unit->mClass->mFamily == 18)
            || isMine && unit->mClass->mIndex == kUnitForageBush || resource != 2 && unit->mResource == resource)
        && (withFamily17 || unit->mClass->mFamily != 17);
}

EEUnit *EEUCBasicCitizen::FUN_005fef27(EEComplexUnit *unit, EEUnit *from, EEUnit *last, S32 range, U32 resource,
                                       std::vector<EEUnit *> &tried, bool withFamily17)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > sides;
    std::vector<U2DPoint<S32> > corners;
    GE2DPoint middle;
    S32 x = from->GetTileX();
    S32 y = from->GetTileY();
    S32 nearest = range * range * 2;
    S32 size = from->mClass->mField_194;
    EEUnit *found = NULL;
    EEUnit *other;
    S32 distance;

    middle.SetX(x + from->mClass->mField_194 * 0.5f);
    middle.SetY(y + from->mClass->mField_194 * 0.5f);
    for (S32 i = 0; i < range && nearest != 0; i++) {
        FUN_00630c3b(x, y, size, sides);
        FUN_00631236(true, x, y, size, size, corners);
        size += 2;
        x--;
        y--;
        tiles.clear();
        tiles.insert(tiles.end(), sides.begin(), sides.end());
        tiles.insert(tiles.end(), corners.begin(), corners.end());
        std::vector<U2DPoint<S32> >::iterator end = tiles.end();
        std::vector<U2DPoint<S32> >::iterator begin = tiles.begin();
        FUN_0042f21c(begin, end);
        for (std::vector<U2DPoint<S32> >::iterator j = tiles.begin(); j != tiles.end(); ++j) {
            S32 tileX = j->GetX();
            S32 tileY = j->GetY();
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tileX, tileY);
            if (tile == NULL)
                continue;
            RTSTileUnit *link = tile->mFirstUnit;
            if (mClassType == kClassLandCitizen) {
                for (; link != NULL; link = link->mNext) {
                    other = (EEUnit *)link->mUnit;
                    if (other == NULL || other == from || !FUN_005fee64(other, last, resource, withFamily17)
                        || !unit->FUN_00616255(other, tileX, tileY, false, false)
                        || std::find(tried.begin(), tried.end(), other) != tried.end()
                        || !DAT_00917bc8.IsOnMap(tileX, tileY)
                        || !DAT_00917bc8.FUN_004256be(unit, other->GetTileX(), other->GetTileY()))
                        continue;
                    GE3DPoint location;
                    S32 otherX = other->GetTileX();
                    S32 otherY = other->GetTileY();
                    FUN_005ff7ef(unit, otherX, otherY, other->mClass->mField_194, other->mClass->mField_194, location);
                    if (UMFloor(location.GetX()) == otherX && UMFloor(location.GetY()) == otherY)
                        continue;
                    if (other->mLink != NULL)
                        distance = UMFloor(other->mComplexUnit->FUN_005ffec0(middle));
                    else
                        distance = UMFloor(other->FUN_00545a2a(from));
                    U16 area = DAT_00917bc8.FUN_005f84d8(U2DPoint<S32>(unit->GetTileX(), unit->GetTileY()));
                    if (area != DAT_00917bc8.FUN_005f84d8(U2DPoint<S32>(UMFloor(location.GetX()), UMFloor(location.GetY()))))
                        distance += 400;
                    if (other->mClass->mFamily == 17 && other->mHitPoints == 0)
                        distance = 0;
                    if (distance < nearest) {
                        nearest = distance;
                        found = other;
                    }
                }
            } else {
                for (; link != NULL; link = link->mNext) {
                    other = (EEUnit *)link->mUnit;
                    if (other == NULL || other == from || resource != 1 && other->mResource != resource
                        || other->mClass->mClassType != kClassNaval || !withFamily17 && other->mClass->mFamily == 17
                        || !unit->FUN_00616255(other, tileX, tileY, false, false)
                        || !DAT_00917bc8.FUN_004256be(unit, other->GetTileX(), other->GetTileY())
                        || !FUN_005ffe43(unit, other))
                        continue;
                    if (other->mLink != NULL)
                        distance = UMFloor(other->mComplexUnit->FUN_005ffec0(middle));
                    else
                        distance = UMFloor(other->FUN_00545a2a(from));
                    if (distance < nearest) {
                        found = other;
                        nearest = distance;
                    }
                }
            }
        }
    }
    return found;
}

EEUnit *EEUCBasicCitizen::FUN_005ff50c(EEComplexUnit *unit, EEUnit *last, U32 resource, std::vector<EEUnit *> &tried)
{
    EEUGGather *goal = (EEUGGather *)unit->mCurrentGoal;
    S32 range = URound(unit->mUpgrade->mLineOfSight * 5.0f);
    EEUnit *target;

    // around what it gathered first
    if (goal != NULL && goal->mKind == kGoalGather && (target = goal->mResourceTarget) != NULL
        && DAT_00917bc8.FUN_004256be((EEComplexUnit *)target, unit->GetTileX(), unit->GetTileY())) {
        EEUnit *found = FUN_005fef27(unit, target, last, range, resource, tried, true);
        if (found != NULL)
            return found;
    }
    return FUN_005fef27(unit, unit, last, range, resource, tried, true);
}

EEComplexUnit *EEUCBasicCitizen::FUN_005ff597(EEComplexUnit *unit, bool withoutLast)
{
    std::vector<EEComplexUnit *> granaries;
    EEUnit *other = (EEUnit *)unit->mPlayer->mFirstUnit;
    EEComplexUnit *nearest = NULL;
    EEComplexUnit *last = NULL;
    bool isGranary = false;
    EEUnitGoal *goal = unit->mCurrentGoal;

    if (goal != NULL && goal->mKind == kGoalGather) {
        EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
        if (!withoutLast) {
            last = gather->mStorageTarget;
            if (last != NULL && last->mHitPoints > 0)
                nearest = last;
        }
        EEUnit *target = gather->mResourceTarget;
        if (target != NULL && target->mClass->mIndex == kUnitFarm) {
            FUN_0062fb49(target->GetComplexUnit(), granaries);
            for (std::vector<EEComplexUnit *>::iterator i = granaries.begin(); i != granaries.end(); ++i) {
                if (!(*i)->GetComplexUnit()->FUN_005e911a(unit, unit->GetResource())) {
                    unit->SetResourceAmount(0);
                    unit->SetResource((*i)->GetResource());
                }
#ifdef PORT
                if (IsFixed(kFixCitizensUseTheNearestGranary) && nearest != NULL
                    && (float)unit->FUN_00489d06(*i) >= unit->FUN_00406d5e(nearest))
                    continue;
                if (IsFixed(kFixCitizensUseTheNearestGranary) && (*i)->mHitPoints > 0 && (*i)->GetComplexUnit()->mUnknown340
                    && (*i)->GetComplexUnit()->FUN_00489d06(target) <= 20.0f) {
                    nearest = (*i)->GetComplexUnit();
                    isGranary = true;
                    continue;
                }
#endif
                if ((*i)->mHitPoints > 0 && (*i)->GetComplexUnit()->mUnknown340
                    && (nearest == NULL || (float)unit->FUN_00489d06(*i) < unit->FUN_00489d06(*i))
                    && (*i)->GetComplexUnit()->FUN_00489d06(target) <= 20.0f) {
                    nearest = (*i)->GetComplexUnit();
                    isGranary = true;
                }
            }
        }
    }
    if (unit->mClass->mClassType == kClassLandCitizen) {
        if (!isGranary) {
            for (; other != NULL; other = (EEUnit *)other->mNext) {
                EEComplexUnit *building = other->GetComplexUnit();
                if (building != NULL && building->mHitPoints > 0 && building->mClass->FUN_00404aee() && building != last
                    && building->FUN_005e911a(unit, unit->GetResource()) && building->mUnknown340
                    && (nearest == NULL || (float)unit->FUN_00489d06(other) < unit->FUN_00406d5e(nearest)))
                    nearest = building;
            }
        }
    } else {
        for (; other != NULL; other = (EEUnit *)other->mNext) {
            EEComplexUnit *building = other->GetComplexUnit();
            if (building != NULL && building->mHitPoints > 0
                && (building->mClass->mIndex == 36 || building->mClass->mIndex == 65) && building != last
                && building->FUN_005e911a(unit, unit->GetResource()) && building->mUnknown340
                && (nearest == NULL || (float)unit->FUN_00489d06(other) < unit->FUN_00406d5e(nearest)))
                nearest = building;
        }
    }
    return nearest;
}

void EEUCBasicCitizen::FUN_005ff7ef(EEComplexUnit *unit, S32 x, S32 y, S32 width, S32 height, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());
    EEUGGather *gather = dynamic_cast<EEUGGather *>(unit->GetCurrentGoal());
    EEUGBuildRepair *build = dynamic_cast<EEUGBuildRepair *>(unit->GetCurrentGoal());
    S32 fromX = unit->mTileX;
    S32 fromY = unit->mTileY;
    std::vector<U2DPoint<S32> >::iterator i;

    if (gather != NULL && gather->mIsGathering && gather->mResourceTarget != NULL
        && gather->mResourceTarget->mClass->mIndex == kUnitFarm) {
        EEUnit *farm = gather->mResourceTarget;
        for (S32 tileX = farm->mTileX; tileX < farm->mTileX + farm->mClass->mField_194; tileX++) {
            for (S32 tileY = farm->mTileY; tileY < farm->mTileY + farm->mClass->mField_194; tileY++)
                tiles.push_back(U2DPoint<S32>(tileX, tileY));
        }
    } else
        FUN_00630b90(x, y, width, height, tiles);
    for (i = tiles.begin(); i != tiles.end();) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(i->GetX(), i->GetY());
        if (tile == NULL || citizen->FUN_005ffd43(tile) || tile->mTerrainType == 9) {
            tiles.erase(i);
            i = tiles.begin();
        } else
            ++i;
    }
    RTSTile *at = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
    bool isInWater = at != NULL && (at->mTerrainType == 1 || at->mTerrainType == 10);
    if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind != kGoalGather && (isInWater || tiles.size() == 0)) {
        FUN_00631236(false, x, y, width, height, tiles);
        for (i = tiles.begin(); i != tiles.end();) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(i->GetX(), i->GetY());
            if (tile == NULL || citizen->FUN_005ffd43(tile)
                || isInWater && (tile->mTerrainType == 1 || tile->mTerrainType == 10) || tile->mTerrainType == 9) {
                tiles.erase(i);
                i = tiles.begin();
            } else
                ++i;
        }
    }
    if (build != NULL && build->mTargetClass->mIsInSet9) {
        for (i = tiles.begin(); i != tiles.end();) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(i->GetX(), i->GetY());
            bool isErased = false;
            if (tile != NULL) {
                for (RTSTileUnit *link = tile->mFirstUnit; link != NULL && !isErased; link = link->mNext) {
                    if (link->mUnit != NULL && ((EEUnit *)link->mUnit)->mClass->mIndex == build->mTargetType) {
                        i = tiles.erase(i);
                        isErased = true;
                    }
                }
            }
            if (!isErased)
                ++i;
        }
    }
    if (tiles.size() > 0) {
        std::vector<U2DPoint<S32> >::iterator nearest = tiles.begin();
        S32 least = (fromX - nearest->GetX()) * (fromX - nearest->GetX())
            + (fromY - nearest->GetY()) * (fromY - nearest->GetY());
        for (i = nearest + 1; i != tiles.end(); ++i) {
            S32 distance = (fromX - i->GetX()) * (fromX - i->GetX()) + (fromY - i->GetY()) * (fromY - i->GetY());
            if (distance < least) {
                nearest = i;
                least = distance;
            }
        }
        location.SetX(nearest->GetX() + 0.5f);
        location.SetY(nearest->GetY() + 0.5f);
        location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(nearest->GetX(), nearest->GetY())->mHeight);
    } else {
        location.SetX((KEPT)x);
        location.SetY((KEPT)y);
        location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(x, y)->mHeight);
    }
}

S32 EEUCBasicCitizen::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;
    EEUnitGoal *goal;
    EEComplexUnit *building;

    switch ((U32)trigger) {
    case kTriggerBuildingInBuildQueue:
        if ((S32)unit->mCitizenBuildQueue.size() > 0) {
            building = unit->FUN_005ede39();
            if (building != NULL) {
                unit->FUN_005f05bd(new EEUGBuildRepair(unit->GetPlayer(), building, true), false, 0);
                unit->FUN_005efcf0(kStateMoveToRepairSite);
                isTrue = true;
            }
        }
        break;
    case kTriggerBuildQueueEmpty:
        isTrue = unit->mCitizenBuildQueue.size() == 0;
        break;
    case kTriggerSmartTaskNotAssigned:
        isTrue = unit->mCurrentGoal != NULL;
        break;
    case kTriggerGoalIsRepairSite:
        goal = unit->mUnknown1ec;
        isTrue = goal != NULL && goal->mKind == kGoalBuildRepair;
        break;
    case kTriggerBuildingDestroyed:
    case kTriggerBuildingRepaired:
    case kTriggerResourceCapacityFilled:
    case kTriggerResourceCapacityEmpty:
    case kTriggerNewResourceFound:
    case kTriggerResourceDepleted:
    case kTriggerResourceInRange:
    case kTriggerStorageInRange:
    case kTriggerStorageFound:
    case kTriggerRepairSiteInRange:
    case kTriggerStorageDestroyed:
    case kTriggerBuildSiteClear:
    case kTriggerBuildSiteVisible:
    case kTriggerBuildSiteValid:
    case kTriggerResourceAccessible:
    case kTriggerWaitingAreaInRange:
    case kTriggerResourceTargetIsTree:
    case kTriggerOpenPositionAvailable:
    case kTriggerGoalIsBuild:
    case kTriggerGoalIsResource:
    case kTriggerGoalIsStorage:
    case kTriggerGoalIsWaitingArea:
        goal = unit->mUnknown1ec;
        if (goal != NULL && goal->FUN_0062871e(unit, trigger))
            result = goal != unit->mCurrentGoal ? 2 : 1;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

bool EEUCBasicCitizen::FUN_005ffd43(RTSTile *tile)
{
    bool result = false;

    for (RTSTileUnit *link = tile->mFirstUnit; link != NULL; link = link->mNext) {
        EEUnit *unit = (EEUnit *)link->mUnit;
        if (unit != NULL) {
            EEComplexUnit *complexUnit = unit->mComplexUnit;
            EEUnitClass *unitClass = unit->mClass;
            if (unitClass->mIndex != kUnitFarm && unitClass->mIndex != kUnitPathPoint && unitClass->mClassType != 0
                && (complexUnit == NULL || !complexUnit->FUN_005f3487())) {
                result = true;
                break;
            }
        }
    }
    return result;
}

void EEUCBasicCitizen::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

void EEUCBasicCitizen::FUN_00604e69(EEComplexUnit *unit)
{
    S32 left = 0;
    S32 time = unit->mUnknown2b8;

    if (time > 0) {
        S32 passed = gPhysicsThread->mTickMilliseconds;
        if (passed == 0)
            passed = 1;
        left = time - passed;
        if (left > 0)
            unit->SetUnknown2b8(left);
        else
            unit->SetUnknown2b8(0);
    }
    if (unit->mUnknown2b8 == 0) {
        switch (unit->GetState()) {
        case kStateRepairBuilding:
        case kStateGatherResource:
            EEUnitGoal *goal = unit->mCurrentGoal;
            if (goal != NULL)
                goal->FUN_0060d7a5(unit);
            time = unit->mUnknown2b8;
            // what it went beyond the last one's end counts for the next
            if (time > 0) {
                if (time > -left)
                    unit->SetUnknown2b8(time + left);
                else
                    unit->SetUnknown2b8(1);
            }
            break;
        }
    }
#ifdef PORT
    ResearchTicks(unit);
#endif
}

bool EEUCBasicCitizen::FUN_005ffe43(EEComplexUnit *unit, EEUnit *resource)
{
    GE3DPoint location;
    S32 x = resource->mTileX;
    S32 y = resource->mTileY;

    FUN_005ff7ef(unit, x, y, resource->mClass->mField_194, resource->mClass->mField_194, location);
    return UMFloor(location.GetX()) != x || UMFloor(location.GetY()) != y;
}

// The linker keeps one of all the functions with the same code: these are others' too
void EEUCBasicCitizen::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
}
