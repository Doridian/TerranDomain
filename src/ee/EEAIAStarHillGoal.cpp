#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "EEAIAStarHillGoal.h"

#include "EEAIContinentManager.h"
#include "EEInfluenceTable.h"
#include "EEWorld.h"
#include "RTSTile.h"

#include "../lle/UMath.h"


EEAIAStarHillGoal::EEAIAStarHillGoal()
    : mCount(0), mNumber(1), mContinent(0)
{
}

EEAIAStarHillGoal::~EEAIAStarHillGoal()
{
}

void EEAIAStarHillGoal::FUN_0041ad4a()
{
    HillTile found;                                             // (our name)
    found.mContinent = mContinent;
    found.mNumber = mNumber;
    mTiles.reserve(mCount);
    EEAIAStarNode *node;
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext) {
        HillTile &at = mStorage->GetTile(node->mX, node->mY);
        at.mNumber = found.mNumber;
        at.mContinent = found.mContinent;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext) {
        HillTile &at = mStorage->GetTile(node->mX, node->mY);
        at.mNumber = found.mNumber;
        at.mContinent = found.mContinent;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

void EEAIAStarHillGoal::FUN_0041adf8()
{
    EEAIHill *hill = new EEAIHill;
    hill->mNumber = mNumber;
    hill->mContinent = mContinent;
    hill->mType = kAreaHill;
    hill->FUN_00411242(mTiles);
    hill->FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
    mStorage->mBounds = hill->mHull.GetBounds();
    mCount = 0;
    mTiles.clear();
    mHills.insert(std::make_pair(mNumber, hill));
    mNumber++;
    mContinent = 0;
}

bool EEAIAStarHillGoal::FUN_0041d4a0(U32 x, U32 y, bool isEnd)
{
    RTSTile *tile = mMap->GetTile(x, y);
    bool result = false;
    if (tile != NULL) {
        // how high it is, in halves of the steepest slope
        S32 level = UMFloor(tile->GetHeight() / (mMap->GetMaximumSlope() * 0.5f) + 0.00001f);
        if (tile->mTerrainType != kTerrainCliff && level >= 4) {
            if (mContinent != 0)
                result = DAT_00917bc8.FUN_00412f4c(x, y) == mContinent;
            else {
                mContinent = DAT_00917bc8.FUN_00412f4c(x, y);
                result = true;
            }
            if (result) {
                mCount++;
                mLevels += UMFloor(tile->GetHeight() / (mMap->GetMaximumSlope() * 0.5f) + 0.00001f);
            }
        }
    }
    return result;
}
