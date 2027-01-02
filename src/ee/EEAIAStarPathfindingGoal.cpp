#define U2DPOINT_INLINE
#include "EEAIAStarPathfindingGoal.h"

#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include "../common/Fixes.h"

#ifdef PORT
#define IS_NARROW(tile, x, y) \
    (tile != NULL \
     && (tile->mUnknown14 != 0 || !CAN_ENTER(mUnit, tile->mTerrainType) \
         || mArea != (IsFixed(kFixBigUnitsLookAroundThem) ? DAT_00917bc8.FUN_00412f4c(other.GetX(), other.GetY()) \
                                                        : DAT_00917bc8.FUN_00412f4c(x, y))))
#else
#define IS_NARROW(tile, x, y) \
    (tile != NULL \
     && (tile->mUnknown14 != 0 || !CAN_ENTER(mUnit, tile->mTerrainType) \
         || mArea != DAT_00917bc8.FUN_00412f4c(x, y)))
#endif

EEAIAStarPathfindingGoal::EEAIAStarPathfindingGoal()
{
}

EEAIAStarPathfindingGoal::~EEAIAStarPathfindingGoal()
{
}

void EEAIAStarPathfindingGoal::FUN_0041cbfb()
{
    FUN_00412e80();
    FUN_00429561();
}

void EEAIAStarPathfindingGoal::FUN_0041cc0f(EEAIAStarMachineBase *machine)
{
    EEAIAStarNode *last = mStorage->GetCurrent();
    if (last == NULL) {
        bool hasOpen = mStorage->GetOpen() != NULL || mStorage->GetCheapest() != NULL;
        for (S32 i = mStorage->GetHashSize() - 1; i >= 0 && !hasOpen; i--)
            hasOpen = mStorage->GetOpenOf(i) != NULL;
        if (!hasOpen) {
            mIsPartial = true;
            mUnknown2d = mUnknown2a;
        }
    } else if (UMAbs(last->mX - mGoal.GetX()) <= 1 && UMAbs(last->mY - mGoal.GetY()) <= 1) {
        mIsPartial = !FUN_0041d4a0(last->mX, last->mY, true);
        mUnknown2d = mUnknown2a;
    }
    if (!mIsPartial) {
        S32 steps = machine->mSteps;
        mIsPartial = steps >= machine->FUN_004a4380();
    }
}

bool EEAIAStarPathfindingGoal::FUN_0041cca8(EEAIAStarNode *node)
{
    bool result = node == NULL;
    if (!result) {
        result = UMAbs(node->mX - mGoal.GetX()) <= 1 && UMAbs(node->mY - mGoal.GetY()) <= 1;
        if (result) {
            if (node->mX == mGoal.GetX() && node->mY == mGoal.GetY()) {
                result = true;
            } else {
                // next to it: that will do if it can't be entered itself
                result = !FUN_0041d4a0(mGoal.GetX(), mGoal.GetY(), true);
                if (result) {
                    S32 dx = node->mX - mGoal.GetX();
                    S32 dy = node->mY - mGoal.GetY();
                    if (mMachine->mNoCorners && UMAbs(dx) == 1 && UMAbs(dy) == 1) {
                        // meant are perhaps the two tiles between them; these are the one
                        // behind the node, and the goal
                        result = FUN_0041d4a0(node->mX + dx, node->mY + dy, false);
                        if (result)
                            result = FUN_0041d4a0(node->mX - dx, node->mY - dy, false);
                    }
                }
            }
        }
    }
    return result;
}

void EEAIAStarPathfindingGoal::FUN_0041cd75(std::vector<U2DPoint<S32> > &way)
{
    S32 x = 0;
    S32 y = 0;
    if (mStorage->FUN_0041f9f2(x, y)) {
        way.push_back(U2DPoint<S32>(x, y));
        bool isMore;
        do {
            isMore = mStorage->FUN_0041fa8b(x, y);
            if (isMore == true)
                way.push_back(U2DPoint<S32>(x, y));
        } while (isMore);
    }
}

void EEAIAStarPathfindingGoal::FUN_0041cdec(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles)
{
    EEAIAStarNode *node;

    FUN_0041cd75(way);
    tiles.reserve(mMachine->mSteps);
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext)
        tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext)
        tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
}

void EEAIAStarPathfindingGoal::FUN_0041ce5f(std::vector<GE3DPoint> &way)
{
    S32 x = 0;
    S32 y = 0;
    if (mStorage->FUN_0041f9f2(x, y)) {
        way.push_back(GE3DPoint((KEPT)x + mOffset.GetX(), (KEPT)y + mOffset.GetY(), 0.0f));
        bool isMore;
        do {
            isMore = mStorage->FUN_0041fa8b(x, y);
            if (isMore == true)
                way.push_back(GE3DPoint((KEPT)x + mOffset.GetX(), (KEPT)y + mOffset.GetY(), 0.0f));
        } while (isMore);
    }
}

