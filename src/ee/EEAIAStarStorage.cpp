#include "EEAIAStarStorage.h"

#include <string.h>

EEAIAStarNode *EEAIAStarStorage::DAT_008cf564 = NULL;

void EEAIAStarStorage::FUN_0041f759()
{
    EEAIAStarNode *node = DAT_008cf564;
    while (node != NULL) {
        EEAIAStarNode *old = node;
        node = node->mNext;
        if (old != NULL)
            delete old;
    }
    DAT_008cf564 = NULL;
}

EEAIAStarStorage::EEAIAStarStorage()
{
    mWidth = 0;
    mHeight = 0;
    mHasLookedAt = false;
    mCheapest = NULL;
    mClosed = NULL;
    mCurrent = NULL;
    mGoalNode = NULL;
    mOpen = NULL;
    mWayNode = NULL;
    mStates = NULL;
    mClosedByHash = NULL;
    mOpenByHash = NULL;
    mCheapestLast = NULL;
    mHashSize = 53;
}

EEAIAStarStorage::~EEAIAStarStorage()
{
    FUN_0041fac6();
    delete[] mStates;
    delete[] mClosedByHash;
    delete[] mOpenByHash;
}

void EEAIAStarStorage::FUN_0041f80b(EEAIAStarNode *node)
{
    S32 hash = GetHash(node->mX, node->mY);
    if (mClosedByHash[hash] != NULL)
        mClosedByHash[hash]->mPrevious = node;
    node->mNext = mClosedByHash[hash];
    mClosedByHash[hash] = node;
    AddState(node, kTileClosed);
}

void EEAIAStarStorage::FUN_0041f863(EEAIAStarNode *node)
{
    node->mNext = DAT_008cf564;
    DAT_008cf564 = node;
}

void EEAIAStarStorage::FUN_0041f876(EEAIAStarNode *node)
{
    if (mCheapestLast != NULL && node->mTotal <= mCheapestLast->mTotal) {
        EEAIAStarNode *at = mCheapest;
        for (; at != NULL; at = at->mNext) {
            if (node->mTotal > at->mTotal)
                continue;
            if (at->mPrevious != NULL) {
                at->mPrevious->mNext = node;
                node->mNext = at;
                node->mPrevious = at->mPrevious;
                at->mPrevious = node;
            } else {
                node->mNext = at;
                at->mPrevious = node;
                mCheapest = node;
            }
            if (at->mNext == NULL)
                mCheapestLast = at;
            AddState(node, kTileOpen);
            return;
        }
    }
    const S32 &hash = GetHash(node->mX, node->mY);
    EEAIAStarNode *first = mOpenByHash[hash];
    if (first != NULL)
        first->mPrevious = node;
    node->mNext = mOpenByHash[hash];
    mOpenByHash[hash] = node;
    AddState(node, kTileOpen);
}

void EEAIAStarStorage::FUN_0041f91a()
{
    FUN_0041fac6();
    mWayNode = NULL;
    mGoalNode = NULL;
}

EEAIAStarNode *EEAIAStarStorage::FUN_0041f92c(S32 x, S32 y)
{
    EEAIAStarNode *node = NULL;
    if (*GetState(x, y) & kTileClosed) {
        node = mClosedByHash[GetHash(x, y)];
        while (node != NULL && (node->mX != x || node->mY != y))
            node = node->mNext;
    }
    return node;
}

EEAIAStarNode *EEAIAStarStorage::FUN_0041f981(S32 x, S32 y)
{
    EEAIAStarNode *node = NULL;
    if (*GetState(x, y) & kTileOpen) {
        node = mCheapest;
        while (node != NULL && (node->mX != x || node->mY != y))
            node = node->mNext;
        if (node == NULL) {
            node = mOpenByHash[GetHash(x, y)];
            while (node != NULL && (node->mX != x || node->mY != y))
                node = node->mNext;
        }
    }
    return node;
}

