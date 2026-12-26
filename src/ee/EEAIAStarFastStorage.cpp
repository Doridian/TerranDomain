#include "EEAIAStarFastStorage.h"

#include <string.h>

EEAIAStarFastStorage::EEAIAStarFastStorage()
{
    mNodes = NULL;
}

EEAIAStarFastStorage::~EEAIAStarFastStorage()
{
    delete[] mNodes;
}

void EEAIAStarFastStorage::FUN_0041f80b(EEAIAStarNode *node)
{
    if (mClosed != NULL)
        mClosed->mPrevious = node;
    node->mNext = mClosed;
    mClosed = node;
    AddState(node, kTileClosed);
    mNodes[mWidth * node->mX + node->mY] = node;
}

void EEAIAStarFastStorage::FUN_004201e8(EEAIAStarNode *node)
{
    if (node->mPrevious != NULL) {
        node->mPrevious->mNext = node->mNext;
        if (node->mNext != NULL)
            node->mNext->mPrevious = node->mPrevious;
    } else {
        mClosed = node->mNext;
        if (node->mNext != NULL)
            node->mNext->mPrevious = NULL;
    }
    node->mNext = NULL;
    node->mPrevious = NULL;
    RemoveState(node, kTileClosed);
    mNodes[node->mX * mWidth + node->mY] = NULL;
}

void EEAIAStarFastStorage::FUN_00414cae(S32 width, S32 height)
{
    S32 oldWidth = mWidth;
    S32 oldHeight = mHeight;
    mWidth = width;
    mHeight = height;
    if (mStates == NULL || mNodes == NULL || oldWidth != width || oldHeight != height) {
        delete[] mStates;
        mStates = new unsigned char[mHeight * mWidth];
        delete[] mNodes;
        mNodes = new EEAIAStarNode *[mHeight * mWidth];
    }
    memset(mNodes, 0, mHeight * mWidth * sizeof(EEAIAStarNode *));
    memset(mStates, 0, mHeight * mWidth);
}
