#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIGraphPathGoalModifiers.h"

#include "EEAIAStarPathGraphGoal.h"
#include "EEAIContinentManager.h"
#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EECPAttackSubGroup.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUCGate.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"

extern EEInfluenceTable *DAT_00918e20;          // EEWorld's

// costs the compiler's inline budget, as something in the original does: no code
#define TEN_SIZES(items) (items).size(), (items).size(), (items).size(), (items).size(), (items).size(), \
    (items).size(), (items).size(), (items).size(), (items).size(), (items).size()

// the kinds that are water, for ships
#define IS_WATER(kind) (kind == 2 || (kind > 6 && kind <= 11))

#define ARE_STRAIGHT(a, b) (a->mPlace.GetX() == b->mPlace.GetX() || a->mPlace.GetY() == b->mPlace.GetY())

EEAIGPGModiferUseInfluenceCostsBase::EEAIGPGModiferUseInfluenceCostsBase(S32 player, S32 enemy,
                                                                         const EERouteFactors &factors)
    : mFactors(factors), mPlayer(player), mEnemy(enemy)
{
}

EEAIGPGModiferUseInfluenceCostsBase::EEAIGPGModiferUseInfluenceCostsBase(S32 player, S32 enemy)
    : mFactors(0.0f), mPlayer(player), mEnemy(enemy)
{
}

U32 EEAIGPGModiferUseInfluenceCostsBase::FUN_0041404d(EEAIAStarGraphNode *from, EEAIPathSubSector *to, bool isAll)
{
    EEInfluenceTable *influence = DAT_00918e20;
    U2DPoint<S32> region(to->mCenter.GetX() / influence->mTilesPerRegion, to->mCenter.GetY() / influence->mTilesPerRegion);
    return 1 + (isAll ? influence->FUN_004a05e4(mPlayer, region, true) : influence->FUN_00414bcb(mEnemy, region));
}

EEAIGPModifierEnemyAvoidance::EEAIGPModifierEnemyAvoidance(U32 player) : EEAIGPGModiferUseInfluenceCostsBase(player, 0)
{
}

S32 EEAIGPModifierEnemyAvoidance::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    S32 cost;
    EEInfluenceTable *influence = DAT_00918e20;
    U2DRectangle<S32> regions;
    TEN_SIZES(to->mNeighbours), TEN_SIZES(to->mNeighbours), TEN_SIZES(to->mNeighbours);
    U2DPoint<S32> region(to->mCenter.GetX() / influence->mTilesPerRegion, to->mCenter.GetY() / influence->mTilesPerRegion);
    if (from->mSubSector->mSector != to->mSector)
        cost = ARE_STRAIGHT(from->mSubSector->mSector, to->mSector) ? 10 : 14;
    else
        cost = 1;
    regions.SetTop(region.GetY() - 1);
    regions.SetLeft(region.GetX() - 1);
    regions.SetRight(region.GetX() + 1);
    regions.SetBottom(region.GetY() + 1);
    if (influence->FUN_004a0651(mPlayer, regions, true) > 0)
        cost += 350;
    if (cost <= 1)
        cost = 1;
    return cost;
}

bool EEAIGPModifierEnemyAvoidance::FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    bool result = mGoal->mPassable.mIsPassable[subSector->mKind];
    if (!result && subSector->mKind == 14)
        result = subSector->FUN_0042e9de(mPlayer);
    if (result && from != NULL && subSector->mBetween.size() > 0)
        result = mGoal->FUN_0041e5fa(subSector, from);
    return result;
}

EEAIGPGModifierLandAttackSubGroupRoutePlanner::EEAIGPGModifierLandAttackSubGroupRoutePlanner(
    EECPAttackSubGroup *subGroup, U16 from, U16 to, bool isAnyContinent, const EERouteFactors &factors)
    : EEAIGPGModiferUseInfluenceCostsBase(subGroup->mUnknown190->GetPlayerNumber(),
                                          subGroup->mTask.mPlayer != NULL ? subGroup->mTask.mPlayer->GetPlayerNumber() : -1,
                                          factors)
{
    mFrom = from;
    mTo = to;
    mSubGroup = subGroup;
    mIsAnyContinent = isAnyContinent;
    mKeepsWalls = true;
}

// whether a player isn't an enemy of another; nature's walls count as anyone's
#define IS_OWN_OR_FRIEND(player, own) \
    (player != NULL && player->GetPlayerNumber() != 0 && !own->IsEnemy(player))

