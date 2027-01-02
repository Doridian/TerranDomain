#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIContinentManager.h"

#include "ChokePoints.h"
#include "EEAIAStarContinentGoal.h"
#include "EEAIAStarHillGoal.h"
#include "EEAIAStarMachine.h"
#include "EEAIAStarPathAreaGoal.h"
#include "EEAIAStarPathSectorGoal.h"
#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EEAIFOContinentScreenBase.h"
#include "EEPathManager.h"
#include "EESMArea.h"
#include "UnitFunctions.h"
#include "EEScenarioManager.h"
#include "RTSTile.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"
#include "../common/Fixes.h"

#include <algorithm>


// the searches that find the areas (our names)
typedef EEAIAStarMachine<EEAIAStarHillStorage, EEAIAStarHillGoal, EEMap> HillMachine;
typedef EEAIAStarMachine<EEAIAStarPathAreaStorage, EEAIAStarPathAreaGoal, EEMap> PathAreaMachine;

template class EEAIAStarMachine<EEAIAStarContinentStorage, EEAIAStarContinentGoal, EEMap>;
template class EEAIAStarMachine<EEAIAStarHillStorage, EEAIAStarHillGoal, EEMap>;
template class EEAIAStarMachine<EEAIAStarPathAreaStorage, EEAIAStarPathAreaGoal, EEMap>;
template class EEAIAStarMachine<EEAIAStarPathSectorStorage, EEAIAStarPathSectorGoal, EEMap>;

void FUN_005248d4()
{
}

// Deletes all of a list, and says how many there were. (The name is ours.)
template <class T>
S32 DeleteAll(std::vector<T> &list)
{
    S32 count = 0;
    for (typename std::vector<T>::iterator at = list.begin(); at != list.end(); ++at) {
        delete *at;
        count++;
    }
    list.clear();
    return count;
}

EEAIContinent *EEAIContinentManager::FUN_0041c537(U32 x, U32 y) const
{
    U16 number = FUN_00412f4c(x, y);
    EEAIContinent *result;
    if (number != 0) {
        result = mContinents[number];
    } else
        result = NULL;
    return result;
}

U16 EEAIContinentManager::FUN_0041e111(EEUnit *unit) const
{
    return IsOnMap(unit->mTileX, unit->mTileY) ? FUN_00412f4c(unit->mTileX, unit->mTileY) : (U16)0;
}

U16 EEAIContinentManager::FUN_0044650d(EEUnit *unit) const
{
    return IsOnMap(unit->mTileX, unit->mTileY) ? FUN_0042c557(unit->mTileX, unit->mTileY) : (U16)0;
}

U16 EEAIContinentManager::FUN_00412f4c(U32 x, U32 y) const
{
    if (IsOnMap(x, y))
        return mTileContinents == NULL ? FUN_00425c31(x, y) : mTileContinents[x * mWidth + y];
    return 0;
}

EEAIContinentManager::EEAIContinentManager()
    : mUnknownf0(NULL),
      mTileContinents(NULL),
      mTileSubSectors(NULL),
      mUnknownfc(NULL),
      mState(0),
      mLastID(0),
      mUnknown108(0),
      mNextAreaID(0),
      mLastSubSectorID(0),
      mUnknown110(0),
      mUnknown114(0),
      mUnknown118(0),
      mWaterTileCount(0),
      mLandTileCount(0),
      mContinentCount(0),
      mWidth(0),
      mHeight(0),
      mUnknown130(false)
{
}

EEAIContinentManager::~EEAIContinentManager()
{
    FUN_00422af4();
}

void EEAIContinentManager::FUN_00422d7b(EEAIChokePoint *chokePoint)
{
    mChokePoints[chokePoint->mNumber] = chokePoint;
    const std::vector<EEAIContinent *> &continents = mContinents;
    EEAIContinent *continent = continents[chokePoint->mContinent];
    if (continent != NULL)
        continent->FUN_0042c31b(chokePoint->mNumber);
    FUN_0042c464(chokePoint);
}

void EEAIContinentManager::FUN_00422f63(EEAIRectangleArea *area)
{
    EEAIRectangleArea *rectangle = dynamic_cast<EEAIRectangleArea *>(area);
    mRectangleAreas[rectangle->mNumber] = rectangle;
    rectangle->FUN_0042ee4c();
    FUN_0042c464(area);
}

void EEAIContinentManager::FUN_0042559f(std::vector<U16> &continents, U16 continent) const
{
    continents.clear();
    if (continent < mContinentCount)
        for (S32 i = mContinentCount - 1; i >= 0; i--)
            if (mUnknownfc[continent * mContinentCount + (U16)i] && i != 0 && i != continent)
                continents.push_back((U16)i);
}

void EEAIContinentManager::FUN_00425541(std::vector<U16> &continents, U16 continent) const
{
    continents.clear();
    if (continent < mContinentCount)
        for (S32 i = mContinentCount - 1; i >= 0; i--)
            if (mUnknownfc[continent * mContinentCount + (U16)i] && i != 0)
                continents.push_back((U16)i);
}

bool EEAIContinentManager::FUN_00425601(const std::vector<U2DPoint<S32> > &tiles) const
{
    bool result = false;
    std::vector<U2DPoint<S32> >::const_iterator at;
    for (at = tiles.begin(); !result && at != tiles.end(); ++at)
        result = std::binary_search(mUnknown1c.begin(), mUnknown1c.end(), *at);
    return result;
}

S32 EEAIContinentManager::FUN_00425632(U32 x, U32 y) const
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    return tile != NULL ? tile->mUnknown14 : 0;
}

bool EEAIContinentManager::FUN_0042566f(const std::vector<U2DPoint<S32> > &tiles) const
{
    U16 first = 0;
    bool result = true;
    if (tiles.size() > 0) {
        std::vector<U2DPoint<S32> >::const_iterator at;
        for (at = tiles.begin(); result && at != tiles.end(); ++at) {
            U16 area = FUN_00425f9f(*at, 1);
            if (first == 0)
                first = area;
            result = area == first;
        }
    }
    return result;
}

bool EEAIContinentManager::FUN_004256be(EEComplexUnit *unit, S32 x, S32 y) const
{
    bool result = false;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    if (IsOnMap(unit->GetTileX(), unit->GetTileY()) && IsOnMap(x, y)) {
        result = FUN_0042c49a(unit) == GetContinentAt(x, y);
#ifdef PORT
        if (complexUnit != NULL && (complexUnit->GetClass()->mTerrain & kUnitInAir) != 0 && mHasSpace
            && !complexUnit->GetClass()->mCanEnter[kTerrainSpace]) {
            U16 home = FindPlanetOf(complexUnit);
            return home != 0 && home == GetPlanetAt(x, y);
        }
        if (!result && complexUnit != NULL && complexUnit->GetClass()->mClassType == kClassSpaceFighter)
            return true;
        if (!result && complexUnit != NULL && (complexUnit->GetClass()->mTerrain & kUnitInSpace) != 0)
            return FUN_00425f9f(unit->GetTilePoint(), kFindSpaceAreas) != 0
                && FUN_00425f9f(unit->GetTilePoint(), kFindSpaceAreas) == FUN_00425f9f(U2DPoint<S32>(x, y), kFindSpaceAreas);
#endif
        if (!result && complexUnit != NULL) {
            unsigned char terrain = complexUnit->GetClass()->mTerrain;
            if ((terrain & kUnitOnWater) != 0) {
                U16 area;
                if (unit->GetComplexUnit() != NULL)
                    area = unit->GetComplexUnit()->FUN_005ecb38();
                else
                    area = FUN_00425f9f(unit->GetTilePoint(), 1);
                if (area == 0)
                    result = false;
                else if (area == FUN_00425f9f(U2DPoint<S32>(x, y), 1))
                    result = true;
                else
                    result = false;
            } else if ((terrain & kUnitInAir) != 0)
                result = true;
        }
    }
    return result;
}

EEAIChokePoint *EEAIContinentManager::FUN_004257c2(const U2DPoint<S32> &tile) const
{
    const EEAIContinent *continent = FUN_0042c4c2(tile);
    EEAIChokePoint *result = NULL;
    if (continent != NULL && continent->mKind == kContinentLand)
        for (S32 i = continent->mChokePoints.size() - 1; i >= 0; i--) {
            EEAIChokePoint *const &at = mChokePoints[continent->mChokePoints[i]];
            result = at;
            if (at != NULL && result->FUN_0040dd2e(tile))
                break;
            result = NULL;
        }
    return result;
}

EEAIChokePoint *EEAIContinentManager::FUN_0040dd52(EEComplexUnit *unit) const
{
    return FUN_004257c2(unit->GetTilePoint());
}

void EEAIContinentManager::FUN_00425834(std::vector<EEAIChokePoint *> &chokePoints, U16 number, bool isCleared) const
{
    const EEAIContinent *continent = FUN_0042c48a(number);
    if (isCleared)
        chokePoints.clear();
    if (continent != NULL) {
        for (S32 i = continent->mChokePoints.size() - 1; i >= 0; i--) {
            EEAIChokePoint *chokePoint = mChokePoints[continent->mChokePoints[i]];
            if (chokePoint != NULL)
                chokePoints.push_back(chokePoint);
        }
    } else if (number == 0) {
        for (S32 j = mChokePoints.size() - 1; j >= 0; j--) {
            EEAIChokePoint *const &at = mChokePoints[j];
            if (at != NULL)
                chokePoints.push_back(at);
        }
    }
}

U2DPoint<S32> EEAIContinentManager::FUN_004258f9(const U2DPoint<S32> &tile) const
{
    std::vector<U16> continents;
    U2DPoint<S32> at;
    EEAIContinent *continent = IsOnMap(tile.GetX(), tile.GetY()) ? FUN_0041c537(tile.GetX(), tile.GetY()) : NULL;
    U2DPoint<S32> result = tile;
    S32 nearest = 0;
    if (continent != NULL && continent->mKind != kContinentLand) {
        FUN_0042559f(continents, continent->mNumber);
        for (S32 i = continents.size() - 1; i >= 0; i--) {
            continent = DAT_00917bc8.FUN_0042c48a(continents[i]);
            if (continent != NULL && continent->mKind == kContinentLand) {
                at = continent->FUN_00411423(tile);
                if (nearest == 0 || at.DistanceToSquared(tile) < nearest) {
                    result = at;
                    nearest = at.DistanceToSquared(tile);
                }
            }
        }
    }
    return result;
}

void EEAIContinentManager::FUN_00425be4(U16 number, U2DPoint<S32> &center) const
{
    const EEAIContinent *continent = mContinents[number];
    center.SetXY(0, 0);
    if (continent != NULL)
        center = continent->mHull.GetCenter();
}

void EEAIContinentManager::FUN_00425c0e(U16 number, std::vector<U2DPoint<S32> > &tiles) const
{
    EEAIContinent *continent = mContinents[number];
    if (continent != NULL)
        continent->mTiles.BuildPointList(tiles, 1);
}

U16 EEAIContinentManager::FUN_00425c31(U32 x, U32 y) const
{
    EEAIContinent *continent = FUN_00425c50(x, y);
    return continent != NULL ? continent->mNumber : (U16)0;
}

EEAIContinent *EEAIContinentManager::FUN_00425c50(U32 x, U32 y) const
{
    U2DPoint<S32> tile(x, y);
    EEAIContinent *result = NULL;
    EEAIPathSector *sector = FUN_00425fd4(U2DPoint<S32>(x, y));
    if (sector != NULL)
        for (S32 i = sector->mContinents.size() - 1; i >= 0; i--)
            if (sector->mContinents[i] != NULL && sector->mContinents[i]->FUN_0040dd2e(tile)) {
                result = sector->mContinents[i];
                break;
            }
    return result;
}

