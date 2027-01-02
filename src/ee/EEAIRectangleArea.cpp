#include "EEAIRectangleArea.h"

#include "EEAIContinentManager.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../common/Spend.h"

#include <algorithm>
#include <map>

// for std::random_shuffle (our name)
struct RandomIndex {
    S32 operator()(S32 count)                   // ee:0042f2cc
    {
        S32 last = count - 1;
        if (last < 0)
            last = 0;
        return gPhysicsThread->FUN_005531c2(0, last);
    }
};

template <class It>
void FUN_0042f21c(const It &first, const It &last)
{
    RandomIndex random;
    std::random_shuffle(first, last, random);
}

EEAIRectangleArea::EEAIRectangleArea()
{
    mUnknown78 = 0;
    mLandCount = 0;
    mWaterCount = 0;
    mContinent = 0;
    mNumber = 0;
}

U16 EEAIRectangleArea::FUN_0042ee4c()
{
    std::map<U16, S32> counts;
    std::map<U16, S32>::iterator at;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    mLandCount = 0;
    mWaterCount = 0;
#ifdef PORT
    mSpaceCount = 0;
#endif
    for (S32 x = mRectangle.GetLeft(); x <= mRectangle.GetRight(); x++)
        for (S32 y = mRectangle.GetTop(); y <= mRectangle.GetBottom(); y++)
            if (map->FUN_004039ac(x, y) != NULL) {
                EEAIContinent *continent = DAT_00917bc8.GetContinentAt(x, y);
                if (continent != NULL) {
                    if (continent->mKind == kContinentLand)
                        mLandCount++;
                    else if (continent->mKind == kContinentWater)
                        mWaterCount++;
#ifdef PORT
                    else if (continent->mKind == kContinentSpace)
                        mSpaceCount++;
#endif
                    U32 number = continent->mNumber;
                    at = counts.find((U16)number);
                    if (at != counts.end())
                        (*at).second++;
                    else
                        counts.insert(std::pair<U16, S32>(continent->mNumber, 1));
                }
            }
    U16 result = 0;
    // the last with a tile in it: not the one with the most, as the counts suggest
    for (at = counts.begin(); at != counts.end(); ++at)
        if ((*at).second > 0)
            result = (*at).first;
#ifdef PORT
    {
        S32 most = 0;

        for (at = counts.begin(); at != counts.end(); ++at)
            if ((*at).second > most) {
                most = (*at).second;
                result = (*at).first;
            }
    }
#endif
    mContinent = result;
    return result;
}

U2DPoint<S32> EEAIRectangleArea::FUN_0042ef84(U32, U32)
{
    return EEAIArea::FUN_004115b4();
}

U2DPoint<S32> EEAIRectangleArea::FUN_004115b4()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > onMap;
    U2DPoint<S32> result = EEAIArea::FUN_004115b4();
    SPEND(2, tiles.size());
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    if (map != NULL && map->FUN_004039ac(result.GetX(), result.GetY()) == NULL) {
        mTiles.BuildPointList(tiles, 1);
        onMap.reserve(tiles.size());
        for (S32 i = tiles.size() - 1; i >= 0; i--)
            if (map->FUN_004039ac(tiles[i]) != NULL)
                onMap.push_back(tiles[i]);
        if (onMap.size() != 0) {
            FUN_0042f21c(onMap.begin(), onMap.end());
            result = onMap.front();
        }
    }
    return result;
}