S32 EEAIGPGModifierLandAttackSubGroupRoutePlanner::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    std::vector<SubSectorPair> between;
    EEAIPathSubSector *fromSubSector = from->mSubSector;
    S32 kind = to->mKind;
    S32 cost = ARE_STRAIGHT(fromSubSector->mSector, to->mSector) ? 10 : 14;
    EEPlayer *player;
    S32 more;

    if (kind == 13) {
        player = EEWorld::DAT_00918300.GetPlayer(to->mPlayer);
        more = 750;
        if (IS_OWN_OR_FRIEND(player, mSubGroup->mUnknown190))
            more = 3750;
        if (mFactors.mWall != 1.0f)
            cost += URound(more * mFactors.mWall);
        else
            cost += more;
    } else if (kind == 14) {
        if (mFactors.mGate != 1.0f)
            cost += URound(mFactors.mGate * 800.0f);
        else
            cost += 800;
    }
    float influence = FUN_0041404d(from, to, false);
    if (influence != 0.0f)
        cost += URound(mFactors.mInfluence * (influence * 1.85f));
    to->FUN_0042e988(fromSubSector->mID, between);
    between.size(), between.size(), between.size(), between.size();
    TEN_SIZES(between), between.size(), between.size();
    for (S32 i = between.size() - 1; i >= 0; i--) {
        if (between[i].first->mKind == 13 || between[i].second->mKind == 13) {
            more = 750;
            player = EEWorld::DAT_00918300.GetPlayer(between[i].first->mPlayer);
            if (player != NULL && player->GetPlayerNumber() != 0) {
                if (!mSubGroup->mUnknown190->IsEnemy(player))
                    more = 3750;
            } else {
                player = EEWorld::DAT_00918300.GetPlayer(between[i].second->mPlayer);
                if (IS_OWN_OR_FRIEND(player, mSubGroup->mUnknown190))
                    more = 3750;
            }
            if (mFactors.mWall != 1.0f)
                cost += URound(more * mFactors.mWall);
            else
                cost += more;
            break;
        }
        if (between[i].first->mKind == 14 || between[i].second->mKind == 14) {
            if (mFactors.mGate != 1.0f)
                cost += URound(mFactors.mGate * 800.0f);
            else
                cost += 800;
            break;
        }
    }
    switch (kind) {
    case 13:
        if (mGoal->mStartSubSector->mID != fromSubSector->mID) {
            S32 fromKind = fromSubSector->mKind;
            if (IS_WATER(fromKind))
                cost *= 10;
        }
        break;
    case 4:
        if (mFactors.mForest != 1.0f)
            cost = URound(cost * mFactors.mForest);
        break;
    case 3:
        if (mFactors.mCliff != 1.0f)
            cost = URound(cost * mFactors.mCliff);
        break;
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        if (mFactors.mWater != 1.0f)
            cost = URound(cost * mFactors.mWater);
        break;
    }
    if (!mIsAnyContinent) {
        U16 continent = DAT_00917bc8.FUN_00412f4c(to->mCenter.GetX(), to->mCenter.GetY());
        if (continent != mTo && continent != mFrom
            && DAT_00917bc8.mUnknownfc[mFrom * DAT_00917bc8.mContinentCount + continent])
            cost *= 50;
    }
    if (cost <= 1)
        cost = 1;
    return cost;
}