EEAIForest *EEAIContinentManager::FUN_00425cc3(const U2DPoint<S32> &tile) const
{
    const EEAIContinent *continent = FUN_0041c537(tile.GetX(), tile.GetY());
    EEAIForest *result = NULL;
    if (continent != NULL)
        for (S32 i = continent->mForests.size() - 1; i >= 0; i--) {
            EEAIForest *const &at = mForests[continent->mForests[i]];
            result = at;
            if (at != NULL && result->FUN_0040dd2e(tile))
                break;
            result = NULL;
        }
    return result;
}

EEAIHill *EEAIContinentManager::FUN_00425d38(const U2DPoint<S32> &tile) const
{
    const EEAIContinent *continent = FUN_0041c537(tile.GetX(), tile.GetY());
    EEAIHill *result = NULL;
    if (continent != NULL)
        for (S32 i = continent->mHills.size() - 1; i >= 0; i--) {
            EEAIHill *const &at = mHills[continent->mHills[i]];
            result = at;
            if (at != NULL && result->FUN_0040dd2e(tile))
                break;
            result = NULL;
        }
    return result;
}

U16 EEAIContinentManager::FUN_00425db0(unsigned char kind)
{
    U16 result = 0;
    S32 largest = -1;
    SPEND(4, mContinents.size());
    for (S32 i = mContinents.size() - 1; i >= 0; i--)
        if (mContinents[i] != NULL) {
            if (largest != -1) {
                if ((kind == 0 || mContinents[i]->mKind == kind)
                    && mContinents[i]->mTiles.Size() > mContinents[largest]->mTiles.Size())
                    largest = i;
            } else if (kind == 0 || mContinents[i]->mKind == kind)
                largest = i;
        }
    if (largest != -1)
        result = mContinents[largest]->mNumber;
    return result;
}

U16 EEAIContinentManager::FUN_00425e8d()
{
    U16 result;
    if (mFreeSubSectorIDs.size() != 0) {
        result = mFreeSubSectorIDs.back();
        mFreeSubSectorIDs.pop_back();
    } else
        result = ++mLastSubSectorID;
    return result;
}

U16 EEAIContinentManager::FUN_00425ece()
{
    U16 result;
    if (mFreeAreaIDs.size() != 0) {
        result = mFreeAreaIDs.back();
        mFreeAreaIDs.pop_back();
    } else
        result = mNextAreaID++;
    return result;
}

EEAIPathArea *EEAIContinentManager::FUN_00425f16(const U2DPoint<S32> &tile) const
{
    EEAIPathArea *result = NULL;
    if (EEWorld::DAT_00918300.GetMap() != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile) != NULL) {
        EEAIPathSubSector *subSector = GetSubSectorAt(tile);
        if (subSector != NULL && !subSector->mUnknown5c) {
            result = mAreas[subSector->mArea];
        }
        if (result == NULL) {
            if (mState != 2) {
                EEAIPathSector *sector = FUN_00425fd4(tile);
                if (sector != NULL)
                    result = sector->FUN_0042e63f(tile);
            } else {
                EEAIContinent *continent = FUN_0041c537(tile.GetX(), tile.GetY());
                result = continent->FUN_0042186b(tile);
            }
        }
    }
    return result;
}

U16 EEAIContinentManager::FUN_00425f9f(const U2DPoint<S32> &tile, S32 which) const
{
    U16 result = 0;
    EEAIPathArea *area = FUN_00425f16(tile);
    if (area != NULL) {
        if (which == 1)
            result = area->mShipArea;
        else if (which == 2)
            result = area->mLandArea;
#ifdef PORT
        else if (which == kFindSpaceAreas && area->mKind == kPathAreaSpace)
            result = area->mContinent;          // nothing divides space, so the continent is enough
#endif
    }
    return result;
}

EEAIPathSector *EEAIContinentManager::FUN_00425fd4(const U2DPoint<S32> &tile) const
{
    EEAIPathSector *result = NULL;
    U2DPoint<S32> place(tile.GetX() / mSectorRegions.mSize, tile.GetY() / mSectorRegions.mSize);
    if (IsOnMap(tile.GetX(), tile.GetY())) {
        result = mSectors[mSectorRegions.mCountX * place.GetX() + place.GetY() + 1];
    }
    return result;
}

EEAIPathSubSector *EEAIContinentManager::FUN_0042602d(U32 x, U32 y) const
{
    U2DPoint<S32> tile(x, y);
    EEAIPathSubSector *result = NULL;
    std::map<U16, EEAIPathSubSector *>::iterator at;
    EEAIPathSector *sector = FUN_00425fd4(U2DPoint<S32>(x, y));
    if (sector != NULL)
        for (at = sector->mSubSectors.begin(); at != sector->mSubSectors.end(); ++at) {
            if ((*at).second->Contains(tile)) {
                result = (*at).second;
                break;
            }
        }
    return result;
}

U16 EEAIContinentManager::FUN_0042609f(U32 x, U32 y) const
{
    EEAIPathSubSector *subSector = FUN_0042602d(x, y);
    return subSector != NULL ? subSector->mID : (U16)0;
}

EEAIArea *EEAIContinentManager::FUN_004260bb(U32 type, URandom &random, U16 continent) const
{
    EEAIArea *result = NULL;
    std::map<U32, EEAIArea *>::iterator at;
    std::vector<EEAIArea *> areas;
    for (at = mAreasByID.begin(); at != mAreasByID.end(); ++at) {
        EEAIArea *area = (*at).second;
        if (area != NULL && area->mType == type
            && (continent == 0
                || DAT_00917bc8.FUN_00412f4c(area->mHull.GetCenter().GetX(), area->mHull.GetCenter().GetY()) == continent))
            areas.push_back((*at).second);
    }
    if (areas.size() > 0)
        result = areas[FUN_0063323f(0, areas.size() - 1, random)];
    return result;
}

EEAIArea *EEAIContinentManager::FUN_00426168(unsigned char kind, URandom &random)
{
    std::vector<EEAIArea *> continents;
    EEAIArea *result = NULL;
    for (S32 i = mContinents.size() - 1; i >= 0; i--)
        if (mContinents[i] != NULL
            && (kind == 0 && mContinents[i]->mKind != kContinentOutside || mContinents[i]->mKind == kind)) {
            EEAIArea *continent = mContinents[i];
            continents.push_back(continent);
        }
    if (continents.size() > 0)
        result = continents[FUN_0063323f(0, continents.size() - 1, random)];
    return result;
}

EEAIRectangleArea *EEAIContinentManager::FUN_00426254(const U2DPoint<S32> &tile) const
{
    EEAIRectangleArea *result = NULL;
    for (S32 i = mRectangleAreas.size() - 1; i >= 0; i--)
        if (mRectangleAreas[i] != NULL && mRectangleAreas[i]->FUN_0040dd2e(tile)) {
            result = mRectangleAreas[i];
            break;
        }
    return result;
}

U16 EEAIContinentManager::FUN_004262b5(EEUnit *unit) const
{
    U16 result = 0;
    if (unit != NULL) {
        S32 y = unit->mTileY;
        S32 x = unit->mTileX;
        if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL)
            result = FUN_00412f4c(x, y);
    }
    return result;
}

bool EEAIContinentManager::FUN_004262ff(S32 x, S32 y, std::vector<U2DPoint<S32> > &tiles, U16 continent) const
{
    std::vector<U2DPoint<S32> > around;
    U16 own = FUN_00412f4c(x, y);
    bool result = false;
    tiles.clear();
    if (own != continent) {
        if (IsConnected(own, continent)) {
        FUN_00633338(x, y, 1, around);
        for (S32 i = around.size() - 1; i >= 0; i--)
            if (around[i].GetX() >= 0 && around[i].GetY() >= 0 && IsOnMap(around[i].GetX(), around[i].GetY())
                && FUN_00412f4c(around[i].GetX(), around[i].GetY()) == continent)
                tiles.push_back(around[i]);
        result = tiles.size() != 0;
        }
    } else
        result = true;
    return result;
}

bool EEAIContinentManager::FUN_004264bc(S32 x, S32 y, U16 continent) const
{
    std::vector<U2DPoint<S32> > tiles;
    return FUN_004262ff(x, y, tiles, continent);
}

bool EEAIContinentManager::FUN_004264fc(U16 number, unsigned char kind) const
{
    std::vector<U16> continents;
    bool result = true;
    FUN_0042559f(continents, number);
    for (S32 i = continents.size() - 1; i >= 0; i--) {
        const EEAIContinent *continent = mContinents[continents[i]];
        if (continent != NULL && continent->mKind != kind) {
            result = false;
            break;
        }
    }
    return result;
}

void EEAIContinentManager::FUN_0042c464(EEAIArea *area)
{
    mAreasByID.insert(std::pair<U32, EEAIArea *>(area->mID, area));
}

EEAIContinent *EEAIContinentManager::FUN_0042c48a(U16 number) const
{
    return mContinents[number];
}

EEAIContinent *EEAIContinentManager::FUN_0042c4c2(const U2DPoint<S32> &tile) const
{
    return FUN_0041c537(tile.GetX(), tile.GetY());
}

EEAIContinent *EEAIContinentManager::FUN_0042c49a(EEUnit *unit) const
{
    return IsOnMap(unit->mTileX, unit->mTileY) ? FUN_0041c537(unit->mTileX, unit->mTileY) : NULL;
}

EEAIForest *EEAIContinentManager::FUN_0042c4d5(EEUnit *unit) const
{
    return FUN_00425cc3(unit->GetTilePoint());
}

bool EEAIContinentManager::FUN_0042c4f6(S32 x, S32 y) const
{
    return std::binary_search(mUnknown1c.begin(), mUnknown1c.end(), U2DPoint<S32>(x, y));
}

EEAIPathSector *EEAIContinentManager::FUN_0042c51f(U16 number) const
{
    return mSectors[number];
}

EEAIPathSubSector *EEAIContinentManager::FUN_0042c52f(U32 x, U32 y) const
{
    U16 id = FUN_0042c557(x, y);
    EEAIPathSubSector *result;
    if (id != 0) {
        result = mSubSectors[id];
    } else
        result = NULL;
    return result;
}

U16 EEAIContinentManager::FUN_0042c557(U32 x, U32 y) const
{
    if (IsOnMap(x, y))
        return mTileSubSectors != NULL ? mTileSubSectors[x * mWidth + y] : FUN_0042609f(x, y);
    return 0;
}

void EEAIContinentManager::FUN_0042c59a(EEAIPathSector *sector)
{
    mSectors[sector->mNumber] = sector;
}

S32 EEAIContinentManager::FUN_00422934(const U2DPoint<S32> &tile)
{
    RTSTile *mapTile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile);
    S32 result = 0;
    if (mapTile != NULL) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
        if (continent->mKind == kContinentLand) {
            if (mapTile->mTerrainType == kTerrainShallowWater) {
                S32 shore = DAT_00917bc8.FUN_00425632(tile.GetX(), tile.GetY());
                if (shore < 0)
                    result = kPathAreaShallowNegative;
                else
                    result = shore > 0 ? kPathAreaShallowPositive : kPathAreaShallow;
            } else
                result = kPathAreaLand;
            if (FUN_0042ca21(mapTile) != 0) {
                for (RTSTUnitList *at = mapTile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if (unit->mClass->mField_198 == 3 && unit->mResourceAmount > 0) {
                        result = kPathAreaForest;
                        break;
                    }
                }
            } else {
                for (RTSTUnitList *at = mapTile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                        && unit->mHitPoints > 0 && (unit->mClass->mField_198 != 3 || unit->mResourceAmount > 0)) {
                        result = kPathAreaBuilding;
                        if (unit->mClass->mClassType == kClassGate)
                            result = kPathAreaGate;
                        else if (unit->mClass->mIsInSet9)
                            result = kPathAreaWall;
                        break;
                    }
                }
            }
        } else if (continent->mKind == kContinentWater) {
            S32 shore = DAT_00917bc8.FUN_00425632(tile.GetX(), tile.GetY());
            if (shore < 0)
                result = kPathAreaDeepNegative;
            else
                result = shore > 0 ? kPathAreaDeepPositive : kPathAreaDeepWater;
        } else if (continent->mKind == kContinentOutside)
            result = kPathAreaOutside;
        else if (continent->mKind == kContinentCliff)
            result = kPathAreaCliff;
