#include "EEAIContinent.h"

#include "EEAIContinentManager.h"

#include <algorithm>

EEAIContinent::EEAIContinent()
{
    mKind = 0;
    mNumber = 0;
}

EEAIContinent::~EEAIContinent()
{
}

void EEAIContinent::FUN_00421657(U16 area)
{
    if (!std::binary_search(mAreas.begin(), mAreas.end(), area)) {
        mAreas.push_back(area);
        std::sort(mAreas.begin(), mAreas.end());
    }
}

bool EEAIContinent::FUN_0041143b(EEAIArea *other, U2DPoint<S32> &tile, U2DPoint<S32> &othersTile)
{
    EEAIContinent *continent = dynamic_cast<EEAIContinent *>(other);
    U2DPoint<S32> closest;
    bool result = mShore.size() != 0 && continent != NULL && continent->mShore.size() != 0;
    tile.SetXY(0, 0);
    othersTile.SetXY(0, 0);
    if (continent != NULL) {
        continent->mHull.FUN_00412187();
        if (result) {
            tile = mShore.back();
            othersTile = continent->mHull.GetClosestPoint(tile);
            S32 least = tile.DistanceToSquared(othersTile);
            for (S32 i = mShore.size() - 2; i >= 0; i--) {
                closest = continent->mHull.GetClosestPoint(mShore[i]);
                S32 distance = closest.DistanceToSquared(mShore[i]);
                if (distance < least) {
                    least = distance;
                    tile = mShore[i];
                    othersTile = closest;
                }
            }
        } else
            result = EEAIArea::FUN_0041143b(other, tile, othersTile);
    } else
        result = EEAIArea::FUN_0041143b(other, tile, othersTile);
    return result;
}

EEAIPathArea *EEAIContinent::FUN_0042186b(const U2DPoint<S32> &tile)
{
    EEAIPathArea *result = NULL;
    for (S32 i = mAreas.size() - 1; i >= 0; i--) {
        EEAIPathArea *&at = DAT_00917bc8.mAreas[mAreas[i]];
        EEAIPathArea *area = at;
        if (at != NULL && area->FUN_0040dd2e(tile)) {
            result = area;
            break;
        }
    }
    return result;
}

void EEAIContinent::FUN_004218cb(U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    tiles.reserve(mShore.size());
    for (S32 i = mShore.size() - 1; i >= 0; i--)
        if (area == 0 || DAT_00917bc8.FUN_004264bc(mShore[i].GetX(), mShore[i].GetY(), area))
            tiles.push_back(mShore[i]);
}

#ifdef PORT
#define WHICH which
#else
#define WHICH 1
#endif
// whether one of the areas for ships is at a tile beside the shore's
#define LOOK_BESIDE(dx, dy) \
    if (!isFound) { \
        at.SetXY(mShore[i].GetX() + dx, mShore[i].GetY() + dy); \
        if (DAT_00917bc8.IsOnMap(at.GetX(), at.GetY())) \
            for (S32 j = areas.size() - 1; j >= 0 && !isFound; j--) \
                isFound = areas[j] == DAT_00917bc8.FUN_00425f9f(at, WHICH); \
    }

#ifdef PORT
void EEAIContinent::FUN_00421946(std::vector<U16> &areas, std::vector<U2DPoint<S32> > &tiles, S32 which)
#else
void EEAIContinent::FUN_00421946(std::vector<U16> &areas, std::vector<U2DPoint<S32> > &tiles)
#endif
{
    U2DPoint<S32> at;
    S32 anyCount = 0;
    S32 i;
    tiles.clear();
    for (i = areas.size() - 1; i >= 0; i--)
        if (areas[i] == 0)
            anyCount++;
    if (areas.size() == 0 || anyCount != 0)
        tiles = mShore;
    else
        for (i = mShore.size() - 1; i >= 0; i--) {
            EEAIPathArea *area = DAT_00917bc8.FUN_00425f16(mShore[i]);
            U16 ships;
#ifdef PORT
            ships = 0;
            if (area != NULL)
                ships = which == EEAIContinentManager::kFindSpaceAreas ? DAT_00917bc8.FUN_00425f9f(mShore[i], which)
                                                                       : area->mShipArea;
            if (ships != 0) {
#else
            if (area != NULL && (ships = area->mShipArea) != 0) {
#endif
                for (S32 j = areas.size() - 1; j >= 0; j--)
                    if (ships == areas[j]) {
                        tiles.push_back(mShore[i]);
                        break;
                    }
            } else {
                EEAIContinent *continent = DAT_00917bc8.FUN_0042c4c2(mShore[i]);
                if (continent != NULL && continent->mKind == kContinentLand) {
                    bool isFound = false;
                    LOOK_BESIDE(-1, -1)
                    LOOK_BESIDE(-1, 0)
                    LOOK_BESIDE(-1, 1)
                    LOOK_BESIDE(0, -1)
                    LOOK_BESIDE(0, 1)
                    LOOK_BESIDE(1, -1)
                    LOOK_BESIDE(1, 0)
                    LOOK_BESIDE(1, 1)
                    if (isFound)
                        tiles.push_back(mShore[i]);
                }
            }
        }
}

#ifdef PORT
void EEAIContinent::FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles, S32 which)
#else
void EEAIContinent::FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles)
#endif
{
    std::vector<U16> areas;
    areas.push_back(area);
#ifdef PORT
    FUN_00421946(areas, tiles, which);
#else
    FUN_00421946(areas, tiles);
#endif
}

void EEAIContinent::FUN_0042210b(U16 area)
{
    std::vector<U16>::iterator found = std::lower_bound(mAreas.begin(), mAreas.end(), area);
    if (found != mAreas.end() && *found == area)
        mAreas.erase(found);
}

void EEAIContinent::FUN_0042217c(bool isUnique)
{
    std::vector<U2DPoint<S32> >::iterator theEnd;
    std::sort(mShore.begin(), mShore.end());
    if (isUnique) {
        theEnd = std::unique(mShore.begin(), mShore.end());
        std::vector<U2DPoint<S32> >::iterator &end = theEnd;
        if (end != mShore.end())
            mShore.erase(end, mShore.end());
    }
}

void EEAIContinent::FUN_0042c31b(U32 chokePoint)
{
    mChokePoints.push_back(chokePoint);
    std::sort(mChokePoints.begin(), mChokePoints.end());
}

void EEAIContinent::FUN_0042c361(U16 forest)
{
    mForests.push_back(forest);
    std::sort(mForests.begin(), mForests.end());
}

void EEAIContinent::FUN_0042c3aa(U16 hill)
{
    mHills.push_back(hill);
    std::sort(mHills.begin(), mHills.end());
}

void EEAIContinent::FUN_0042c3f3(U16 forest)
{
    std::vector<U16>::iterator found = std::lower_bound(mForests.begin(), mForests.end(), forest);
    if (found != mForests.end() && *found == forest)
        mForests.erase(found);
}

void EEAIContinent::FUN_0041c402(U16 area)
{
    if (std::find(mLandAreas.begin(), mLandAreas.end(), area) == mLandAreas.end())
        mLandAreas.push_back(area);
}

void EEAIContinent::FUN_0041c463(U16 area)
{
    if (std::find(mShipAreas.begin(), mShipAreas.end(), area) == mShipAreas.end())
        mShipAreas.push_back(area);
}
