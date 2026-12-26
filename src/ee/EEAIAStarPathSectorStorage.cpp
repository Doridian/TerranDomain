#include "EEAIAStarPathSectorStorage.h"

#include <string.h>

EEAIAStarPathSectorStorage::EEAIAStarPathSectorStorage()
{
    mTileSubSectors = NULL;
}

EEAIAStarPathSectorStorage::~EEAIAStarPathSectorStorage()
{
    delete[] mTileSubSectors;
}

void EEAIAStarPathSectorStorage::FUN_00414cae(S32 width, S32 height)
{
    S32 oldWidth = mWidth;
    S32 oldHeight = mHeight;
    mWidth = width;
    mHeight = height;
    bool isNew = false;
    if (mTileSubSectors == NULL || mStates == NULL || mNodes == NULL || oldWidth != width || oldHeight != height) {
        delete[] mTileSubSectors;
        mTileSubSectors = new U16[mHeight * mWidth];
        memset(mTileSubSectors, 0, mHeight * mWidth * sizeof(U16));
        delete[] mStates;
        mStates = new unsigned char[mHeight * mWidth];
        delete[] mNodes;
        mNodes = new EEAIAStarNode *[mHeight * mWidth];
        isNew = true;
    }
    if (!isNew && mBounds.GetLeft() <= mBounds.GetRight() && mBounds.GetTop() <= mBounds.GetBottom()) {
        mBounds.SetTop(mBounds.GetTop() - 1 < 0 ? 0 : mBounds.GetTop() - 1);
        mBounds.SetLeft(mBounds.GetLeft() - 1 < 0 ? 0 : mBounds.GetLeft() - 1);
        mBounds.SetRight(mWidth - 1 < mBounds.GetRight() + 1 ? mWidth - 1 : mBounds.GetRight() + 1);
        mBounds.SetBottom(mHeight - 1 < mBounds.GetBottom() + 1 ? mHeight - 1 : mBounds.GetBottom() + 1);
        S32 first = mWidth * mBounds.GetLeft() + mBounds.GetTop();
        S32 count = mWidth * mBounds.GetRight() - first + mBounds.GetBottom();
        memset(mNodes + first, 0, count * sizeof(EEAIAStarNode *));
        memset(mStates + first, 0, count);
    } else {
        memset(mNodes, 0, mHeight * mWidth * sizeof(EEAIAStarNode *));
        memset(mStates, 0, mHeight * mWidth);
    }
    mHasLookedAt = false;
    mBounds.Clear();
}