bool EEAIAStarStorage::FUN_0041f9f2(S32 &x, S32 &y)
{
    bool result = false;
    if (mGoalNode != NULL) {
        mWayNode = mGoalNode;
        if (mWayNode->mParent) {
            result = FUN_0041fa8b(x, y);
        } else {
            x = mGoalNode->mX;
            U32 theY = mGoalNode->mY;
            y = theY;
            result = true;
            mWayNode = NULL;
        }
    }
    return result;
}

EEAIAStarNode *EEAIAStarStorage::FUN_0041fa30(S32 x, S32 y)
{
    EEAIAStarNode *node = DAT_008cf564;
    if (node != NULL) {
        DAT_008cf564 = node->mNext;
        node->mTotal = 0;
        node->mCost = 0;
        node->mEstimate = 0;
        node->mParent = NULL;
        node->mPrevious = NULL;
        node->mNext = NULL;
        node->mX = x;
        node->mY = y;
    } else {
        node = new EEAIAStarNode(x, y);
    }
    return node;
}

bool EEAIAStarStorage::FUN_0041fa8b(S32 &x, S32 &y)
{
    if (mWayNode != NULL) {
        x = mWayNode->mX;
        y = mWayNode->mY;
        mWayNode = mWayNode->mParent;
        return true;
    }
    x = 0;
    y = 0;
    return false;
}

void EEAIAStarStorage::FUN_0041fac6()
{
    if (mCurrent != NULL) {
        FUN_0041f863(mCurrent);
        mCurrent = NULL;
    }
    if (mClosedByHash != NULL) {
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            EEAIAStarNode *last = mClosedByHash[i];
            if (last != NULL) {
                while (last != NULL && last->mNext != NULL)
                    last = last->mNext;
                last->mNext = DAT_008cf564;
                DAT_008cf564 = mClosedByHash[i];
                mClosedByHash[i] = NULL;
            }
        }
        delete[] mClosedByHash;
        mClosedByHash = NULL;
    }
    EEAIAStarNode *last = mClosed;
    if (last != NULL) {
        while (last != NULL && last->mNext != NULL)
            last = last->mNext;
        last->mNext = DAT_008cf564;
        DAT_008cf564 = mClosed;
        mClosed = NULL;
    }
    last = mCheapest;
    if (last != NULL) {
        while (last != NULL && last->mNext != NULL)
            last = last->mNext;
        last->mNext = DAT_008cf564;
        DAT_008cf564 = mCheapest;
        mCheapest = NULL;
        mCheapestLast = NULL;
    }
    if (mOpenByHash != NULL) {
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            EEAIAStarNode *last = mOpenByHash[i];
            if (last != NULL) {
                while (last != NULL && last->mNext != NULL)
                    last = last->mNext;
                last->mNext = DAT_008cf564;
                DAT_008cf564 = mOpenByHash[i];
                mOpenByHash[i] = NULL;
            }
        }
        delete[] mOpenByHash;
        mOpenByHash = NULL;
    }
    last = mOpen;
    if (last != NULL) {
        while (last != NULL && last->mNext != NULL)
            last = last->mNext;
        last->mNext = DAT_008cf564;
        DAT_008cf564 = mOpen;
        mOpen = NULL;
    }
}

bool EEAIAStarStorage::FUN_0041fbef(S32 width, S32 height)
{
    mWidth = width;
    mHeight = height;
    FUN_0041fac6();
    FUN_00414cae(width, height);
    mClosedByHash = new EEAIAStarNode *[mHashSize];
    mOpenByHash = new EEAIAStarNode *[mHashSize];
    for (S32 i = mHashSize - 1; i >= 0; i--) {
        mClosedByHash[i] = NULL;
        mOpenByHash[i] = NULL;
    }
    return true;
}