#ifdef PORT
        else if (continent->mKind == kContinentSpace)
            result = kPathAreaSpace;
#endif
    }
    return result;
}

S32 EEAIContinentManager::FUN_00422a8b(const U2DPoint<S32> &tile)
{
    RTSTile *mapTile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile);
    S32 result = -1;
    if (mapTile != NULL) {
        for (RTSTUnitList *at = mapTile->mFirstUnit; at != NULL; at = at->mNext) {
            EEUnit *unit = (EEUnit *)at->mUnit;
            if ((unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate) && !unit->FUN_005f3487()
                && unit->mHitPoints > 0 && (unit->mClass->mField_198 != 3 || unit->mResourceAmount > 0)) {
                result = unit->mUnitID;
                break;
            }
        }
    }
    return result;
}

void EEAIContinentManager::FUN_00422af4()
{
    DAT_00917bc8.FUN_004230c6();
    delete[] DAT_00917bc8.mUnknownfc;
    delete[] DAT_00917bc8.mTileContinents;
    delete[] DAT_00917bc8.mUnknownf0;
    delete[] DAT_00917bc8.mTileSubSectors;
    DAT_00917bc8.mUnknownfc = NULL;
    DAT_00917bc8.mTileContinents = NULL;
    DAT_00917bc8.mUnknownf0 = NULL;
    DAT_00917bc8.mTileSubSectors = NULL;
    FUN_005248d4();
    EEAIAStarStorage::FUN_0041f759();
}

void EEAIContinentManager::FUN_00422db6(std::vector<U2DPoint<S32> > &tiles)
{
    std::sort(tiles.begin(), tiles.end());
    std::vector<U2DPoint<S32> >::iterator end = std::unique(tiles.begin(), tiles.end());
    if (end != tiles.end())
        tiles.erase(end, tiles.end());
    for (S32 i = tiles.size() - 1; i >= 0; i--) {
        EEAIPathSector *sector = FUN_00425fd4(tiles[i]);
        if (sector != NULL) {
            std::map<U16, std::vector<U2DPoint<S32> > >::iterator at = mChangedTiles.find(sector->mNumber);
            if (at != mChangedTiles.end()) {
                (*at).second.push_back(tiles[i]);
            } else {
                std::pair<std::map<U16, std::vector<U2DPoint<S32> > >::iterator, bool> made =
                    mChangedTiles.insert(std::make_pair(sector->mNumber, std::vector<U2DPoint<S32> >()));
                if (made.second == true) {
                    (*made.first).second.push_back(*(tiles.begin() + i));
                }
            }
        }
    }
}

bool EEAIContinentManager::FUN_00422fa3(const U2DPoint<S32> &tile, U2DPoint<S32> waterTile, std::vector<U2DPoint<S32> > &shores)
{
    bool result = false;
    if (DAT_00917bc8.IsOnMap(tile.GetX(), tile.GetY())) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
        result = true;
        if (continent != NULL && continent->mKind == kContinentLand) {
            result = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile)->mTerrainType == kTerrainShallowWater;
            if (!result) {
                shores.push_back(tile);
                continent->mShore.push_back(tile);
                continent->mShore.push_back(waterTile);
            }
        }
    }
    return result;
}

void EEAIContinentManager::FUN_0042301d(EEMap *map, EEAIPathArea **&areas)
{
    S32 width = map->GetSize();
    S32 height = map->GetSize();
    for (S32 x = width - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            if (IsOnMap(x, y) && map->GetTile(x, y) != NULL)
                areas[x * height + y] = FUN_00425f16(U2DPoint<S32>(x, y));
            else
                areas[x * height + y] = NULL;
        }
    }
}

void EEAIContinentManager::FUN_004230c6()
{
    mChangedTiles.clear();
    FUN_00423175();
    FUN_004231a4();
    FUN_004231af();
    FUN_00423187();
    FUN_004231f5();
    FUN_004231bd();
    FUN_004231c8();
    mSubSectors.clear();
    mAreasByID.clear();
    mLastID = 0;
    mUnknown108 = 0;
    mNextAreaID = 0;
    mLastSubSectorID = 0;
    mUnknown110 = 0;
    mUnknown114 = 0;
    mUnknown118 = 0;
    mContinentCount = 0;
    mWidth = 0;
    mHeight = 0;
    mState = 0;
    mUnknown1c.clear();
    mUnknown2c.clear();
    mFreeAreaIDs.clear();
}

void EEAIContinentManager::FUN_00423175()
{
    DeleteAll(mChokePoints);
    FUN_005248d4();
}

void EEAIContinentManager::FUN_00423187()
{
    DeleteAll(mContinents);
    mLandTileCount = 0;
    mWaterTileCount = 0;
#ifdef PORT
    mSpaceTileCount = 0;
#endif
}

void EEAIContinentManager::FUN_004231a4()
{
    DeleteAll(mForests);
}

void EEAIContinentManager::FUN_004231af()
{
    DeleteAll(mHills);
}

void EEAIContinentManager::FUN_004231bd()
{
    DeleteAll(mAreas);
}

void EEAIContinentManager::FUN_004231c8()
{
    DeleteAll(mSectors);
    mLastSubSectorID = 0;
    mFreeSubSectorIDs.clear();
    mSectorRegions.FUN_0042e476();
}

void EEAIContinentManager::FUN_004231f5()
{
    DeleteAll(mRectangleAreas);
}

S32 EEAIContinentManager::FUN_00423203(U32 x, U32 y)
{
    S32 result = 0;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    if (tile != NULL)
        for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext)
            if (((EEUnit *)at->mUnit)->mClass->mField_198 == 3)
                result += 10;
    return result;
}

void EEAIContinentManager::FUN_00423255(std::vector<EEAIPathSubSector *> *&subSectors, EEAIPathSubSector *subSector,
                                        const U16 &other, bool isDiagonal, const SubSectorPair &between)
{
    EEAIPathSubSector *neighbour = (*subSectors)[other];
    if (neighbour != NULL) {
        if (!isDiagonal) {
            if (subSector->FUN_0042c2f9(other)) {
                subSector->FUN_0042ec48(other);
                neighbour->FUN_0042ec48(subSector->mID);
            }
        } else {
            if (!subSector->FUN_0041e7c3(neighbour))
                subSector->AddBetween(other, between);
            if (!neighbour->FUN_0041e7c3(subSector))
                neighbour->AddBetween(subSector->mID, between);
        }
        if (!subSector->FUN_0041e7c3(neighbour))
            subSector->AddNeighbour(neighbour);
        if (!neighbour->FUN_0041e7c3(subSector))
            neighbour->AddNeighbour(subSector);
    }
}

void EEAIContinentManager::FUN_004233b7()
{
    delete[] mUnknownf0;
    mUnknownf0 = new S32[mWidth * mHeight];
    memset(mUnknownf0, 0, mWidth * mHeight * sizeof(S32));
}

void EEAIContinentManager::FUN_00423407()
{
    mUnknown110 = 0;
}

void EEAIContinentManager::FUN_0042340f(EEMap *map)
{
    S32 size = map->mPlayableHeight;
    S32 distance = 7;
    if (size <= 42)
        distance = 4;
    else if (size <= 58)
        distance = 5;
    else if (size <= 75)
        distance = 6;
    else if (size <= 105)
        distance = 6;
    FUN_00420711(map, distance);
    FUN_00427dff();
}

void EEAIContinentManager::FUN_00423452(EEMap *map)
{
    ContinentMachine machine(6, map);
    std::map<U16, EEAIContinent *>::iterator at;
    machine.SetSize(map->GetSize(), map->GetSize());
    for (S32 x = map->GetSize() - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            if (machine.GetTile(x, y).mNumber == 0) {
                RTSTile *tile = map->FUN_004039ac(x, y);
                if (tile != NULL) {
                    machine.SetNoCorners(tile->mTerrainType != kTerrainCliff && !map->IsOnEdge(x, y));
                    machine.GetGoal().mStart.SetXY(x, y);
                    machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                    machine.FUN_004a4fe1();
                    machine.GetGoal().FUN_00419a35();
                    machine.GetGoal().FUN_00419ae0();
                }
            }
        }
    }
    FUN_00423187();
    mContinents.resize(machine.GetGoal().mNumber, NULL);
    EEAIAStarContinentGoal &goal = machine.GetGoal();
    for (at = goal.mContinents.begin(); at != goal.mContinents.end(); ++at) {
        EEAIContinent *continent = (*at).second;
#ifdef PORT
        if (continent->mKind == kContinentSpace)
            mSpaceTileCount += continent->mTiles.Size();
        else
#endif
        if (continent->mKind != kContinentWater)
            mLandTileCount += continent->mTiles.Size();
        else
            mWaterTileCount += continent->mTiles.Size();
        continent->mID = GetNextID();
        FUN_0042c464(continent);
        mContinents[(*at).first] = continent;
    }
    FUN_004235f0(machine, map);
}

#ifdef PORT
// A planet is all that touches without space between: each continent gets the lowest number of those on its planet
void EEAIContinentManager::FindPlanets()
{
    mHasSpace = false;
    for (U32 i = 1; i < mContinents.size(); i++)
        mHasSpace = mHasSpace || (mContinents[i] != NULL && mContinents[i]->mKind == kContinentSpace);
    mPlanets.clear();
    mOverCliffs.clear();
    if (mHasSpace)
        FindJoined(true, mPlanets);
    if (IsConquest())
        FindJoined(false, mOverCliffs);
}

void EEAIContinentManager::FindJoined(bool isOverWater, std::vector<U16> &groups) const
{
    std::vector<bool> isPart(mContinentCount);

    groups.assign(mContinentCount, 0);
    for (S32 i = 1; i < mContinentCount; i++)
        isPart[i] = mContinents[i] != NULL
                    && (mContinents[i]->mKind == kContinentLand || mContinents[i]->mKind == kContinentCliff
                        || isOverWater && mContinents[i]->mKind == kContinentWater);
    for (S32 i = 1; i < mContinentCount; i++) {
        if (groups[i] != 0 || !isPart[i])
            continue;
        std::vector<U16> left(1, (U16)i);
        groups[i] = (U16)i;
        while (!left.empty()) {
            U16 from = left.back();
            left.pop_back();
            for (S32 j = 1; j < mContinentCount; j++) {
                if (groups[j] == 0 && isPart[j] && IsConnected(from, (U16)j)) {
                    groups[j] = (U16)i;
                    left.push_back((U16)j);
                }
            }
        }
    }
}

bool EEAIContinentManager::AreJoined(U16 continent, U16 other, EEPlayer *player) const
{
    if (continent == other)
        return true;
    return IsConquest() && player != NULL && continent < mOverCliffs.size() && other < mOverCliffs.size()
           && mOverCliffs[continent] != 0 && mOverCliffs[continent] == mOverCliffs[other]
           && player->GetUpgrade(kCitizen)->CanEnter(kTerrainCliff);
}

U16 EEAIContinentManager::GetPlanetAt(S32 x, S32 y) const
{
    if (!IsOnMap(x, y))
        return 0;
    U16 continent = FUN_00412f4c(x, y);
    return continent < mPlanets.size() ? mPlanets[continent] : 0;
}

// That of its airport, or else the nearest to it
U16 EEAIContinentManager::FindPlanetOf(EEUnit *unit) const
{
    const S32 kFarthest = 6;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    EEComplexUnit *airport = complexUnit != NULL ? complexUnit->mUnknown1d4 : NULL;
    if (airport != NULL && !airport->mClass->mCanEnter[kTerrainSpace]) {
        U16 home = GetPlanetAt(airport->mTileX, airport->mTileY);
        if (home != 0)
            return home;
    }
    U16 planet = GetPlanetAt(unit->mTileX, unit->mTileY);
    for (S32 distance = 1; distance <= kFarthest && planet == 0; distance++)
        for (S32 x = -1; x <= 1 && planet == 0; x++)
            for (S32 y = -1; y <= 1 && planet == 0; y++)
                planet = GetPlanetAt(unit->mTileX + x * distance, unit->mTileY + y * distance);
    return planet;
}

