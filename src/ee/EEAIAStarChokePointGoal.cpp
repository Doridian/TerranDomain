#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "EEAIAStarChokePointGoal.h"

#include "ChokePoints.h"
#include "EEAIContinentManager.h"
#include "EEInfluenceTable.h"
#include "EEWorld.h"

#include <algorithm>


EEAIAStarChokePointGoal::EEAIAStarChokePointGoal()
    : mWidth(0), mHeight(0), mCount(0), mNumber(1)
{
}

EEAIAStarChokePointGoal::~EEAIAStarChokePointGoal()
{
}

void EEAIAStarChokePointGoal::FUN_004152ea(EEMap *map, EEAIAStarChokePointStorage *storage, EEAIAStarMachineBase *machine)
{
    EEAIAStarGoalBase<EEAIAStarChokePointStorage, EEMap>::FUN_004152ea(map, storage, machine);
    S32 size = map->GetSize();
    mWidth = size;
    mHeight = size;
}

void EEAIAStarChokePointGoal::FUN_00414e7b()
{
    mTiles.reserve(mCount);
    EEAIAStarNode *node;
    for (node = mStorage->GetClosed(); node != NULL; node = node->mNext) {
        mStorage->GetChokePoint(node->mX, node->mY) = mNumber;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
    for (node = mStorage->GetOpen(); node != NULL; node = node->mNext) {
        mStorage->GetChokePoint(node->mX, node->mY) = mNumber;
        mTiles.push_back(U2DPoint<S32>(node->mX, node->mY));
    }
}

void EEAIAStarChokePointGoal::FUN_00414f0c()
{
    EEAIChokePoint *chokePoint = new EEAIChokePoint;
    chokePoint->mNumber = mNumber;
    chokePoint->mType = kAreaChokePoint;
    chokePoint->FUN_00411242(mTiles);
    chokePoint->FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
    std::sort(mOwners.begin(), mOwners.end());
    std::vector<U32>::iterator last = std::unique(mOwners.begin(), mOwners.end());
    if (last != mOwners.end())
        mOwners.erase(last, mOwners.end());
    chokePoint->FUN_00420522(mOwners);
    if (mTiles.size() > 0)
        chokePoint->mContinent = DAT_00917bc8.FUN_00412f4c(mTiles.front().GetX(), mTiles.front().GetY());
    mStorage->mBounds = chokePoint->mHull.GetBounds();
    mCount = 0;
    mTiles.clear();
    mOwners.clear();
    mChokePoints.insert(std::make_pair(mNumber, chokePoint));
    mNumber++;
}

bool EEAIAStarChokePointGoal::FUN_0041d4a0(S32 x, S32 y, bool isEnd)
{
    bool result = false;
    if (x >= 0 && x < mWidth && y >= 0 && y < mHeight) {
        S32 at = mWidth * x + y;
        if (DAT_008cf570[at] && DAT_008cf568[at] != kObstacle) {
            mCount++;
            result = true;
            mOwners.push_back(DAT_008cf56c[at]);
        }
    }
    return result;
}