void EEAIAStarStorage::FUN_0041fc4e(EEAIAStarNode *node)
{
    S32 hash = GetHash(node->mX, node->mY);
    U32 total = node->mTotal;
    if (node->mPrevious != NULL) {
        node->mPrevious->mNext = node->mNext;
        if (node->mNext != NULL)
            node->mNext->mPrevious = node->mPrevious;
    } else if (mOpenByHash[hash] == node) {
        mOpenByHash[hash] = mOpenByHash[hash]->mNext;
        if (mOpenByHash[hash] != NULL)
            mOpenByHash[hash]->mPrevious = NULL;
    } else if (mCheapest == node) {
        mCheapest = mCheapest->mNext;
        if (mCheapest != NULL)
            mCheapest->mPrevious = NULL;
    }
    if (mCheapestLast == node)
        mCheapestLast = node->mPrevious;
    node->mPrevious = NULL;
    node->mNext = NULL;

    if (mCheapest != NULL && mCheapestLast != NULL && total <= mCheapestLast->mTotal) {
        EEAIAStarNode *at = mCheapest;
        while (at != NULL && total > at->mTotal)
            at = at->mNext;
        if (at != NULL) {
            if (at->mPrevious != NULL) {
                node->mPrevious = at->mPrevious;
                node->mNext = at;
                at->mPrevious->mNext = node;
                at->mPrevious = node;
            } else {
                mCheapest->mPrevious = node;
                node->mNext = mCheapest;
                mCheapest = node;
            }
            if (node->mNext == NULL)
                mCheapestLast = node;
            return;
        }
    }
    if (mOpenByHash[hash] != NULL)
        mOpenByHash[hash]->mPrevious = node;
    node->mNext = mOpenByHash[hash];
    mOpenByHash[hash] = node;
}

// Manhattan distance. (Our name.)
static inline S32 GetDistance(S32 x, S32 y, S32 otherX, S32 otherY)
{
    return UMAbs(x - otherX) + UMAbs(y - otherY);
}

EEAIAStarNode *EEAIAStarStorage::FUN_0041fd53(const U2DPoint<S32> &goal)
{
    EEAIAStarNode *closest = NULL;
    S32 least = -1;
    EEAIAStarNode *node;

    for (node = mClosed; node != NULL; node = node->mNext) {
        S32 distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
        if (least == -1 || distance < least) {
            closest = node;
            least = distance;
        }
    }
    for (S32 i = mHashSize - 1; i >= 0; i--) {
        for (node = mClosedByHash[i]; node != NULL; node = node->mNext) {
            S32 distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
            if (least == -1 || distance < least) {
                closest = node;
                least = distance;
            }
        }
    }
    if (closest != NULL) {
        if (closest->mPrevious != NULL) {
            closest->mPrevious->mNext = closest->mNext;
            if (closest->mNext != NULL)
                closest->mNext->mPrevious = closest->mPrevious;
        } else {
            S32 hash = GetHash(closest->mX, closest->mY);
            if (closest == mClosedByHash[hash])
                mClosedByHash[hash] = closest->mNext;
            else
                mClosed = closest->mNext;
            if (closest->mNext != NULL)
                closest->mNext->mPrevious = NULL;
        }
        closest->mNext = NULL;
        closest->mPrevious = NULL;
        RemoveState(closest, kTileClosed);
    }
    return closest;
}