void EEAIContinentManager::KeepOnPlanet(EEComplexUnit *unit, GE3DPoint &location) const
{
    const float kNearEnough = 0.5f;
    if (!mHasSpace || FUN_004256be(unit, UMFloor(location.GetX()), UMFloor(location.GetY())))
        return;
    float x = unit->GetX();
    float y = unit->GetY();
    bool isFound = FUN_004256be(unit, UMFloor(x), UMFloor(y));
    for (S32 distance = 1; distance < 10 && !isFound; distance++)
        for (S32 i = -1; i <= 1 && !isFound; i++)
            for (S32 j = -1; j <= 1 && !isFound; j++)
                if (FUN_004256be(unit, UMFloor(unit->GetX() + i * distance), UMFloor(unit->GetY() + j * distance))) {
                    isFound = true;
                    x = unit->GetX() + i * distance;
                    y = unit->GetY() + j * distance;
                }
    float toX = location.GetX();
    float toY = location.GetY();
    while (isFound && (fabsf(toX - x) >= kNearEnough || fabsf(toY - y) >= kNearEnough)) {
        float middleX = (x + toX) * 0.5f;
        float middleY = (y + toY) * 0.5f;
        if (FUN_004256be(unit, UMFloor(middleX), UMFloor(middleY))) {
            x = middleX;
            y = middleY;
        } else {
            toX = middleX;
            toY = middleY;
        }
    }
    location.SetX(x);
    location.SetY(y);
}

// Whether a unit can't shoot at a tile for the space between. Ships in space can, and what is made to
bool EEAIContinentManager::IsOnOtherPlanet(EEComplexUnit *unit, S32 x, S32 y) const
{
    EEUnitClass *unitClass = unit->mClass;
    if (!mHasSpace)
        return false;
    if (unitClass->mTerrain & kUnitInAir)
        return !FUN_004256be(unit, x, y);
    if ((unitClass->mTerrain & kUnitInSpace) || unitClass->mIndex == kSpaceTurret)
        return false;
    return GetPlanetAt(unit->mTileX, unit->mTileY) != GetPlanetAt(x, y);
}

// What is built at a planet's edge stands partly in space: it's where its planet is. aoc:005fa696
bool EEAIContinentManager::IsOnOtherPlanet(EEComplexUnit *unit, EEUnit *target) const
{
    if (!IsOnOtherPlanet(unit, target->mTileX, target->mTileY))
        return false;

    U32 index = target->mClass->mIndex;

    return (index != kSpaceDock && index != kSpaceTurret && index != kSpaceStation) || target->mComplexUnit == NULL
           || GetPlanetAt(unit->mTileX, unit->mTileY) != target->mComplexUnit->mConquest35c;
}
#endif

void EEAIContinentManager::FUN_004235f0(ContinentMachine &machine, EEMap *map)
{
    U2DPoint<S32> beside;
    EEMap *itsMap = machine.GetGoal().mMap;
    delete[] mUnknownfc;
    delete[] mTileContinents;
    mUnknown1c.clear();
    mWidth = map->GetWidth();
    mHeight = map->GetHeight();
    mTileContinents = new U16[mWidth * mHeight];
    mContinentCount = machine.GetGoal().mNumber;
    mUnknownfc = new bool[mContinentCount * mContinentCount];
    memset(mUnknownfc, 0, mContinentCount * mContinentCount);

    S32 width = machine.GetWidth();
    S32 height = machine.GetHeight();
    for (S32 x = 0; x < width; x++) {
        for (S32 y = 0; y < height; y++) {
            U16 other;
            U16 number = machine.GetTile(x, y).mNumber;
            mTileContinents[x * mWidth + y] = number;
            if (number != 0) {
                mUnknownfc[mContinentCount * number + number] = true;
                mUnknownfc[mContinentCount * number + number] = true;
                if (machine.GetTile(x, y).mKind != kContinentOutside) {
                    if (x - 1 >= 0 && y >= 0) {
                        other = machine.GetTile(x - 1, y).mNumber;
                        if (other != number && other != 0 && machine.GetTile(x - 1, y).mKind != kContinentOutside) {
                            mUnknownfc[mContinentCount * number + other] = true;
                            mUnknownfc[mContinentCount * other + number] = true;
                        }
                    }
                    if (x >= 0 && y - 1 >= 0) {
                        other = machine.GetTile(x, y - 1).mNumber;
                        if (other != number && other != 0 && machine.GetTile(x, y - 1).mKind != kContinentOutside) {
                            mUnknownfc[mContinentCount * number + other] = true;
                            mUnknownfc[mContinentCount * other + number] = true;
                        }
                    }
                    FUN_004282b8(itsMap, x, y);
                }
            }
        }
    }

#ifdef PORT
    FindPlanets();
#endif
    for (S32 i = mUnknown1c.size() - 1; i >= 0; i--) {
        EEAIContinent *continent = GetContinentOf(mUnknown1c[i]);
        if (continent != NULL) {
            continent->mShore.push_back(mUnknown1c[i]);
#ifdef PORT
            if (continent->mKind == kContinentWater || continent->mKind == kContinentSpace) {
#else
            if (continent->mKind == kContinentWater) {
#endif
                beside.SetXY(mUnknown1c[i].GetX() - 1, mUnknown1c[i].GetY());
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX() - 1, mUnknown1c[i].GetY() + 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX() - 1, mUnknown1c[i].GetY() - 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX() + 1, mUnknown1c[i].GetY());
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX() + 1, mUnknown1c[i].GetY() + 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX() + 1, mUnknown1c[i].GetY() - 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX(), mUnknown1c[i].GetY() - 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
                beside.SetXY(mUnknown1c[i].GetX(), mUnknown1c[i].GetY() + 1);
                FUN_00422fa3(beside, mUnknown1c[i], mUnknown1c);
            }
        }
    }

    std::sort(mUnknown1c.begin(), mUnknown1c.end());
    std::vector<U2DPoint<S32> >::iterator end = std::unique(mUnknown1c.begin(), mUnknown1c.end());
    if (end != mUnknown1c.end())
        mUnknown1c.erase(end, mUnknown1c.end());
    std::sort(mUnknown2c.begin(), mUnknown2c.end());
    for (S32 j = mContinents.size() - 1; j > 0; j--)
        if (mContinents[j] != NULL)
            mContinents[j]->FUN_0042217c(true);
}

void EEAIContinentManager::FUN_00423c9d(EEMap *map)
{
    HillMachine machine(10, map);
    std::map<U16, EEAIHill *>::iterator at;
    machine.SetSize(map->GetSize(), map->GetSize());
    machine.mNoCorners = false;
    for (S32 x = map->GetSize() - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            EEAIContinent *continent = FUN_0041c537(x, y);
            if (continent != NULL && continent->mKind != kContinentWater && machine.GetTile(x, y).mNumber == 0) {
                RTSTile *tile = map->FUN_004039ac(x, y);
                if (tile != NULL) {
                    S32 level = UMFloor(tile->GetHeight() / (map->GetMaximumSlope() * 0.5f) + 0.00001f);
                    if (tile->mTerrainType != kTerrainCliff && level >= 4) {
                        machine.GetGoal().mStart.SetXY(x, y);
                        machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                        machine.FUN_004a4fe1();
                        machine.GetGoal().FUN_0041ad4a();
                        machine.GetGoal().FUN_0041adf8();
                    }
                }
            }
        }
    }
    mHills.resize(machine.GetGoal().mNumber, NULL);
    EEAIAStarHillGoal &goal = machine.GetGoal();
    for (at = goal.mHills.begin(); at != goal.mHills.end(); ++at) {
        EEAIHill *hill = (*at).second;
        hill->mID = GetNextID();
        mHills[hill->mNumber] = hill;
        EEAIContinent *continent = FindContinent(hill->mContinent);
        if (continent != NULL)
            continent->FUN_0042c3aa(hill->mNumber);
        FUN_0042c464(hill);
    }
}

void EEAIContinentManager::FUN_00423e3f(EEMap *map, S32 what)
{
    PathAreaMachine machine(14, map);
    EEAIPathArea **areas = NULL;
    S32 size = map->GetSize();
    machine.SetSize(size, size);
    machine.mNoCorners = true;
    areas = new EEAIPathArea *[size * size];
    FUN_0042301d(map, areas);
    machine.GetGoal().mTileAreas = areas;
    machine.GetGoal().mWidth = size;
    for (S32 x = map->GetSize() - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            RTSTile *tile = map->FUN_004039ac(x, y);
            if (tile != NULL) {
                bool isIt;
                if (what == EEAIAStarPathAreaGoal::kFindShipAreas)
                    isIt = tile->mTerrainType == kTerrainDeepWater || tile->mTerrainType == kTerrainShallowWater;
                else
                    isIt = tile->mTerrainType != kTerrainDeepWater;
#ifdef PORT
                isIt = isIt && tile->mTerrainType != kTerrainSpace;
#endif
                if (isIt == true) {
                    EEAIPathArea *area = areas[x * size + y];
                    if (area != NULL && area->mKind != kPathAreaForest) {
                        if (what != EEAIAStarPathAreaGoal::kFindShipAreas)
                            goto notShips;
                        if (area->mShipArea != 0) {
notShips:
                            if (what != EEAIAStarPathAreaGoal::kFindLandAreas)
                                continue;
                            if (area->mLandArea != 0)
                                continue;
                        } else {
                            bool isForShips;
                            RTSTUnitList *at;
                            switch (area->mKind) {
                            case kPathAreaDeepWater:
                            case kPathAreaShallow:
                            case kPathAreaShallowNegative:
                            case kPathAreaShallowPositive:
                            case kPathAreaDeepNegative:
                            case kPathAreaDeepPositive:
                                isForShips = true;
                                break;
                            case kPathAreaBuilding:
                                isForShips = false;
                                for (at = tile->mFirstUnit; at != NULL && !isForShips; at = at->mNext) {
                                    EEUnit *unit = (EEUnit *)at->mUnit;
                                    if ((unit->mClass->mIndex == kDock || unit->mClass->mIndex == kNavalYard)
                                        && unit->mHitPoints > 0 && !unit->FUN_005f3487())
                                        isForShips = true;
                                    else
                                        isForShips = false;
                                }
                                break;
                            default:
                                isForShips = false;
                            }
                            if (!isForShips)
                                continue;
                        }
                        {
                            machine.GetGoal().mWhat = what;
                            // kPathAreaCliff's number, which kTerrainCliff is meant to be
                            machine.SetNoCorners(tile->mTerrainType != kPathAreaCliff && !map->IsOnEdge(x, y));
#ifdef PORT
                            machine.SetNoCorners(tile->mTerrainType != kTerrainCliff && !map->IsOnEdge(x, y));
#endif
                            machine.GetGoal().mStart.SetXY(x, y);
                            machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                            machine.FUN_004a4fe1();
                            machine.GetGoal().FUN_0041b3dc();
                            machine.GetGoal().FUN_0041b470();
                        }
                    }
                }
            }
        }
    }
    if (what == EEAIAStarPathAreaGoal::kFindLandAreas)
        mUnknown114 = machine.GetGoal().mNumber;
    else if (what == EEAIAStarPathAreaGoal::kFindShipAreas)
        mUnknown118 = machine.GetGoal().mNumber;
    delete[] areas;
    machine.ForgetLookedAt();
    machine.FUN_004a431b();
}