bool EEAIGPGModifierLandAttackSubGroupRoutePlanner::FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    U32 kind = subSector->mKind;
    bool result = mGoal->mPassable.mIsPassable[kind];
    if (!result && kind == 14)
        result = subSector->FUN_0042e9de(mPlayer);
    if (result == true && subSector->mKind == 13 && mKeepsWalls) {
        EEComplexUnit *wall = subSector->FUN_0042e814();
        if (wall != NULL && !mSubGroup->mUnknown190->IsEnemy(wall->GetPlayer()))
            result = false;
        else
            result = true;
    }
    if (result && from != NULL && subSector->mBetween.size() > 0) {
        result = mGoal->FUN_0041e5fa(subSector, from);
        if (result && mFactors.mWater != 0.0f) {
            EEMap *map = EEWorld::DAT_00918300.GetMap();
            if (map->FUN_004039ac(subSector->mCenter.GetX(), subSector->mCenter.GetY()) != NULL) {
                S32 terrain = map->FUN_004039ac(subSector->mCenter.GetX(), subSector->mCenter.GetY())->mTerrainType;
                if ((terrain == kTerrainDeepWater || terrain == kTerrainShallowWater)
                    && map->FUN_0040dd00(from->mCenter) != NULL) {
                    terrain = map->FUN_0040dd00(from->mCenter)->mTerrainType;
                    if (terrain == kTerrainDeepWater || terrain == kTerrainShallowWater) {
                        std::vector<SubSectorPair> between;
                        subSector->FUN_0042e988(from->mID, between);
                        result = between.size() == 0;
                        for (S32 i = between.size() - 1; i >= 0 && !result; i--) {
                            S32 kind = between[i].first->mKind;
                            if (IS_WATER(kind)) {
                                result = true;
                            } else {
                                kind = between[i].second->mKind;
                                if (IS_WATER(kind))
                                    result = true;
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

S32 EEAIGPGModifierLandWallAvoider::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    std::vector<SubSectorPair> between;
    S32 kind = to->mKind;
    S32 cost = ARE_STRAIGHT(from->mSubSector->mSector, to->mSector) ? 10 : 14;
    if (kind == 13)
        cost *= 2;
    to->FUN_0042e988(from->mSubSector->mID, between);
    between.size(), between.size(), between.size(), between.size(), between.size(), between.size();
    for (S32 i = between.size() - 1; i >= 0; i--) {
        if ((between[i].first->mKind == 13
             && (between[i].second->mKind == 13 || !mGoal->mPassable.mIsPassable[between[i].second->mKind]))
            || (between[i].second->mKind == 13
                && (between[i].first->mKind == 13 || !mGoal->mPassable.mIsPassable[between[i].first->mKind]))) {
            cost *= 2;
            break;
        }
    }
    if (cost <= 1)
        cost = 1;
    return cost;
}

EEAIGPGModifierComputerPlayerWallPlanner::EEAIGPGModifierComputerPlayerWallPlanner(S32 player, S32 enemy)
    : EEAIGPGModiferUseInfluenceCostsBase(player, enemy)
{
}

S32 EEAIGPGModifierComputerPlayerWallPlanner::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    EEAIPathSector *fromSector = from->mSubSector->mSector;
    EEAIPathSector *toSector = to->mSector;
    S32 result;
    if (fromSector != toSector) {
        if (fromSector->mPlace.GetX() != toSector->mPlace.GetX() && fromSector->mPlace.GetY() != toSector->mPlace.GetY())
            result = 14;
        else
            result = 10;
    } else {
        result = 1;
    }
    return result;
}

bool EEAIGPGModifierComputerPlayerWallPlanner::FUN_00414780(EEAIPathSubSector *subSector, U32 player)
{
    const U2DSparseArrayPointContainer &tiles = subSector->mTiles;
    bool result = false;
    EEComplexUnit *gate = NULL;
    EEUCGate *gateClass = NULL;
    EEPlayer *own = EEWorld::DAT_00918300.GetPlayer(player);
    for (S32 i = tiles.Size() - 1; i >= 0 && !result; i--) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tiles[i]);
        if (tile != NULL) {
            for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                EEUnit *unit = (EEUnit *)at->mUnit;
                if (unit != NULL && unit->mClass->mClassType == kClassGate) {
                    gate = unit->GetComplexUnit();
                    EEUnitClass *unitClass = gate->mClass;
                    gateClass = dynamic_cast<EEUCGate *>(unitClass);
                    break;
                }
            }
            if (gate != NULL && gate->mHitPoints > 0) {
                if (!gate->GetPlayer()->IsEnemy(own)
                    && !gateClass->FUN_00414bea(gate) && !gate->mUnknown33c)
                    result = true;
                else
                    result = false;
            } else {
                result = true;
                break;
            }
        }
    }
    return result;
}

bool EEAIGPGModifierComputerPlayerWallPlanner::FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    bool result = mGoal->mPassable.mIsPassable[subSector->mKind];
    if (!result && subSector->mKind == 14)
        result = FUN_00414780(subSector, mPlayer);
    if (result && from != NULL && subSector->mBetween.size() > 0)
        result = mGoal->FUN_0041e5fa(subSector, from);
    return result;
}

EEAIGPGModifierSeaRoutePlanner::EEAIGPGModifierSeaRoutePlanner(S32 player, EECPAttackSubGroup *subGroup,
                                                               const EERouteFactors &factors)
    : EEAIGPGModiferUseInfluenceCostsBase(
          player, subGroup->mTask.mPlayer != NULL ? subGroup->mTask.mPlayer->GetPlayerNumber() : -1, factors)
{
    mSubGroup = subGroup;
}

S32 EEAIGPGModifierSeaRoutePlanner::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    std::vector<SubSectorPair> between;         // not used
    EEAIPathSector *fromSector = from->mSubSector->mSector;
    EEAIPathSector *toSector = to->mSector;
    S32 cost = ARE_STRAIGHT(fromSector, toSector) ? 10 : 14;
    U32 influence = FUN_0041404d(from, to, false);
    if (influence != 0)
        cost += URound(influence * mFactors.mInfluence);
    return cost > 1 ? cost : 1;
}

