#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIContinentManager.h"

#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <algorithm>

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

void EEAIContinentManager::FUN_00425834(std::vector<EEAIChokePoint *> &chokePoints, U16 number, bool isCleared) const
{
    const EEAIContinent *continent = FUN_0042c48a(number);
    mChokePoints.size(), mChokePoints.size(), mChokePoints.size(), mChokePoints.size(), mChokePoints.size(), mChokePoints.size();         // no code, but less is inlined after it (docs/DECOMPILING.md)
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
    mContinents.size(), mContinents.size(), mContinents.size(), mContinents.size();         // no code, but less is inlined after it (docs/DECOMPILING.md)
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

EEAIContinent *EEAIContinentManager::FUN_00426168(unsigned char kind, URandom &random)
{
    std::vector<EEAIContinent *> continents;
    EEAIContinent *result = NULL;
    for (S32 i = mContinents.size() - 1; i >= 0; i--)
        if (mContinents[i] != NULL
            && (kind == 0 && mContinents[i]->mKind != kContinentOutside || mContinents[i]->mKind == kind)) {
            EEAIContinent *continent = mContinents[i];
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
    around.size(), around.size(), around.size(), around.size(), around.size(), around.size();         // no code, but less is inlined after it (docs/DECOMPILING.md)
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

EEAIContinent *EEAIContinentManager::FUN_0042c49a(EEUnit *unit) const
{
    return IsOnMap(unit->mTileX, unit->mTileY) ? FUN_0041c537(unit->mTileX, unit->mTileY) : NULL;
}

EEAIContinent *EEAIContinentManager::FUN_0042c4c2(const U2DPoint<S32> &tile) const
{
    return FUN_0041c537(tile.GetX(), tile.GetY());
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