void EEAIContinentManager::FUN_004240d3(EEMap *map)
{
    PathAreaMachine machine(14, map);
    std::map<U16, EEAIPathArea *>::iterator at;
    std::map<U16, EEAIForest *>::iterator forestAt;
    machine.SetSize(map->GetSize(), map->GetSize());
    machine.mNoCorners = true;
    for (S32 x = map->GetSize() - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            if (FUN_0041c537(x, y) != NULL && machine.GetArea(x, y) == 0) {
                machine.GetGoal().mStart.SetXY(x, y);
                machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                machine.FUN_004a4fe1();
                machine.GetGoal().FUN_0041b3dc();
                machine.GetGoal().FUN_0041b470();
            }
        }
    }
    SPEND(30, mAreas.size());
    U16 count = machine.GetGoal().mNextArea;
    mAreas.resize(count, NULL);
    mNextAreaID = count;
    EEAIAStarPathAreaGoal &goal = machine.GetGoal();
    for (at = goal.mAreas.begin(); at != goal.mAreas.end(); ++at) {
        EEAIPathArea *area = (*at).second;
        area->EEAIArea::mID = GetNextID();
        mAreas[area->GetID()] = area;
        EEAIContinent *continent = FUN_0042c48a(area->GetContinent());
        if (continent != NULL)
            continent->FUN_00421657(area->mID);
        FUN_0042c464(area);
    }
    mForests.resize(goal.mNextForest, NULL);
    for (forestAt = goal.mForests.begin(); forestAt != goal.mForests.end(); ++forestAt) {
        EEAIForest *forest = (*forestAt).second;
        forest->mID = GetNextID();
        mForests[forest->GetNumber()] = forest;
        EEAIContinent *continent = mContinents[forest->GetContinent()];
        if (continent != NULL)
            continent->FUN_0042c361(forest->mNumber);
        FUN_0042c464(forest);
    }
    machine.ForgetLookedAt();
    machine.FUN_004a431b();
    FUN_0042434f(map, &machine);
    for (S32 i = mSubSectors.size() - 1; i >= 0; i--) {
        EEAIPathSubSector *subSector = mSubSectors[i];
        if (subSector != NULL) {
            EEAIContinent *continent = FindContinent(subSector->mContinent);
            if (continent != NULL)
                subSector->mSector->FUN_0042e564(continent);
        }
    }
}

void EEAIContinentManager::FUN_0042434f(EEMap *map, EEAIAStarPathAreaStorage *areas)
{
    PathSectorMachine machine(15, map);
    std::map<U16, EEAIPathSubSector *>::iterator at;
    U2DRectangle<S32> tiles;
    U2DPoint<S32> place;
    U2DPoint<S32> last;
    S32 size = 7;
    S32 number = 1;
    FUN_004231c8();
    if (map->mPlayableHeight <= 42) {
        size = 7;
        DAT_00917d00.mUnknownc8 = 8;
    } else if (map->mPlayableHeight <= 58) {
        size = 10;
        DAT_00917d00.mUnknownc8 = 10;
    } else if (map->mPlayableHeight <= 75) {
        size = 12;
        DAT_00917d00.mUnknownc8 = 12;
    } else if (map->mPlayableHeight <= 105) {
        size = 15;
        DAT_00917d00.mUnknownc8 = 14;
    } else if (map->mPlayableHeight <= 160) {
        size = 19;
        DAT_00917d00.mUnknownc8 = 16;
    } else if (map->mPlayableHeight <= 220) {
        size = 21;
        DAT_00917d00.mUnknownc8 = 18;
    } else
#ifdef PORT
    {
        size = 23;
        DAT_00917d00.mUnknownc8 = 20;
    }
#else
        DAT_00917d00.mUnknownc8 = 14;
#endif
    machine.SetSize(map->GetSize(), map->GetSize());
    mSectorRegions.FUN_0042e485(map, size);
    mSectors.resize(mSectorRegions.mCountY * mSectorRegions.mCountX + 1, NULL);
    for (S32 i = 0; i < mSectorRegions.mCountX; i++) {
        for (S32 j = 0; j < mSectorRegions.mCountY; j++) {
            EEAIPathSector *sector = new EEAIPathSector();
            place.SetXY(i, j);
            sector->mNumber = number++;
            EEAIPathSectorRegionInformation &regions = mSectorRegions;
            S32 left = regions.mSize * place.GetX();
            S32 top = regions.mSize * place.GetY();
            if (left < 0)
                left = 0;
            tiles.SetLeft(left);
            if (top < 0)
                top = 0;
            tiles.SetTop(top);
            last = regions.FUN_0042c294(place);
            tiles.SetRight(last.GetX() < map->GetSize() - 1 ? last.GetX() : map->GetSize() - 1);
            tiles.SetBottom(last.GetY() < map->GetSize() - 1 ? last.GetY() : map->GetSize() - 1);
            sector->SetPlace(place, tiles);
            FUN_0042c59a(sector);
        }
    }
    machine.GetGoal().mAreas = areas;
    machine.mNoCorners = false;
    for (S32 x = map->GetSize() - 1; x >= 0; x--) {
        for (S32 y = map->GetSize() - 1; y >= 0; y--) {
            if (machine.GetSubSector(x, y) == 0 && map->GetTile(x, y) != NULL) {
                EEAIPathSector *sector = FUN_00425fd4(U2DPoint<S32>(x, y));
                machine.GetGoal().mSector = sector;
                machine.GetGoal().mSectorBounds = sector->mTiles;
                machine.GetGoal().mStart.SetXY(x, y);
                machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                machine.FUN_004a4fe1();
                machine.GetGoal().FUN_0041e8ec();
                machine.GetGoal().FUN_0041e990();
            }
        }
    }
    mSubSectors.resize(mLastSubSectorID + 1, NULL);
    EEAIAStarPathSectorGoal &goal = machine.GetGoal();
    for (at = goal.mSubSectors.begin(); at != goal.mSubSectors.end(); ++at) {
        EEAIPathSubSector *subSector = (*at).second;
        subSector->FUN_0042c2d5();
        mSubSectors[(*at).first] = subSector;
        EEAIPathArea *area = GetArea(subSector->mArea);
        if (area != NULL) {
            EEAIPathSector *sector = FUN_00425fd4(subSector->mCenter);
            if (sector != NULL) {
                area->FUN_0042e3e6(sector->mNumber);
                sector->FUN_0042e5c1(area->mID);
            }
        }
    }
    FUN_004246e8(machine, map);
}

void EEAIContinentManager::FUN_004246e8(PathSectorMachine &machine, EEMap *map)
{
    SubSectorPair between(NULL, NULL);
    U16 other;
    S32 count;
    std::vector<EEAIPathSubSector *> *subSectors = &mSubSectors;
    other = 0;
    delete[] mTileSubSectors;
    mTileSubSectors = new U16[mWidth * mHeight];
    S32 width = machine.GetWidth();
    S32 height = machine.GetHeight();
    for (S32 x = 0; x < width; x++) {
        for (S32 y = 0; y < height; y++) {
            U16 id = machine.GetSubSector(x, y);
            mTileSubSectors[x * mWidth + y] = id;
            between.first = NULL;
            between.second = NULL;
            if (id != 0) {
                EEAIPathSubSector *subSector = FUN_004a66e7(id);
                if (x - 1 >= 0 && y >= 0) {
                    other = machine.GetSubSector(x - 1, y);
                    if (other != id && other != 0)
                        FUN_00423255(subSectors, subSector, other, false, between);
                }
                if (x >= 0 && y - 1 >= 0) {
                    other = machine.GetSubSector(x, y - 1);
                    if (other != id && other != 0)
                        FUN_00423255(subSectors, subSector, other, false, between);
                }
                if (x - 1 >= 0 && y - 1 >= 0) {
                    other = machine.GetSubSector(x - 1, y - 1);
                    if (other != id && other != 0) {
                        count = 0;
                        if (y >= 0) {
                            U16 side = machine.GetSubSector(x - 1, y);
                            if (side != id && side != other) {
                                if (side != 0) {
                                    EEAIPathSubSector *first = (*subSectors)[side];
                                    if (first != NULL) {
                                        count = 1;
                                        between.first = first;
                                    }
                                }
                            } else
                                count = 0;
                        }
                        if (count == 1 && x >= 0) {
                            U16 side = machine.GetSubSector(x, y - 1);
                            if (side != id && side != other) {
                                if (side != 0) {
                                    EEAIPathSubSector *second = (*subSectors)[side];
                                    if (second != NULL) {
                                        count = 2;
                                        between.second = second;
                                    }
                                }
                            } else
                                count = 0;
                        }
                        if (count != 2) {
                            between.first = NULL;
                            between.second = NULL;
                        }
                        FUN_00423255(subSectors, subSector, other, count == 2, between);
                    }
                }
                if (x + 1 < width && y - 1 >= 0) {
                    other = machine.GetSubSector(x + 1, y - 1);
                    if (other != id && other != 0) {
                        count = 0;
                        if (y < height) {
                            U16 side = machine.GetSubSector(x + 1, y);
                            if (side != id && side != other) {
                                if (side != 0) {
                                    EEAIPathSubSector *first = (*subSectors)[side];
                                    if (first != NULL) {
                                        count = 1;
                                        between.first = first;
                                    }
                                }
                            } else
                                count = 0;
                        }
                        if (count == 1 && x >= 0) {
                            U16 side = machine.GetSubSector(x, y - 1);
                            if (side != id && side != other) {
                                if (side != 0) {
                                    EEAIPathSubSector *second = (*subSectors)[side];
                                    if (second != NULL) {
                                        count = 2;
                                        between.second = second;
                                    }
                                }
                            } else
                                count = 0;
                        }
                        if (count != 2) {
                            between.first = NULL;
                            between.second = NULL;
                        }
                        FUN_00423255(subSectors, subSector, other, count == 2, between);
                    }
                }
            }
        }
    }
}

void EEAIContinentManager::FUN_00424a53(EEMap *map)
{
    U2DRectangle<S32> rectangle;
    std::vector<U2DPoint<S32> > tiles;
    S32 number = 1;
    S32 count = 0;
    if (EEWorld::DAT_00918300.mScenarioManager != NULL) {
        std::vector<EESMArea *> &areas = EEWorld::DAT_00918300.mScenarioManager->mAreas;
        for (S32 i = areas.size() - 1; i >= 0; i--)
            if (areas[i] != NULL && !areas[i]->FUN_005aa1aa() && areas[i]->mRectangle.GetHeight() > 0.0f
                && areas[i]->mRectangle.GetWidth() > 0.0f)
                count++;
        if (count > 0) {
            mRectangleAreas.resize(count + 1, NULL);
            for (S32 j = mRectangleAreas.size() - 1; j >= 0; j--)
                mRectangleAreas[j] = NULL;
            // those that are off the map weren't counted
            for (S32 k = areas.size() - 1; k >= 0; k--) {
#ifdef PORT
                if (areas[k] != NULL && areas[k]->FUN_005aa1aa())
                    continue;
#endif
                if (areas[k] != NULL && areas[k]->mRectangle.GetHeight() > 0.0f
                    && areas[k]->mRectangle.GetWidth() > 0.0f) {
                    EEAIRectangleArea *area = new EEAIRectangleArea();
                    area->mLandCount = 0;
                    area->mWaterCount = 0;
                    area->mNumber = number++;
                    area->mID = GetNextID();
                    area->mType = kAreaRectangle;
                    area->mUnknown78 = areas[k]->mID;
                    rectangle.SetTop((S32)areas[k]->mRectangle.GetTop());
                    rectangle.SetBottom((S32)areas[k]->mRectangle.GetBottom());
                    rectangle.SetLeft((S32)areas[k]->mRectangle.GetLeft());
                    rectangle.SetRight((S32)areas[k]->mRectangle.GetRight());
                    area->SetRectangle(rectangle);
                    tiles.clear();
                    for (S32 x = rectangle.GetLeft(); x <= rectangle.GetRight(); x++)
                        for (S32 y = rectangle.GetTop(); y <= rectangle.GetBottom(); y++)
                            tiles.push_back(U2DPoint<S32>(x, y));
                    area->FUN_00411242(tiles);
                    FUN_00422f63(area);
                }
            }
        }
    }
}

