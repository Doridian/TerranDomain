#include "EEAIAStarTerrainStorage.h"

EEAIAStarTerrainStorage::EEAIAStarTerrainStorage()
{
    FUN_004204b6();
}

EEAIAStarTerrainStorage::~EEAIAStarTerrainStorage()
{
}

void EEAIAStarTerrainStorage::FUN_0041f876(EEAIAStarNode *node)
{
    AddState(node, kTileOpen);
    if (mOpen != NULL)
        mOpen->mPrevious = node;
    node->mNext = mOpen;
    mOpen = node;
    mNodes[mWidth * node->mX + node->mY] = node;
}

void EEAIAStarTerrainStorage::FUN_004204b6()
{
    mBounds.SetTop(0);
    mBounds.SetLeft(0);
    mBounds.SetBottom(mHeight - 1);
    mBounds.SetRight(mWidth - 1);
}

EEAIAStarNode *EEAIAStarTerrainStorage::FUN_00420030()
{
    EEAIAStarNode *node = NULL;
    if (mOpen != NULL) {
        node = mOpen;
        mOpen = node->mNext;
        node->mNext = NULL;
        node->mPrevious = NULL;
        RemoveState(node, kTileOpen);
        mNodes[node->mX * mWidth + node->mY] = NULL;
    }
    return node;
}
