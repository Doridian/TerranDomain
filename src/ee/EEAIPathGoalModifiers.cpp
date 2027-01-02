#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIPathGoalModifiers.h"

#include "../common/Edition.h"
#include "EEActiveGroup.h"
#include "EEAIAStarBoundedPathGoal.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#ifdef PORT
// (our name) Whether a ship stands there that another has to go around: one of its own group doesn't count, but for carriers.
// aoc:0040fa75, aoc:0040fb08
static bool IsStandingShip(const EEComplexUnit *unit, const EEComplexUnit *own)
{
    if (unit == NULL || unit == own || unit->mVelocity != 0.0f || !unit->mClass->mField_208)
        return false;
    bool isOfGroup = unit->mActiveGroup != NULL && unit->mActiveGroup == own->mActiveGroup;
    if ((own->mClass->mTerrain & kUnitInSpace) != 0)
        return (unit->mClass->mTerrain & kUnitInSpace) != 0 && !isOfGroup;
    return (unit->mClass->mTerrain & kUnitOnWater) != 0
           && (!isOfGroup || unit->mClass->mIndex == 0x7e || unit->mClass->mIndex == 0x7f)
           && unit->mClass->GetIsBelow() == own->mClass->GetIsBelow();
}
#define IS_STANDING_SHIP(unit, own) IsStandingShip(unit, own)
#else
// whether a ship stands there that another has to go around: one of its own group doesn't count
#define IS_STANDING_SHIP(unit, own) \
    (unit != NULL && unit->mVelocity == 0.0f && unit != own && (unit->mClass->mTerrain & kUnitOnWater) != 0 \
     && unit->mClass->mField_208 \
     && (unit->mActiveGroup == NULL || unit->mActiveGroup != own->mActiveGroup || unit->mClass->mIndex == 0x7e \
         || unit->mClass->mIndex == 0x7f) \
     && unit->mClass->GetIsBelow() == own->mClass->GetIsBelow())
#endif

// whether there's no unit in the region of the map that a tile is in
#define IS_REGION_EMPTY(x, y) \
    ((units = map->mUnitRegions->FUN_00414c3e(map->mUnitRegions->GetRegion(x, y))) != NULL && units->mUnits.size() == 0)

#ifdef PORT
// (our names)
static bool IsOpenTo(const RTSTile *tile, const EEComplexUnit *own)
{
    if (tile->mUnknown14 != 0)
        return false;
    return (own->mClass->mTerrain & kUnitInSpace) != 0 ? tile->mTerrainType == kTerrainSpace
                                                       : tile->mTerrainType == 1 || tile->mTerrainType == 10;
}
#define IS_NOT_OPEN_WATER(tile) (tile != NULL && !IsOpenTo(tile, own))

// The Art of Conquest's ships don't turn for nothing
static U32 GetTurnCost(const EEAIAStarPathfindingGoalBase *goal, S32 fromX, S32 fromY, S32 x, S32 y)
{
    const U32 kTurnCost = 6;

    return IsConquest() && (x - fromX != fromX - goal->mBeforeX || y - fromY != fromY - goal->mBeforeY) ? kTurnCost : 0;
}
#else
#define IS_NOT_OPEN_WATER(tile) \
    (tile != NULL && (tile->mUnknown14 != 0 || (tile->mTerrainType != 1 && tile->mTerrainType != 10)))
#endif

U32 EEAIPathGoalModifierSea::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile = map->FUN_004039ac(x, y);
    U32 cost = fromX == x || fromY == y ? 10 : 14;
    S32 slope = tile->mUnknown14;
    EEComplexUnit *own = mGoal->mUnit;
    S32 distance = own->mUnknown2dc;
    S32 reach = 1;
    RTSRegion<EEComplexUnit *> *units;
    EEComplexUnit *unit;

    RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
        unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
        if (IS_STANDING_SHIP(unit, own)) {
            cost *= 5;
            break;
        }
    }
#ifdef PORT
    cost += GetTurnCost(mGoal, fromX, fromY, x, y);
