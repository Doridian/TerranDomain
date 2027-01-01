#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "EEAIAStarContinentGoal.h"

#include "EEInfluenceTable.h"
#include "EEWorld.h"
#include "RTSTile.h"


EEAIAStarContinentGoal::EEAIAStarContinentGoal()
    : mCount(0), mKind(0), mNumber(1)
{
}

EEAIAStarContinentGoal::~EEAIAStarContinentGoal()
{
}

void EEAIAStarContinentGoal::FUN_00419a35()
{
    EEAIAStarNode *node;
    ContinentTile found;                                        // (our name)
    found.mKind = mKind;
    found.mNumber = mNumber;
    mTiles.reserve(mCount);
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext) {
        ContinentTile &at = mStorage->GetTile(node->mX, node->mY);
        at.mNumber = found.mNumber;
        at.mKind = found.mKind;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext) {
        ContinentTile &at = mStorage->GetTile(node->mX, node->mY);
        at.mNumber = found.mNumber;
        at.mKind = found.mKind;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

void EEAIAStarContinentGoal::FUN_00419ae0()
{
    EEAIContinent *continent = new EEAIContinent;
    continent->mNumber = mNumber;
    continent->mKind = mKind;
    continent->mType = kAreaContinent;
    continent->FUN_00411242(mTiles);
    continent->FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
    mStorage->mBounds = continent->mHull.GetBounds();
    mCount = 0;
    mTiles.clear();
    mContinents.insert(std::make_pair(mNumber, continent));
    mNumber++;
    mKind = 0;
}

bool EEAIAStarContinentGoal::FUN_0041d4a0(U32 x, U32 y, bool isEnd)
{
    RTSTile *tile = mMap->GetTile(x, y);
    bool result = false;
    if (tile != NULL) {
        bool isOfKind = false;
        if (mKind == kContinentLand)
#ifdef PORT
            isOfKind = tile->mTerrainType != kTerrainDeepWater && tile->mTerrainType != kTerrainCliff
                && tile->mTerrainType != kTerrainSpace;
#else
            isOfKind = tile->mTerrainType != kTerrainDeepWater && tile->mTerrainType != kTerrainCliff;
#endif
#ifdef PORT
        else if (mKind == kContinentSpace)
            isOfKind = tile->mTerrainType == kTerrainSpace;
#endif
        else if (mKind == kContinentWater)
            isOfKind = tile->mTerrainType == kTerrainDeepWater;
        else if (mKind == kContinentCliff)
            isOfKind = tile->mTerrainType == kTerrainCliff;
        else if (mKind == kContinentOutside)
            isOfKind = mMap->IsOnEdge(x, y);
        else if (mKind == 0) {
            switch (tile->mTerrainType) {
            case kTerrainDeepWater:
                mKind = kContinentWater;
                break;
            case kTerrainCliff:
                mKind = kContinentCliff;
                break;
#ifdef PORT
            case kTerrainSpace:
                mKind = kContinentSpace;
                break;
#endif
            default:
                mKind = kContinentLand;
                break;
            }
            if (mMap->IsOnEdge(x, y))
                mKind = kContinentOutside;
            isOfKind = true;
        }
        result = isOfKind && mMap->IsOnEdge(x, y) == (mKind == kContinentOutside);
        if (result)
            mCount++;
    }
    return result;
}