void EEAIContinentManager::FUN_00424ddd(std::map<U16, std::vector<U2DPoint<S32> > > &sectors, std::vector<EEAIPathSubSector *> &subSectors)
{
    std::vector<EEAIPathSubSector *> *all = &mSubSectors;
    SubSectorPair between(NULL, NULL);
    std::vector<U2DPoint<S32> > tiles;
    std::map<U16, std::vector<U2DPoint<S32> > >::iterator at;
    U16 other = 0;
    S32 count;
    for (S32 i = subSectors.size() - 1; i >= 0; i--) {
        EEAIPathSubSector *made = subSectors[i];
        made->mTiles.BuildPointList(tiles, true);
        if (mTileSubSectors != NULL)
            for (S32 j = tiles.size() - 1; j >= 0; j--)
                SetTileSubSector(tiles[j], made->GetID());
    }
    for (at = sectors.begin(); at != sectors.end(); ++at) {
        EEAIPathSector *sector = FUN_0042c51f((*at).first);
        S32 size = EEWorld::DAT_00918300.mMap->GetSize();
        S32 right = sector->mTiles.GetRight() + 2 < size ? sector->mTiles.GetRight() + 2 : size;
        S32 bottom = sector->mTiles.GetBottom() + 2 < size ? sector->mTiles.GetBottom() + 2 : size;
        for (S32 x = sector->mTiles.GetLeft() - 1 > 0 ? sector->mTiles.GetLeft() - 1 : 0; x < right; x++) {
            for (S32 y = sector->mTiles.GetTop() - 1 > 0 ? sector->mTiles.GetTop() - 1 : 0; y < bottom; y++) {
                U16 id = FUN_0042c557(x, y);
                if (mTileSubSectors != NULL)
                    mTileSubSectors[x * mWidth + y] = id;
                between.first = NULL;
                between.second = NULL;
                if (id != 0) {
                    EEAIPathSubSector *subSector = FUN_004a66e7(id);
                    if (x - 1 >= 0 && y >= 0) {
                        other = FUN_0042c557(x - 1, y);
                        if (other != id && other != 0)
                            FUN_00423255(all, subSector, other, false, between);
                    }
                    if (x >= 0 && y - 1 >= 0) {
                        other = FUN_0042c557(x, y - 1);
                        if (other != id && other != 0)
                            FUN_00423255(all, subSector, other, false, between);
                    }
                    if (x - 1 >= 0 && y - 1 >= 0) {
                        other = FUN_0042c557(x - 1, y - 1);
                        if (other != id && other != 0) {
                            count = 0;
                            if (y >= 0) {
                                U16 side = FUN_0042c557(x - 1, y);
                                if (side != id && side != other) {
                                    if (side != 0) {
                                        EEAIPathSubSector *first = (*all)[side];
                                        if (first != NULL) {
                                            count = 1;
                                            between.first = first;
                                        }
                                    }
                                } else
                                    count = 0;
                            }
                            if (count == 1 && x >= 0) {
                                U16 side = FUN_0042c557(x, y - 1);
                                if (side != id && side != other) {
                                    if (side != 0) {
                                        EEAIPathSubSector *second = (*all)[side];
                                        if (second != NULL) {
                                            count = 2;
                                            between.second = second;
                                        }
                                    }
                                } else
                                    count = 0;
                            }
                            if (count != 2) {
                                between.first = NULL;
                                between.second = NULL;
                            }
                            FUN_00423255(all, subSector, other, count == 2, between);
                        }
                    }
                    if (x + 1 < right && y - 1 >= 0) {
                        other = FUN_0042c557(x + 1, y - 1);
                        if (other != id && other != 0) {
                            count = 0;
                            if (y < bottom) {
                                U16 side = FUN_0042c557(x + 1, y);
                                if (side != id && side != other) {
                                    if (side != 0) {
                                        EEAIPathSubSector *first = (*all)[side];
                                        if (first != NULL) {
                                            count = 1;
                                            between.first = first;
                                        }
                                    }
                                } else
                                    count = 0;
                            }
                            if (count == 1 && x >= 0) {
                                U16 side = FUN_0042c557(x, y - 1);
                                if (side != id && side != other) {
                                    if (side != 0) {
                                        EEAIPathSubSector *second = (*all)[side];
                                        if (second != NULL) {
                                            count = 2;
                                            between.second = second;
                                        }
                                    }
                                } else
                                    count = 0;
                            }
                            if (count != 2) {
                                between.first = NULL;
                                between.second = NULL;
                            }
                            FUN_00423255(all, subSector, other, count == 2, between);
                        }
                    }
                }
            }
        }
    }
}

U16 EEAIContinentManager::FUN_00425219(S32 what, const U2DPoint<S32> &tile, S32 kind)
{
    U16 result = 0;
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = (EEMap *)EEWorld::DAT_00918300.mMap;
    if (map != NULL) {
        if (what == EEAIAStarPathAreaGoal::kFindLandAreas) {
            tiles.reserve(8);
            tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY() - 1));
            tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY()));
            tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY() + 1));
            tiles.push_back(U2DPoint<S32>(tile.GetX(), tile.GetY() - 1));
            tiles.push_back(U2DPoint<S32>(tile.GetX(), tile.GetY() + 1));
            tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY() - 1));
            tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY()));
            tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY() + 1));
            for (S32 i = tiles.size() - 1; i >= 0; i--) {
                if (map->FUN_004039ac(tiles[i]) != NULL) {
                    EEAIPathArea *area = FUN_00425f16(tiles[i]);
                    if (area != NULL) {
                        switch (area->mKind) {
                        case kPathAreaDeepWater:
#ifdef PORT
                        case kPathAreaSpace:
#endif
                            break;
                        case kPathAreaCliff:
                        case kPathAreaForest:
                        case kPathAreaOutside:
                            if (kind != area->mKind)
                                break;
                        default:
                            result = area->mLandArea;
                            i = -1;
                        }
                    }
                }
            }
        } else if (what == EEAIAStarPathAreaGoal::kFindShipAreas) {
            if (map->FUN_004039ac(tile) != NULL) {
                RTSTile *itsTile = map->FUN_004039ac(tile);
                if (itsTile->mTerrainType == kTerrainDeepWater || itsTile->mTerrainType == kTerrainShallowWater) {
                    tiles.reserve(8);
                    tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY() - 1));
                    tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY()));
                    tiles.push_back(U2DPoint<S32>(tile.GetX() - 1, tile.GetY() + 1));
                    tiles.push_back(U2DPoint<S32>(tile.GetX(), tile.GetY() - 1));
                    tiles.push_back(U2DPoint<S32>(tile.GetX(), tile.GetY() + 1));
                    tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY() - 1));
                    tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY()));
                    tiles.push_back(U2DPoint<S32>(tile.GetX() + 1, tile.GetY() + 1));
                    for (S32 i = tiles.size() - 1; i >= 0; i--) {
                        if (map->FUN_0040dd00(*(tiles.begin() + i)) != NULL) {
                            RTSTile *besideTile = map->FUN_0040dd00(*(tiles.begin() + i));
                            if (besideTile->mTerrainType == kTerrainDeepWater || besideTile->mTerrainType == kTerrainShallowWater) {
                                EEAIPathArea *area = FUN_00425f16(*(tiles.begin() + i));
                                if (area != NULL) {
                                    result = area->mShipArea;
                                    i = -1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EEAIContinentManager::FUN_00425a1c(U16 continent, U16 other, std::vector<U16> &continents, EEAIFOContinentScreenBase &screen)
{
    std::vector<U16> itsContinents;
    std::vector<U16> othersContinents;
    continents.clear();
    FUN_00425541(itsContinents, continent);
    FUN_00425541(othersContinents, other);
    for (S32 i = itsContinents.size() - 1; i >= 0; i--)
        if (screen.FUN_00459075(itsContinents[i]))
            continents.push_back(itsContinents[i]);
    for (S32 j = othersContinents.size() - 1; j >= 0; j--)
        if (screen.FUN_00459075(othersContinents[j]))
            continents.push_back(othersContinents[j]);
    std::sort(continents.begin(), continents.end());
    std::vector<U16>::iterator end = std::unique(continents.begin(), continents.end());
    if (end != continents.end())
        continents.erase(end, continents.end());
}

void EEAIContinentManager::FUN_00426577(bool isShore)
{
    EEMap *map = (EEMap *)EEWorld::DAT_00918300.mMap;
    for (S32 x = mWidth - 1; x >= 0; x--) {
        for (S32 y = mHeight - 1; y >= 0; y--) {
            RTSTile *tile = map->FUN_004039ac(x, y);
            if (tile != NULL) {
                S32 value;
                if (isShore) {
                    if (tile->mTerrainType != kTerrainDeepWater && tile->mTerrainType != kTerrainShallowWater)
                        continue;
                    value = FUN_0042c4f6(x, y - 1) ? 10 : 0;
                    value += FUN_0042c4f6(x, y + 1) ? 10 : 0;
                    value += FUN_0042c4f6(x + 1, y - 1) ? 10 : 0;
                    value += FUN_0042c4f6(x + 1, y) ? 10 : 0;
                    value += FUN_0042c4f6(x + 1, y + 1) ? 10 : 0;
                    value += FUN_0042c4f6(x - 1, y - 1) ? 10 : 0;
                    value += FUN_0042c4f6(x - 1, y) ? 10 : 0;
                    value += FUN_0042c4f6(x - 1, y + 1) ? 10 : 0;
                    if (!mUnknown2c.empty()) {
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x, y - 1)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x, y + 1)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x + 1, y - 1)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x + 1, y)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x + 1, y + 1)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x - 1, y - 1)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x - 1, y)) ? 10 : 0;
                        value += std::binary_search(mUnknown2c.begin(), mUnknown2c.end(), U2DPoint<S32>(x - 1, y + 1)) ? 10 : 0;
                    }
                    if (FUN_0042c4f6(x, y))
                        value = -10 - value;
                } else {
                    if (tile->mTerrainType == kTerrainDeepWater || tile->mTerrainType == kTerrainShallowWater)
                        continue;
                    value = FUN_00423203(x, y);
                    value += FUN_00423203(x, y + 1);
                    value += FUN_00423203(x, y - 1);
                    value += FUN_00423203(x + 1, y - 1);
                    value += FUN_00423203(x + 1, y);
                    value += FUN_00423203(x + 1, y + 1);
                    value += FUN_00423203(x - 1, y - 1);
                    value += FUN_00423203(x - 1, y);
                    value += FUN_00423203(x - 1, y + 1);
                }
                if (value != 0) {
                    mUnknownf0[x * mWidth + y] = value;
                    if (value <= -120)
                        value = -120;
                    if (value >= 120)
                        value = 120;
                    tile->mUnknown14 = (signed char)value;
                }
            }
        }
    }
    mUnknown2c.clear();
}

void EEAIContinentManager::FUN_00426a47(RTSMap *map)
{
    mUnknown130 = true;
    FUN_004230c6();
    delete[] mUnknownfc;
    delete[] mTileContinents;
    delete[] mUnknownf0;
    delete[] mTileSubSectors;
    mUnknownfc = NULL;
    mTileContinents = NULL;
    mUnknownf0 = NULL;
    mTileSubSectors = NULL;
    FUN_00423452((EEMap *)map);
    FUN_00423c9d((EEMap *)map);
}

// a tile and the path area it's in (all our names)
typedef std::pair<U2DPoint<S32>, EEAIPathArea *> TileInArea;

struct AreaIDSorter {
    bool operator()(const TileInArea &tile, const TileInArea &other) const { return tile.second->mID < other.second->mID; }
};

struct SameArea {
    bool operator()(const TileInArea &tile, const TileInArea &other) const { return tile.second->mID == other.second->mID; }
};