#endif
    if (mGoal->mAvoidsShips) {
        if (own->GetPlayer()->mTechTree->GetCurrentEpoch() >= 10)
            reach = 2;
        if (!(IS_REGION_EMPTY(x, y) && IS_REGION_EMPTY(x - reach, y - reach) && IS_REGION_EMPTY(x + reach, y + reach)
              && IS_REGION_EMPTY(x + reach, y - reach) && IS_REGION_EMPTY(x - reach, y + reach))) {
            S32 right = reach + x;
            S32 bottom = reach + y;
            for (S32 otherX = x - reach; otherX <= right; otherX++) {
                for (S32 otherY = y - reach; otherY <= bottom; otherY++) {
                    if (otherX == fromX && otherY == fromY)
                        continue;
                    RTSTile *other = map->FUN_004039ac(otherX, otherY);
                    if (other == NULL)
                        continue;
                    for (at = other->mFirstUnit; at != NULL; at = at->mNext) {
                        unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                        if (IS_STANDING_SHIP(unit, mGoal->mUnit)) {
                            if (UMAbs(x - otherX) > 1 && UMAbs(y - otherY) > 1)
                                cost *= 3;
                            else
                                cost *= 2;
                            break;
                        }
                    }
                }
            }
        }
    }
    own = mGoal->mUnit;
    if (own->mUnknown2dc != 0) {
        U2DPoint<S32> other;
        if (slope != 0) {
            cost += UMAbs(slope);
            cost *= 2;
        } else {
            FUN_00632e7c(x, y, &other.X(), &other.Y(), 4, distance);
            tile = map->GetTile(other.GetX(), other.GetY());
            if (IS_NOT_OPEN_WATER(tile)) {
                cost *= 2;
            } else {
                FUN_00632e7c(x, y, &other.X(), &other.Y(), 3, distance);
                tile = map->GetTile(other.GetX(), other.GetY());
                if (IS_NOT_OPEN_WATER(tile)) {
                    cost *= 2;
                } else {
                    FUN_00632e7c(x, y, &other.X(), &other.Y(), 1, distance);
                    tile = map->GetTile(other.GetX(), other.GetY());
                    if (IS_NOT_OPEN_WATER(tile)) {
                        cost *= 2;
                    } else {
                        FUN_00632e7c(x, y, &other.X(), &other.Y(), 6, distance);
                        tile = map->GetTile(other.GetX(), other.GetY());
                        if (IS_NOT_OPEN_WATER(tile))
                            cost *= 2;
                    }
                }
            }
        }
    } else if (slope != 0) {
        if (own->mActiveGroup == NULL || own->mActiveGroup->FUN_0055d82a() <= 1) {
            if (!mGoal->mNearGoal.IsInside(x, y))
                cost += UMAbs(slope);
        }
    }
    return cost;
}

bool EEAIPathGoalModifierSea::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    EEComplexUnit *unit = mGoal->mUnit;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result;
    if (!map->IsOnEdge(x, y) && CAN_ENTER(unit, tile->mTerrainType)) {
        result = true;
        RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->FUN_006167c7(unit)) {
                result = false;
                break;
            }
        }
        if (result) {
            S32 slope = DAT_00917bc8.FUN_00425632(x, y);
            if (slope != 0) {
                if (unit->mUnknown2e0 == 0)
                    ;
                else if (unit->mUnknown2e0 == 2)
                    result = slope >= 0;
                else if (unit->mUnknown2e0 == 3)
                    result = false;
            }
        }
    } else {
        result = false;
    }
    return result;
}

EEAIBoundedPathGoalModifierBase::EEAIBoundedPathGoalModifierBase(EEAIAStarBoundedPathGoal *goal)
    : EEAIPathGoalModifierBase(goal)
{
    mBoundedGoal = goal;
}

void EEAIBoundedPathGoalModifierBase::FUN_00413689(EEAIAStarBoundedPathGoal *goal)
{
    mBoundedGoal = goal;
    EEAIAStarPathfindingGoalBase *base;
    if (goal != NULL)
        base = goal;
    else
        base = NULL;
    mGoal = base;
}

