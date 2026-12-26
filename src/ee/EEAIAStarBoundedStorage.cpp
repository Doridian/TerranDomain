#include "EEAIAStarBoundedStorage.h"

#include <string.h>

EEAIAStarBoundedStorage::EEAIAStarBoundedStorage()
{
}

EEAIAStarBoundedStorage::~EEAIAStarBoundedStorage()
{
}

void EEAIAStarBoundedStorage::FUN_00414cae(S32 width, S32 height)
{
    U2DRectangle<S32> used = mLookedAt;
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
    // the new grids aren't cleared outside of what the old ones had used
    if (mHasLookedAt && used.GetLeft() <= used.GetRight() && used.GetTop() <= used.GetBottom()) {
        S32 top = used.GetTop() - 2 < 0 ? 0 : used.GetTop() - 2;
        S32 left = used.GetLeft() - 2 < 0 ? 0 : used.GetLeft() - 2;
        S32 right = mWidth - 1 < used.GetRight() + 2 ? mWidth - 1 : used.GetRight() + 2;
        S32 bottom = mHeight - 1 < used.GetBottom() + 2 ? mHeight - 1 : used.GetBottom() + 2;
        S32 first = mWidth * left + top;
        S32 count = mWidth * right - first + bottom;
        memset(mNodes + first, 0, count * sizeof(EEAIAStarNode *));
        memset(mStates + first, 0, count);
    } else {
        memset(mNodes, 0, mHeight * mWidth * sizeof(EEAIAStarNode *));
        memset(mStates, 0, mHeight * mWidth);
    }
    mHasLookedAt = false;
    mLookedAt.Clear();
}