#define LOOK_FOR_AREA(x, y) \
    beside.SetXY(x, y); \
    found = FUN_00425f16(beside); \
    if (found != NULL) \
        around.push_back(std::make_pair(beside, found));

void EEAIContinentManager::FUN_00426abd(const U2DPoint<S32> &tile)
{
    SPEND(80, mAreas.size());
    std::vector<TileInArea> around;
    std::vector<TileInArea> joined;
    std::vector<EEAIPathArea *> unused;
    std::vector<EEAIPathArea *> dropped;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > othersTiles;
    std::vector<U16> sectors;
    U2DPoint<S32> beside;
    U2DPoint<S32> corner;
    EEAIPathSubSector *subSector = FUN_0042c52f(tile.GetX(), tile.GetY());
    EEAIPathArea *largest = NULL;
    EEAIPathArea *area = DAT_00917bc8.FUN_00425f16(tile);
    EEAIPathArea *made = NULL;
    RTSTile *mapTile = ((EEMap *)EEWorld::DAT_00918300.mMap)->FUN_004039ac(tile.GetX(), tile.GetY());
    S32 kind = FUN_00422934(tile);
    U16 continentNumber = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());
    U16 id = 0;
    bool isJoined = true;
    EEAIPathArea *found;
    S32 i;
    S32 j;

    if (area != NULL && area->mKind != kind) {
        if (subSector != NULL)
            subSector->mUnknown5c = true;
        if (mapTile != NULL) {
            around.reserve(8);
            LOOK_FOR_AREA(tile.GetX() - 1, tile.GetY() - 1)
            LOOK_FOR_AREA(tile.GetX() - 1, tile.GetY())
            LOOK_FOR_AREA(tile.GetX() - 1, tile.GetY() + 1)
            LOOK_FOR_AREA(tile.GetX(), tile.GetY() - 1)
            LOOK_FOR_AREA(tile.GetX(), tile.GetY() + 1)
            LOOK_FOR_AREA(tile.GetX() + 1, tile.GetY() - 1)
            LOOK_FOR_AREA(tile.GetX() + 1, tile.GetY())
            LOOK_FOR_AREA(tile.GetX() + 1, tile.GetY() + 1)
            if (around.size() > 1) {
                for (i = around.size() - 1; i >= 0; i--) {
                    if (around[i].second->mKind == kind && around[i].second->mContinent == area->mContinent) {
#ifdef PORT
                        if (IsFixed(kFixTilesJoinAllTheirNeighbours))
                            isJoined = kind != kPathAreaBuilding || around[i].second->mUnitID == FUN_00422a8b(tile);
                        else
#endif
                        if (kind == kPathAreaBuilding)
                            isJoined = area->mUnitID == FUN_00422a8b(tile);
                        // once a corner is cut off it stays false for the tiles that follow
                        if (isJoined) {
                            if (tile.GetX() != around[i].first.GetX() && tile.GetY() != around[i].first.GetY()) {
                                switch (kind) {
                                case kPathAreaCliff:
                                case kPathAreaBuilding5:
                                case kPathAreaOutside:
                                case kPathAreaBuilding:
                                case kPathAreaWall:
                                case kPathAreaGate:
                                    break;
                                default: {
                                    S32 direction = FUN_0062f451(tile.GetX(), tile.GetY(), around[i].first.GetX(), around[i].first.GetY());
                                    FUN_00632f42(tile, corner, FUN_00637ab9(direction, 1, true), 1);
                                    found = FUN_00425f16(corner);
                                    if (found != NULL && found->mKind == kind) {
                                        FUN_00632f42(tile, corner, FUN_00637ab9(direction, 1, false), 1);
                                        found = FUN_00425f16(corner);
                                        if (found != NULL && found->mKind == kind)
                                            break;
                                    }
                                    isJoined = false;
                                    continue;
                                }
                                }
                            }
                            isJoined = true;
                            joined.push_back(around[i]);
                        }
                    }
                }
            } else if (around.size() == 1) {
                EEAIPathArea *only = (*around.begin()).second;
                if (kind == only->mKind && continentNumber == only->mContinent)
                    made = only;
            }
            std::sort(joined.begin(), joined.end(), AreaIDSorter());
            std::vector<TileInArea>::iterator last = std::unique(joined.begin(), joined.end(), SameArea());
            joined.erase(last, joined.end());
            if (joined.size() > 0) {
                for (i = joined.size() - 1; i >= 0; i--)
                    if (largest == NULL || joined[i].second->mTiles.Size() > largest->mTiles.Size())
                        largest = joined[i].second;
                if (largest != NULL) {
                    largest->mTiles.BuildPointList(tiles, true);
                    largest->mTiles.Insert(tile);
                    tiles.push_back(tile);
                    for (i = joined.size() - 1; i >= 0; i--) {
                        if (joined[i].second != largest) {
                            dropped.push_back((*(joined.begin() + i)).second);
                            (*(joined.begin() + i)).second->mTiles.BuildPointList(othersTiles, true);
                            tiles.insert(tiles.end(), othersTiles.begin(), othersTiles.end());
                        }
                    }
                    largest->FUN_00411242(tiles);
                    id = largest->mID;
                }
            } else if (made != NULL) {
                made->mTiles.BuildPointList(tiles, true);
                tiles.push_back(tile);
                made->FUN_00411242(tiles);
                id = made->mID;
            } else {
                made = new EEAIPathArea;
                made->mContinent = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());
                made->mKind = kind;
                made->mID = FUN_00425ece();
                made->EEAIArea::mID = GetNextID();
                if (kind == kPathAreaBuilding)
                    made->mUnitID = FUN_00422a8b(tile);
                if (mapTile->mTerrainType == kTerrainDeepWater) {
                    U16 ships = FUN_00425219(EEAIAStarPathAreaGoal::kFindShipAreas, tile, kind);
                    if (ships == 0)
                        ships = (U16)mUnknown118++;
                    made->mShipArea = ships;
#ifdef PORT
                } else if (mapTile->mTerrainType == kTerrainSpace) {
#endif
                } else if (kind != kPathAreaForest) {
                    U16 land = FUN_00425219(EEAIAStarPathAreaGoal::kFindLandAreas, tile, kind);
                    if (land == 0)
                        land = (U16)mUnknown114++;
                    made->mLandArea = land;
                    if (mapTile->mTerrainType == kTerrainDeepWater || mapTile->mTerrainType == kTerrainShallowWater) {
                        switch (kind) {
                        case kPathAreaDeepWater:
                        case kPathAreaShallow:
                        case kPathAreaShallowNegative:
                        case kPathAreaShallowPositive:
                        case kPathAreaDeepNegative:
                        case kPathAreaDeepPositive:
                        case kPathAreaBuilding: {
                            U16 ships = FUN_00425219(EEAIAStarPathAreaGoal::kFindShipAreas, tile, kind);
                            if (ships == 0)
                                ships = (U16)mUnknown118++;
                            made->mShipArea = ships;
                        }
                        }
                    }
                }
                tiles.push_back(tile);
                made->FUN_00411242(tiles);
                U16 number = made->mID;
                if (number >= mAreas.size())
                    mAreas.push_back(made);
                else
                    mAreas[number] = made;
                id = made->mID;
                FUN_0042c464(made);
                EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
                if (continent != NULL)
                    continent->FUN_00421657(made->mID);
            }
        }
        for (i = dropped.size() - 1; i >= 0; i--) {
            EEAIPathArea *gone = dropped[i];
            EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(gone->GetContinent());
            if (continent != NULL)
                continent->FUN_0042210b(gone->mID);
            const std::vector<U16> &gonesSectors = gone->mSectors;
            sectors.insert(sectors.end(), gonesSectors.begin(), gonesSectors.end());
            for (j = gone->mSectors.size() - 1; j >= 0; j--) {
                EEAIPathSector *sector = FUN_0042c51f(gone->mSectors[j]);
                if (sector != NULL) {
                    sector->FUN_0042e6d8(gone->mID);
                    sector->FUN_0042e5c1(id);
                }
            }
            for (j = mSubSectors.size() - 1; j >= 0; j--)
                if (mSubSectors[j] != NULL && (*(mSubSectors.begin() + j))->mArea == gone->mID)
                    mSubSectors[j]->mArea = id;
            FUN_0042823e(gone);
            mAreas[gone->GetID()] = NULL;
            mFreeAreaIDs.push_back(gone->GetID());
            delete gone;
        }
        area->FUN_004116bc(tile);
        if (area->mTiles.Size() == 0) {
            EEAIContinent *continent = DAT_00917bc8.GetContinent(area->GetContinent());
            if (continent != NULL)
                continent->FUN_0042210b(area->mID);
            for (j = area->mSectors.size() - 1; j >= 0; j--) {
                EEAIPathSector *sector = GetSector(area->mSectors[j]);
                if (sector != NULL)
                    sector->FUN_0042e6d8(area->mID);
            }
            for (j = mSubSectors.size() - 1; j >= 0; j--) {
                EEAIPathSubSector *other = mSubSectors[j];
                if (other != NULL && other->mArea == area->mID)
                    other->mArea = id;
            }
            FUN_0042823e(area);
            mAreas[area->GetID()] = NULL;
            mFreeAreaIDs.push_back(area->GetID());
            delete area;
        }
        area = GetArea(id);
        if (area != NULL) {
            EEAIPathSector *sector = FUN_00425fd4(tile);
            if (sector != NULL) {
                sector->FUN_0042e5c1(id);
                area->FUN_0042e3e6(sector->mNumber);
            }
            std::sort(sectors.begin(), sectors.end());
            std::vector<U16>::iterator end = std::unique(sectors.begin(), sectors.end());
            if (end != sectors.end())
                sectors.erase(end, sectors.end());
            for (j = sectors.size() - 1; j >= 0; j--) {
                EEAIPathSector *other = GetSector(sectors[j]);
                if (other != NULL) {
                    other->FUN_0042e5c1(id);
                    area->FUN_0042e3e6(other->mNumber);
                }
            }
        }
    }
}

bool EEAIContinentManager::FUN_004278c3()
{
    PathSectorMachine machine(15, (EEMap *)EEWorld::DAT_00918300.mMap);
    std::map<U16, std::vector<U2DPoint<S32> > > sectors;
    std::map<U16, std::vector<U2DPoint<S32> > >::iterator at;
    std::map<U16, EEAIPathSubSector *>::iterator subSectorAt;
    std::vector<EEAIPathSubSector *> made;
    U2DRectangle<S32> tiles;
    EEMap *map = (EEMap *)EEWorld::DAT_00918300.mMap;
    machine.mNoCorners = true;
    machine.GetGoal().mIsUpdate = true;
    S32 count = 0;
    for (at = mChangedTiles.begin(); at != mChangedTiles.end() && count < 1; ++at, count++)
        sectors.insert(*at);
    if (sectors.begin() != sectors.end()) {
        for (at = sectors.begin(); at != sectors.end(); ++at) {
            EEAIPathSector *sector = mSectors[(*at).first];
            FUN_0042809d(sector);
            FUN_00428283(sector);
            tiles.Extend(sector->mTiles.GetTopLeft());
            tiles.Extend(sector->mTiles.GetBottomRight());
        }
    } else {
        S32 size = map->GetSize();
        tiles.SetTop(0);
        tiles.SetLeft(0);
        tiles.SetBottom(size);
        tiles.SetRight(size);
    }
    machine.GetGoal().SetBounds(tiles);
    S32 end = map->GetSize();
    machine.SetSize(end, end);
    for (at = sectors.begin(); at != sectors.end(); ++at) {
        EEAIPathSector *sector = mSectors[(*at).first];
        for (S32 x = sector->mTiles.GetRight(); x >= sector->mTiles.GetLeft(); x--) {
            for (S32 y = sector->mTiles.GetBottom(); y >= sector->mTiles.GetTop(); y--) {
                if (machine.GetSubSector(x, y) == 0 && map->FUN_004039ac(x, y) != NULL) {
                    sector = FUN_00425fd4(U2DPoint<S32>(x, y));
                    machine.GetGoal().SetSector(sector);
                    machine.GetGoal().mStart.SetXY(x, y);
                    machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                    machine.FUN_004a4fe1();
                    machine.GetGoal().FUN_0041e8ec();
                    machine.GetGoal().FUN_0041e990();
                }
            }
        }
    }
    if (mLastSubSectorID >= mSubSectors.size())
        mSubSectors.insert(mSubSectors.end(), mLastSubSectorID - mSubSectors.size() + 1, (EEAIPathSubSector *)NULL);
    for (subSectorAt = machine.GetGoal().mSubSectors.begin(); subSectorAt != machine.GetGoal().mSubSectors.end(); ++subSectorAt) {
        EEAIPathSubSector *subSector = (*subSectorAt).second;
        subSector->FUN_0042c2d5();
        mSubSectors[(*subSectorAt).first] = subSector;
        subSector->mUnknown5c = true;
        made.push_back(subSector);
    }
    FUN_00424ddd(sectors, made);
    mState = 2;
    for (S32 i = machine.GetGoal().mChangedTiles.size() - 1; i >= 0; i--)
        FUN_00426abd(machine.GetGoal().mChangedTiles[i]);
    for (S32 j = made.size() - 1; j >= 0; j--) {
        made[j]->mUnknown5c = true;
        EEAIPathArea *area = FUN_00425f16(made[j]->mCenter);
        if (area != NULL) {
            EEAIPathSector *sector = FUN_00425fd4(made[j]->mCenter);
            if (sector != NULL) {
                sector->FUN_0042e5c1(area->mID);
                area->FUN_0042e3e6(sector->mNumber);
            }
            made[j]->mArea = area->mID;
        }
        made[j]->mUnknown5c = false;
    }
    mState = 0;
    FUN_00423407();
    return mChangedTiles.size() == 0;
}