EEAIAStarNode *EEAIAStarStorage::FUN_0041fe7e(const U2DPoint<S32> &goal)
{
    EEAIAStarNode *closest = NULL;
    S32 least = -1;
    EEAIAStarNode *node;

    for (node = mCheapest; node != NULL; node = node->mNext) {
        const S32 &distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
        if (least == -1 || distance < least) {
            closest = node;
            least = distance;
        }
    }
    for (node = mOpen; node != NULL; node = node->mNext) {
        S32 distance(GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY()));
        if (!(least == -1 || distance < least))
            continue;
        closest = node;
        least = distance;
    }
    for (S32 i = mHashSize - 1; i >= 0; i--) {
        for (node = mOpenByHash[i]; node != NULL; node = node->mNext) {
            S32 distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
            if (least == -1 || distance < least) {
                closest = node;
                least = distance;
            }
        }
    }
    if (closest != NULL) {
        if (closest->mPrevious != NULL) {
            closest->mPrevious->mNext = closest->mNext;
            if (closest->mNext != NULL)
                closest->mNext->mPrevious = closest->mPrevious;
        } else {
            S32 hash = GetHash(closest->mX, closest->mY);
            if (mOpenByHash[hash] == closest) {
                if (closest->mNext != NULL)
                    closest->mNext->mPrevious = NULL;
                mOpenByHash[hash] = closest->mNext;
            } else if (mOpen == closest) {
                if (closest->mNext != NULL)
                    closest->mNext->mPrevious = NULL;
                mOpen = closest->mNext;
            } else if (mCheapest == closest) {
                if (closest->mNext != NULL)
                    closest->mNext->mPrevious = NULL;
                mCheapest = closest->mNext;
                if (mCheapestLast == closest)
                    mCheapest = closest->mPrevious;
            }
        }
        if (mCheapestLast == closest)
            mCheapestLast = closest->mPrevious;
        closest->mNext = NULL;
        closest->mPrevious = NULL;
        RemoveState(closest, kTileOpen);
    }
    return closest;
}

EEAIAStarNode *EEAIAStarStorage::FUN_00420030()
{
    EEAIAStarNode *cheapest[kAStarCheapest];
    EEAIAStarNode *result = NULL;

    if (mCheapest == NULL) {
        S32 most = -1;                              // the dearest of them
        U32 mostTotal = 0;
        S32 seen = 0;
        S32 count = 0;
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            for (EEAIAStarNode *node = mOpenByHash[i]; node != NULL; node = node->mNext) {
                if (seen >= kAStarCheapest) {
                    if (node->mTotal < mostTotal) {
                        cheapest[most] = node;
                        most = 0;
                        for (S32 j = 1; j < kAStarCheapest; j++) {
                            if (cheapest[j]->mTotal > cheapest[most]->mTotal)
                                most = j;
                        }
                        mostTotal = cheapest[most]->mTotal;
                        seen++;
                    }
                } else {
                    if (most != -1) {
                        if (node->mTotal >= cheapest[most]->mTotal) {
                            most = count;
                            mostTotal = node->mTotal;
                        }
                        cheapest[count++] = node;
                    } else {
                        mostTotal = node->mTotal;
                        most = 0;
                        cheapest[0] = node;
                        count = 1;
                    }
                    seen++;
                }
            }
        }
        if (most != -1) {
            for (S32 i = (count > kAStarCheapest ? kAStarCheapest : count) - 1; i >= 0; i--) {
                EEAIAStarNode *node = cheapest[i];
                if (node->mPrevious != NULL) {
                    node->mPrevious->mNext = node->mNext;
                    if (node->mNext != NULL)
                        node->mNext->mPrevious = node->mPrevious;
                    node->mPrevious = NULL;
                    node->mNext = NULL;
                } else {
                    S32 hash = GetHash(node->mX, node->mY);
                    mOpenByHash[hash] = node->mNext;
                    if (mOpenByHash[hash] != NULL)
                        mOpenByHash[hash]->mPrevious = NULL;
                    node->mNext = NULL;
                }
                FUN_00420385(node);
            }
        }
    }
    if (mCheapest != NULL) {
        result = mCheapest;
        mCheapest = result->mNext;
        if (mCheapest != NULL)
            mCheapest->mPrevious = NULL;
        if (mCheapest == NULL)
            mCheapestLast = NULL;
        if (result != NULL) {
            result->mNext = NULL;
            result->mPrevious = NULL;
            RemoveState(result, kTileOpen);
        }
    }
    return result;
}