EEAIBPGModifierSea::EEAIBPGModifierSea(EEAIAStarBoundedPathGoal *goal) : EEAIBoundedPathGoalModifierBase(goal)
{
}

U32 EEAIBPGModifierSea::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile = map->FUN_004039ac(x, y);
    U32 cost = fromX == x || fromY == y ? 10 : 14;
    S32 slope = tile->mUnknown14;
    EEComplexUnit *own = mGoal->mUnit;
    S32 distance = own->mUnknown2dc;
    S32 reach = 1;
    RTSRegion<EEComplexUnit *> *units;
    EEComplexUnit *unit;

    RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
        unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
        if (IS_STANDING_SHIP(unit, own)) {
            cost *= 5;
            break;
        }
    }
#ifdef PORT
    cost += GetTurnCost(mGoal, fromX, fromY, x, y);
#endif
    if (mGoal->mAvoidsShips) {
        if (own->GetPlayer()->mTechTree->GetCurrentEpoch() >= 10 && !mGoal->mUnknown72)
            reach = 2;
        if (!(IS_REGION_EMPTY(x, y) && IS_REGION_EMPTY(x - reach, y - reach) && IS_REGION_EMPTY(x + reach, y + reach)
              && IS_REGION_EMPTY(x + reach, y - reach) && IS_REGION_EMPTY(x - reach, y + reach))) {
            S32 right = reach + x;
            S32 bottom = reach + y;
            for (S32 otherX = x - reach; otherX <= right; otherX++) {
                for (S32 otherY = y - reach; otherY <= bottom; otherY++) {
                    if (otherX == fromX && otherY == fromY)
                        continue;
                    RTSTile *other = map->FUN_004039ac(otherX, otherY);
                    if (other == NULL)
                        continue;
                    for (at = other->mFirstUnit; at != NULL; at = at->mNext) {
                        unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
                        if (IS_STANDING_SHIP(unit, mGoal->mUnit)) {
                            if (mGoal->mUnknown72)
                                break;
                            if (UMAbs(x - otherX) > 1 && UMAbs(y - otherY) > 1)
                                cost *= 3;
                            else
                                cost *= 2;
                            break;
                        }
                    }
                }
            }
        }
    }
    own = mGoal->mUnit;
    if (own->mUnknown2dc != 0 && !mGoal->mUnknown72) {
        U2DPoint<S32> other;
        if (slope != 0) {
            cost += UMAbs(slope);
            cost *= 2;
        } else {
            FUN_00632e7c(x, y, &other.X(), &other.Y(), 4, distance);
            tile = map->GetTile(other.GetX(), other.GetY());
            if (IS_NOT_OPEN_WATER(tile)) {
                cost *= 2;
            } else {
                FUN_00632e7c(x, y, &other.X(), &other.Y(), 3, distance);
                tile = map->GetTile(other.GetX(), other.GetY());
                if (IS_NOT_OPEN_WATER(tile)) {
                    cost *= 2;
                } else {
                    FUN_00632e7c(x, y, &other.X(), &other.Y(), 1, distance);
                    tile = map->GetTile(other.GetX(), other.GetY());
                    if (IS_NOT_OPEN_WATER(tile)) {
                        cost *= 2;
                    } else {
                        FUN_00632e7c(x, y, &other.X(), &other.Y(), 6, distance);
                        tile = map->GetTile(other.GetX(), other.GetY());
                        if (IS_NOT_OPEN_WATER(tile))
                            cost *= 2;
                    }
                }
            }
        }
    } else if (slope != 0) {
        if (own->mActiveGroup == NULL || own->mActiveGroup->FUN_0055d82a() <= 1) {
            if (!mGoal->mNearGoal.IsInside(x, y))
                cost += UMAbs(slope);
        }
    }
    return cost;
}