bool EEAIGPGModifierSeaRoutePlanner::FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    bool result = mGoal->mPassable.mIsPassable[subSector->mKind];
    if (!result && subSector->mKind == 14)
        result = subSector->FUN_0042e9de(mPlayer);
    if (result && from != NULL && subSector->mBetween.size() > 0)
        result = mGoal->FUN_0041e5fa(subSector, from);
    return result;
}

EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner::EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner(
    EECPAttackSubGroup *subGroup, const EERouteFactors &factors)
    : EEAIGPGModiferUseInfluenceCostsBase(subGroup->mUnknown190->GetPlayerNumber(),
                                          subGroup->mTask.mPlayer != NULL ? subGroup->mTask.mPlayer->GetPlayerNumber() : -1,
                                          factors)
{
    mSubGroup = subGroup;
}

S32 EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    std::vector<SubSectorPair> between;         // not used
    EEAIPathSector *fromSector = from->mSubSector->mSector;
    EEAIPathSector *toSector = to->mSector;
    S32 cost = ARE_STRAIGHT(fromSector, toSector) ? 10 : 14;
    U32 influence = FUN_0041404d(from, to, false);
    if (influence != 0)
        cost += URound(influence * mFactors.mInfluence);
    return cost > 1 ? cost : 1;
}

EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner::EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner(
    EECPAttackSubGroup *subGroup, const EERouteFactors &factors)
    : EEAIGPGModiferUseInfluenceCostsBase(subGroup->mUnknown190->GetPlayerNumber(),
                                          subGroup->mTask.mPlayer != NULL ? subGroup->mTask.mPlayer->GetPlayerNumber() : -1,
                                          factors)
{
    mSubGroup = subGroup;
}

S32 EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    EEAIPathSector *fromSector = from->mSubSector->mSector;
    EEAIPathSector *toSector = to->mSector;
    S32 cost = ARE_STRAIGHT(fromSector, toSector) ? 10 : 14;
    U32 influence = FUN_0041404d(from, to, false);
    if (influence != 0)
        cost += URound(influence * mFactors.mInfluence);
    if (cost <= 1)
        cost = 1;
    return cost;
}

S32 EEAIGPGModifierStormRoutePlannerRain::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    S32 cost;

    if (from->mSubSector->mSector != to->mSector)
        cost = ARE_STRAIGHT(from->mSubSector->mSector, to->mSector) ? 10 : 14;
    else
        cost = 1;
    switch ((S32)to->mKind) {
    case kPathAreaDeepWater:
        cost += 20;
        break;
    case kPathAreaCliff:
        cost += 20;
        break;
    case kPathAreaShallow:
        cost += 20;
        break;
    case kPathAreaOutside:
        cost += 500;
        break;
    case kPathAreaShallowNegative:
    case kPathAreaShallowPositive:
    case kPathAreaDeepNegative:
    case kPathAreaDeepPositive:
        cost = 1;
        break;
    default:
        cost += 100;
    }
    return cost;
}

S32 EEAIGPGModifierStormRoutePlannerSnow::FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    S32 cost;

    if (from->mSubSector->mSector != to->mSector)
        cost = ARE_STRAIGHT(from->mSubSector->mSector, to->mSector) ? 10 : 14;
    else
        cost = 1;
    switch ((S32)to->mKind) {
    case kPathAreaCliff:
        cost = 1;
        break;
    case kPathAreaLand:
        cost += 2;
        if (DAT_00917bc8.FUN_00425d38(to->mCenter) != NULL)
            cost = 1;
        break;
    case kPathAreaForest:
    case kPathAreaShallow:
        cost += 20;
        break;
    case kPathAreaOutside:
        cost += 500;
        break;
    case kPathAreaWall:
    case kPathAreaGate:
        cost += 5;
        if (DAT_00917bc8.FUN_00425d38(to->mCenter) != NULL)
            cost = 1;
        break;
    default:
        cost += 100;
    }
    return cost;
}