// (our name)
inline void Free(U16 *&list)
{
    delete[] list;
    list = NULL;
}

void EEAIContinentManager::FUN_00427d42(RTSMap *map)
{
    FUN_004233b7();
    FUN_00426577(true);
    FUN_004240d3((EEMap *)map);
    FUN_0042340f((EEMap *)map);
    FUN_00426577(false);
    FUN_00423e3f((EEMap *)map, EEAIAStarPathAreaGoal::kFindShipAreas);
    FUN_00423e3f((EEMap *)map, EEAIAStarPathAreaGoal::kFindLandAreas);
    FUN_00424a53((EEMap *)map);
    delete mUnknownf0;
    mUnknownf0 = NULL;
    if (map->mPlayableHeight < 75 && EEWorld::DAT_00918300.mPlayerCount < 5 && (S32)EEWorld::DAT_00918300.mUnknownd0 < 1000)
        Free(mTileContinents);
    Free(mTileSubSectors);
    FUN_00423407();
    mUnknown130 = false;
}

void EEAIContinentManager::FUN_00427dff()
{
    std::vector<EEAIContinent *> outside;
    U2DPoint<S32> tile;
    U2DPoint<S32> othersTile;
    for (S32 i = mContinents.size() - 1; i >= 0; i--)
        if (mContinents[i] != NULL && mContinents[i]->mKind == kContinentOutside)
            outside.push_back(mContinents[i]);
    for (S32 j = mChokePoints.size() - 1; j >= 0; j--) {
        EEAIChokePoint *chokePoint = mChokePoints[j];
        if (chokePoint != NULL) {
            for (S32 k = outside.size() - 1; k >= 0; k--) {
                outside[k]->FUN_0041143b(chokePoint, tile, othersTile);
                if (tile.DistanceToSquared(othersTile) <= 1) {
                    S32 count = 0;
                    for (S32 m = chokePoint->mUnknown68.size() - 1; m >= 0; m--) {
                        EEAIArea *owner = FUN_004111f6(chokePoint->mUnknown68.begin()[m]);
                        if (owner != NULL) {
                            for (S32 n = outside.size() - 1; n >= 0; n--) {
                                if (owner != outside[n]) {
                                    tile = U2DPoint<S32>(0, 0);
                                    othersTile = U2DPoint<S32>(0, 0);
                                    outside[n]->FUN_0041143b(owner, tile, othersTile);
                                    if (tile.DistanceToSquared(othersTile) <= 1)
                                        count++;
                                }
                            }
                        }
                    }
                    if (count > 0 && count >= chokePoint->mUnknown68.size() - 1) {
                        FUN_0042823e(chokePoint);
                        mChokePoints.begin()[j] = NULL;
                        delete chokePoint;
                    }
                    break;
                }
            }
        }
    }
}

void EEAIContinentManager::FUN_0042809d(EEAIPathSector *sector)
{
    std::map<U16, EEAIPathSubSector *>::iterator at;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U16> ids;
    ids.reserve(sector->mSubSectors.size());
    for (at = sector->mSubSectors.begin(); at != sector->mSubSectors.end(); ++at) {
        EEAIPathSubSector *subSector = (*at).second;
        for (S32 i = subSector->mNeighbours.size() - 1; i >= 0; i--)
            subSector->mNeighbours[i]->FUN_0042eb94(subSector);
        SetSubSector(subSector->mID, NULL);
        subSector->mTiles.BuildPointList(tiles, true);
        if (mTileSubSectors != NULL)
            for (S32 j = tiles.size() - 1; j >= 0; j--) {
                SetTileSubSector(tiles[j], 0);
            }
        ids.push_back(subSector->GetID());
    }
    sector->FUN_0042e696();
    if (ids.size() > 0)
        mFreeSubSectorIDs.insert(mFreeSubSectorIDs.end(), ids.begin(), ids.end());
}

bool EEAIContinentManager::FUN_0042823e(EEAIArea *area)
{
    std::map<U32, EEAIArea *>::iterator at = mAreasByID.find(area->GetUniqueID());
    bool isKnown = at != mAreasByID.end();
    if (isKnown)
        mAreasByID.erase(at);
    return isKnown;
}

void EEAIContinentManager::FUN_00428283(EEAIPathSector *sector)
{
    std::map<U16, std::vector<U2DPoint<S32> > >::iterator at = mChangedTiles.find(sector->mNumber);
    if (at != mChangedTiles.end())
        mChangedTiles.erase(at);
}

// whether a tile beside one is a shore, or a cliff. (Our name.) A macro: the original has it eight times in the code.
#ifdef PORT
#define IS_SPACE(terrain) || (terrain) == kTerrainSpace
#else
#define IS_SPACE(terrain)
#endif
#define LOOK_FOR_SHORE(getTile) \
    { \
        RTSTile *beside = getTile; \
        if (beside != NULL) { \
            S32 terrain = beside->mTerrainType; \
            bool isShore = !(terrain == kTerrainDeepWater || terrain == kTerrainShallowWater || terrain == kTerrainCliff IS_SPACE(terrain)); \
            isNearCliff = isNearCliff || (!isShore && terrain == kTerrainCliff); \
            if (isShore) \
                goto shore; \
        } \
    }

void EEAIContinentManager::FUN_004282b8(EEMap *map, S32 x, S32 y)
{
    RTSTile *tile = map->FUN_004039ac(x, y);
    bool isNearCliff = false;
    if (tile != NULL && (tile->mTerrainType == kTerrainDeepWater || tile->mTerrainType == kTerrainShallowWater
                         IS_SPACE(tile->mTerrainType))) {
        RTSTile *first = map->FUN_004039ac(x - 1, y);
        if (first != NULL) {
            S32 terrain = first->mTerrainType;
            bool isShore = !(terrain == kTerrainDeepWater || terrain == kTerrainShallowWater || terrain == kTerrainCliff IS_SPACE(terrain));
            isNearCliff = !isShore && terrain == kTerrainCliff;
            if (isShore)
                goto shore;
        }
        LOOK_FOR_SHORE(map->FUN_004039ac(x - 1, y + 1))
        LOOK_FOR_SHORE(map->FUN_004039ac(x - 1, y - 1))
        LOOK_FOR_SHORE(map->FUN_004039ac(x + 1, y))
        LOOK_FOR_SHORE(map->GetTile(x + 1, y + 1))
        LOOK_FOR_SHORE(map->GetTile(x + 1, y - 1))
        LOOK_FOR_SHORE(map->GetTile(x, y - 1))
        LOOK_FOR_SHORE(map->GetTile(x, y + 1))
        if (isNearCliff)
            mUnknown2c.push_back(U2DPoint<S32>(x, y));
    }
    return;
shore:
    mUnknown1c.push_back(U2DPoint<S32>(x, y));
}

// one tree less near a tile. (Our name.) A macro, as above.
#define TAKE_TREE(getter, placeX, placeY) \
    { \
        S32 y = placeY; \
        S32 x = placeX; \
        RTSTile *beside = map->getter(x, y); \
        if (beside != NULL && beside->mUnknown14 > 0) { \
            S32 value = beside->mUnknown14 - 10; \
            if (value < 0) \
                value = 0; \
            beside->mUnknown14 = (signed char)value; \
        } \
    }

void EEAIContinentManager::FUN_004285c6(EEUnit *unit)
{
    SPEND(80, mAreas.size());
    U2DPoint<S32> place = unit->GetTilePoint();
    EEMap *map = (EEMap *)EEWorld::DAT_00918300.mMap;
    RTSTile *tile = map->FUN_004039ac(place.GetX(), place.GetY());
    EEAIForest *forest = FUN_0042c4d5(unit);
    bool isGone = true;
    if (tile != NULL && FUN_0042ca21(tile) != 0) {
        for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            EEUnit *other = (EEUnit *)at->mUnit;
            if (other->mClass->mField_198 == 3 && other->mResourceAmount > 0) {
                isGone = false;
                break;
            }
        }
    }
    if (forest != NULL && isGone) {
        forest->FUN_004116bc(unit->GetTilePoint());
        TAKE_TREE(FUN_004039ac, place.GetX(), place.GetY())
        TAKE_TREE(FUN_004039ac, place.GetX() - 1, place.GetY() - 1)
        TAKE_TREE(FUN_004039ac, place.GetX() - 1, place.GetY())
        TAKE_TREE(FUN_004039ac, place.GetX() - 1, place.GetY() + 1)
        TAKE_TREE(GetTile, place.GetX(), place.GetY() - 1)
        TAKE_TREE(GetTile, place.GetX(), place.GetY() + 1)
        TAKE_TREE(GetTile, place.GetX() + 1, place.GetY() - 1)
        TAKE_TREE(GetTile, place.GetX() + 1, place.GetY())
        TAKE_TREE(GetTile, place.GetX() + 1, place.GetY() + 1)
        if (forest->mTiles.Size() <= 0) {
            EEAIContinent *continent = FindContinent(forest->mContinent);
            if (continent != NULL) {
                continent->FUN_0042c3f3(forest->mNumber);
                mForests[forest->mNumber] = NULL;
                FUN_0042823e(forest);
                delete forest;
            }
        }
    }
}

void EEAIContinentManager::FUN_004288a7(EEUnit *unit, bool isGate)
{
    std::vector<U2DPoint<S32> > tiles;
    if (mAreasByID.size() > 0 && !mUnknown130 && EEWorld::DAT_00918300.mMap != NULL && !unit->FUN_005f3487()
        && (unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate)) {
        FUN_00635629(unit, tiles);
        FUN_00422db6(tiles);
        DAT_00917d00.FUN_004a36f3(true, isGate);
    }
}

EEAIPathSubSector *EEAIContinentManager::FUN_0044f62e(const U2DPoint<S32> &tile) const
{
    return FUN_0042c52f(tile.GetX(), tile.GetY());
}

EEAIPathSector *EEAIContinentManager::FUN_004612ce(EEUnit *unit)
{
    return FUN_00425fd4(U2DPoint<S32>(unit->mTileX, unit->mTileY));
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
EEAIPathArea *(EEAIContinentManager::*gGetArea)(U16) const = &EEAIContinentManager::GetArea;
#endif