void EEAIAStarStorage::FUN_004201e8(EEAIAStarNode *node)
{
    S32 hash = GetHash(node->mX, node->mY);
    if (node->mPrevious != NULL) {
        node->mPrevious->mNext = node->mNext;
        if (node->mNext != NULL)
            node->mNext->mPrevious = node->mPrevious;
    } else {
        mClosedByHash[hash] = node->mNext;
        if (node->mNext != NULL)
            node->mNext->mPrevious = NULL;
    }
    node->mNext = NULL;
    node->mPrevious = NULL;
    RemoveState(node, kTileClosed);
}

void EEAIAStarStorage::FUN_00414cae(S32 width, S32 height)
{
    U2DRectangle<S32> lookedAt = mLookedAt;
    S32 oldWidth = mWidth;
    S32 oldHeight = mHeight;

    mWidth = width;
    mHeight = height;
    if (mStates == NULL || oldWidth != width || oldHeight != height) {
        delete[] mStates;
        mStates = new unsigned char[mWidth * mHeight];
    }
    if (!(mHasLookedAt && lookedAt.GetLeft() <= lookedAt.GetRight() && lookedAt.GetTop() <= lookedAt.GetBottom())) {
        memset(mStates, 0, mWidth * mHeight);
    } else {
        S32 top = 0;
        if (lookedAt.GetTop() - 2 >= 0)
            top = lookedAt.GetTop() - 2;
        U32 theLeft = lookedAt.GetLeft();
        S32 lookedLeft = theLeft;
        S32 left = 0;
        if (lookedLeft - 2 >= 0)
            left = lookedAt.GetLeft() - 2;
        S32 right = mWidth - 1 < lookedAt.GetRight() + 2 ? mWidth - 1 : lookedAt.GetRight() + 2;
        S32 bottom = mHeight - 1 < lookedAt.GetBottom() + 2 ? mHeight - 1 : lookedAt.GetBottom() + 2;
        S32 first = mWidth * left + top;
        memset(mStates + first, 0, mWidth * right - first + bottom);
    }
    mHasLookedAt = false;
    mLookedAt.Clear();
}

void EEAIAStarStorage::FUN_0042034e(U32 x, U32 y, bool isPassable)
{
    if (x < (U32)mWidth && y < (U32)mHeight) {
        unsigned char *state = GetState(x, y);
        if (!isPassable)
            *state |= kTileBlocked;
        else
            *state |= kTilePassable;
        FUN_004203df(x, y);
    }
}

void EEAIAStarStorage::FUN_00420385(EEAIAStarNode *node)
{
    EEAIAStarNode *at = mCheapest;
    EEAIAStarNode *last = NULL;
    U32 total = node->mTotal;
    if (at != NULL) {
        while (at != NULL && total > at->mTotal) {
            last = at;
            at = at->mNext;
        }
        if (at != NULL) {
            if (at->mPrevious != NULL) {
                at->mPrevious->mNext = node;
                node->mNext = at;
                node->mPrevious = at->mPrevious;
                at->mPrevious = node;
            } else {
                node->mNext = at;
                at->mPrevious = node;
                mCheapest = node;
            }
        } else {
            node->mPrevious = last;
            last->mNext = node;
            mCheapestLast = node;
        }
    } else {
        mCheapest = node;
        mCheapestLast = node;
    }
}

void EEAIAStarStorage::FUN_004203df(S32 x, S32 y)
{
    if (mLookedAt.GetTop() == 0 && mLookedAt.GetLeft() == 0 && mLookedAt.GetRight() == 0
        && mLookedAt.GetBottom() == 0) {
        mLookedAt.SetTop(y);
        mLookedAt.SetLeft(x);
        mLookedAt.SetBottom(y);
        mLookedAt.SetRight(x);
        mHasLookedAt = true;
    } else {
        U2DPoint<S32> tile;
        tile.SetX(x);
        tile.SetY(y);
        mLookedAt.Extend(tile);
    }
}