bool EEAIBPGModifierSea::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    EEComplexUnit *unit = mBoundedGoal->mUnit;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result;
    if (!map->IsOnEdge(x, y) && CAN_ENTER(unit, tile->mTerrainType)) {
        result = true;
        RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->FUN_006167c7(unit)) {
                result = false;
                break;
            }
        }
        if (result) {
            S32 slope = DAT_00917bc8.FUN_00425632(x, y);
            if (slope != 0) {
                if (unit->mUnknown2e0 == 0)
                    ;
                else if (unit->mUnknown2e0 == 2)
                    result = slope >= 0;
                else if (unit->mUnknown2e0 == 3)
                    result = false;
            }
        }
    } else {
        result = false;
    }
    return result;
}

EEAIBPGModifierEnemyIsAttackableByUnit::EEAIBPGModifierEnemyIsAttackableByUnit(EEComplexUnit *unit, EEComplexUnit *enemy)
{
    mUnit = unit;
    mUnit->Reference();
    mEnemy = enemy;
    mEnemy->Reference();
    KEPT range = unit->mUpgrade->mRange;
    mRange = range * range;
}

EEAIBPGModifierEnemyIsAttackableByUnit::~EEAIBPGModifierEnemyIsAttackableByUnit()
{
    mUnit->FUN_004fcad3();
    mEnemy->FUN_004fcad3();
}

bool EEAIBPGModifierEnemyIsAttackableByUnit::FUN_00414b9b(EEAIAStarNode *node)
{
    U2DPoint<S32> tile;
    bool result = node == NULL;
    if (!result) {
        tile.SetXY(node->mX, node->mY);
        if (tile.FUN_0041210d(mBoundedGoal->mUnknown54) <= mRange) {
            mBoundedGoal->mUnknown54 = tile;
            mBoundedGoal->mGoal = tile;
            result = true;
        }
    }
    return result;
}

U32 EEAIBPGModifierEnemyIsAttackableByUnit::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    return 10;
}

bool EEAIBPGModifierEnemyIsAttackableByUnit::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result;
    if (!map->IsOnEdge(x, y) && CAN_ENTER(mUnit, tile->mTerrainType)) {
        result = true;
        RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->FUN_006167c7(mUnit)) {
                result = false;
                break;
            }
        }
        if (result && (mUnit->mClass->mTerrain & kUnitOnWater)) {
            S32 slope = DAT_00917bc8.FUN_00425632(x, y);
            if (slope != 0) {
                if (mUnit->mUnknown2e0 == 0)
                    ;
                else if (mUnit->mUnknown2e0 == 2)
                    result = slope >= 0;
                else if (mUnit->mUnknown2e0 == 3)
                    result = false;
            }
        }
    } else {
        result = false;
    }
    return result;
}

EEAIBPGModifierWallsDoNotBlock::EEAIBPGModifierWallsDoNotBlock()
{
}

U32 EEAIBPGModifierWallsDoNotBlock::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    S32 isStraight = fromX == x || fromY == y;
    return isStraight ? 10 : 14;
}

bool EEAIBPGModifierWallsDoNotBlock::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    bool result;
    if (!EEWorld::DAT_00918300.GetMap()->IsOnEdge(x, y) && (CAN_ENTER(mBoundedGoal->mUnit, tile->mTerrainType))) {
        result = true;
        RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->mClass->mIsInSet9 && !((EEUnit *)at->mUnit)->FUN_006167c7(mBoundedGoal->GetUnit())) {
                result = false;
                break;
            }
        }
    } else {
        result = false;
    }
    return result;
}

U32 EEAIGPGModifierComputerPlayerWallPather::FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
{
    S32 isStraight = fromX == x || fromY == y;
    return isStraight ? 10 : 14;
}

bool EEAIGPGModifierComputerPlayerWallPather::FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    bool result;
    if (!EEWorld::DAT_00918300.GetMap()->IsOnEdge(x, y) && (tile->mTerrainType == 10 || CAN_ENTER(mBoundedGoal->mUnit, tile->mTerrainType))) {
        result = true;
        RTSTileUnit *at;
    for (at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->mClass->mUnknown619 && !((EEUnit *)at->mUnit)->FUN_006167c7(mBoundedGoal->GetUnit())) {
                result = false;
                break;
            }
        }
    } else {
        result = false;
    }
    return result;
}