void EEAIAStarPathfindingGoal::FUN_0041cf00(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles)
{
    EEAIAStarNode *node;
    S32 i;

    FUN_0041ce5f(way);
    tiles.reserve(mMachine->mSteps);
    for (node = mStorage->GetCheapest(); node != NULL; node = node->mNext)
        tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext)
        tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    for (i = mStorage->GetHashSize() - 1; i >= 0; i--) {
        for (node = mStorage->GetClosedOf(i); node != NULL; node = node->mNext)
            tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext)
        tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    for (i = mStorage->GetHashSize() - 1; i >= 0; i--) {
        for (node = mStorage->GetOpenOf(i); node != NULL; node = node->mNext)
            tiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

U32 EEAIAStarPathfindingGoal::FUN_0041cfff(U32 fromX, U32 fromY, U32 x, U32 y)
{
    RTSTile *tile = mMap->FUN_004039ac(x, y);
    U32 cost = fromX == x || fromY == y ? 10 : 14;

    if (x != mGoal.GetX() || y != mGoal.GetY()) {
        for (RTSTileUnit *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            EEComplexUnit *unit = ((EEUnit *)at->mUnit)->GetComplexUnit();
            if (unit != NULL && unit != mUnit && unit->mClass->mField_208 && !unit->FUN_005f3487()
                && (unit->mActiveGroup == NULL || unit->mActiveGroup != mUnit->mActiveGroup || unit->mUnknown244 >= 1.0f)
                && (unit->GetState() == kStateIdle || unit->GetState() == kStateAttackEnemyUnit)) {
                if (unit->mUnknown244 >= 1.0f && mUnit->mClass->mInnerCollisionSphere < 1.0f)
                    cost += 150;
                else
                    cost += 50;
            }
        }
    }
    if (mUnit->mClass->mInnerCollisionSphere >= 1.0f) {
        S32 distance = mUnit->mUnknown2dc;
        if (distance != 0 && !GOES_THROUGH_WOODS(mUnit)) {
            EEMap *map = EEWorld::DAT_00918300.GetMap();
            U2DPoint<S32> other;
            FUN_00632e7c(x, y, &other.X(), &other.Y(), 4, distance);
            tile = map->GetTile(other.GetX(), other.GetY());
            if (IS_NARROW(tile, x, y)) {
                cost *= 2;
            } else {
                FUN_00632e7c(x, y, &other.X(), &other.Y(), 3, distance);
                tile = map->GetTile(other.GetX(), other.GetY());
                if (IS_NARROW(tile, x, y)) {
                    cost *= 2;
                } else {
                    FUN_00632e7c(x, y, &other.X(), &other.Y(), 1, distance);
                    tile = map->GetTile(other.GetX(), other.GetY());
                    if (IS_NARROW(tile, x, y)) {
                        cost *= 2;
                    } else {
                        FUN_00632e7c(x, y, &other.X(), &other.Y(), 6, distance);
                        tile = map->GetTile(other.GetX(), other.GetY());
                        if (IS_NARROW(tile, x, y))
                            cost *= 2;
                    }
                }
            }
        }
    }
    return cost;
}

bool EEAIAStarPathfindingGoal::FUN_0041d36a(RTSTile *tile, S32 x, S32 y, bool isEnd)
{
    bool result;
    if (!mMap->IsOnEdge(x, y) && CAN_ENTER(mUnit, tile->mTerrainType)) {
        result = true;
        for (RTSTileUnit *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            if (!((EEUnit *)at->mUnit)->FUN_006167c7(mUnit)) {
                result = false;
                break;
            }
        }
    } else {
        result = false;
    }
    return result;
}

bool EEAIAStarPathfindingGoal::FUN_0041d3e5()
{
    EEAIAStarPathfindingGoalBase::FUN_0041d3e5();
    FUN_0041d710(mStart, 3);
    FUN_0041d6e6(mGoal, 3);
    return true;
}

void EEAIAStarPathfindingGoal::FUN_0041d412()
{
    FUN_0041d73a(mGoal);
    for (S32 i = mBlocked.size() - 1; i >= 0; i--)
        mStorage->FUN_0042034e(mBlocked[i].GetX(), mBlocked[i].GetY(), false);
}

bool EEAIAStarPathfindingGoal::FUN_0041d4a0(U32 x, U32 y, bool isEnd)
{
    RTSTile *tile = mMap->GetTile(x, y);
    return tile != NULL ? FUN_00412f15(tile, x, y, isEnd) : false;
}
