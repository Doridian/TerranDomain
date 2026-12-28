#include "EEAIAStarGraphStorage.h"

#include <string.h>

EEAIAStarGraphNode *EEAIAStarGraphStorage::DAT_008cf54c = NULL;
S32 EEAIAStarGraphStorage::DAT_008cf550 = 0;
S32 EEAIAStarGraphStorage::DAT_008cf554 = 0;
S32 EEAIAStarGraphStorage::DAT_008cf558 = 0;
S32 EEAIAStarGraphStorage::DAT_008cf55c = 0;
S32 EEAIAStarGraphStorage::DAT_008cf560 = 0;

void EEAIAStarGraphStorage::FUN_0041a1bd()
{
    EEAIAStarGraphNode *node = DAT_008cf54c;
    while (node != NULL) {
        EEAIAStarGraphNode *old = node;
        node = node->mNext;
        if (old != NULL)
            delete old;
        DAT_008cf560--;
        DAT_008cf55c--;
    }
    DAT_008cf54c = NULL;
    DAT_008cf558 = 0;
    DAT_008cf550 = 0;
    DAT_008cf554 = 0;
}

EEAIAStarGraphStorage::EEAIAStarGraphStorage()
{
    mCount = 0;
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
    mNodes = NULL;
    mHashSize = 27;
    mUnknown38 = 0;
}

EEAIAStarGraphStorage::~EEAIAStarGraphStorage()
{
    FUN_0041a4e1();
    delete[] mStates;
    delete[] mClosedByHash;
    delete[] mOpenByHash;
    delete[] mNodes;
}

void EEAIAStarGraphStorage::FUN_0041a28c(EEAIAStarGraphNode *node)
{
    if (mClosed != NULL)
        mClosed->mPrevious = node;
    node->mNext = mClosed;
    mClosed = node;
    AddState(node, kTileClosed);
}

void EEAIAStarGraphStorage::FUN_0041a2b8(EEAIAStarGraphNode *node)
{
    node->mNext = DAT_008cf54c;
    DAT_008cf54c = node;
    DAT_008cf560++;
    DAT_008cf558++;
}

void EEAIAStarGraphStorage::FUN_0041a2d7(EEAIAStarGraphNode *node)
{
    if (mCheapestLast != NULL && node->mTotal <= mCheapestLast->mTotal) {
        EEAIAStarGraphNode *at = mCheapest;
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
    S32 hash = FUN_0041a380(node->mX, node->mY);
    EEAIAStarGraphNode *first = mOpenByHash[hash];
    if (first != NULL)
        first->mPrevious = node;
    node->mNext = mOpenByHash[hash];
    mOpenByHash[hash] = node;
    AddState(node, kTileOpen);
}

void EEAIAStarGraphStorage::FUN_0041a36e()
{
    FUN_0041a4e1();
    mWayNode = NULL;
    mGoalNode = NULL;
}

S32 EEAIAStarGraphStorage::FUN_0041a380(S32 x, S32 y)
{
    S32 hash = (x << 4) + y;
    S32 high = hash & 0xf0000000;
    if (high != 0)
        hash = (high >> 24) ^ high;
    return hash % mHashSize;
}

bool EEAIAStarGraphStorage::FUN_0041a3a5(U2DPoint<S32> &place, S32 &id)
{
    bool result = false;
    if (mGoalNode != NULL) {
        mWayNode = mGoalNode;
        if (mWayNode->mParent != NULL) {
            result = FUN_0041a49c(place, id);
        } else {
            const EEAIAStarGraphNode *node = mGoalNode;
            place.X() = node->mX;
            place.Y() = node->mY;
            id = mGoalNode->mID;
            result = true;
            mWayNode = NULL;
        }
    } else {
        id = 0;
        place.SetXY(0, 0);
    }
    return result;
}

EEAIAStarGraphNode *EEAIAStarGraphStorage::FUN_0041a3fd(S32 x, S32 y, EEAIPathSubSector *subSector, S32 id)
{
    EEAIAStarGraphNode *node = DAT_008cf54c;
    DAT_008cf550++;
    if (node != NULL) {
        DAT_008cf54c = node->mNext;
        node->mX = x;
        node->mY = y;
        node->mID = id;
        node->mTotal = 0;
        node->mCost = 0;
        node->mEstimate = 0;
        node->mParent = NULL;
        node->mPrevious = NULL;
        node->mNext = NULL;
        node->mSubSector = subSector;
        DAT_008cf560--;
        DAT_008cf554++;
        DAT_008cf558--;
    } else {
        node = new EEAIAStarGraphNode(x, y, id);
        node->mSubSector = subSector;
        DAT_008cf55c++;
    }
    return node;
}

bool EEAIAStarGraphStorage::FUN_0041a49c(U2DPoint<S32> &place, S32 &id)
{
    bool result = false;
    if (mWayNode != NULL) {
        const EEAIAStarGraphNode *node = mWayNode;
        place.X() = node->mX;
        place.Y() = node->mY;
        id = mWayNode->mID;
        mWayNode = mWayNode->mParent;
        result = true;
    } else {
        id = 0;
        place.SetXY(0, 0);
    }
    return result;
}

void EEAIAStarGraphStorage::FUN_0041a4e1()
{
    if (mCurrent != NULL) {
        FUN_0041a2b8(mCurrent);
        mCurrent = NULL;
    }
    if (mClosedByHash != NULL) {
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            EEAIAStarGraphNode *last = mClosedByHash[i];
            if (last != NULL) {
                S32 count = 0;
                for (; last != NULL && last->mNext != NULL; count++)
                    last = last->mNext;
                last->mNext = DAT_008cf54c;
                DAT_008cf54c = mClosedByHash[i];
                DAT_008cf558 += count;
                DAT_008cf560 += count;
                mClosedByHash[i] = NULL;
            }
        }
        delete[] mClosedByHash;
        mClosedByHash = NULL;
    }
    EEAIAStarGraphNode *last = mClosed;
    if (last != NULL) {
        S32 count = 0;
        for (; last != NULL && last->mNext != NULL; count++)
            last = last->mNext;
        last->mNext = DAT_008cf54c;
        DAT_008cf54c = mClosed;
        DAT_008cf558 += count;
        DAT_008cf560 += count;
        mClosed = NULL;
    }
    last = mCheapest;
    if (last != NULL) {
        S32 count = 0;
        for (; last != NULL && last->mNext != NULL; count++)
            last = last->mNext;
        last->mNext = DAT_008cf54c;
        DAT_008cf54c = mCheapest;
        DAT_008cf558 += count;
        DAT_008cf560 += count;
        mCheapest = NULL;
        mCheapestLast = NULL;
    }
    if (mOpenByHash != NULL) {
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            EEAIAStarGraphNode *last = mOpenByHash[i];
            if (last != NULL) {
                S32 count = 0;
                for (; last != NULL && last->mNext != NULL; count++)
                    last = last->mNext;
                last->mNext = DAT_008cf54c;
                DAT_008cf54c = mOpenByHash[i];
                DAT_008cf558 += count;
                DAT_008cf560 += count;
                mOpenByHash[i] = NULL;
            }
        }
        delete[] mOpenByHash;
        mOpenByHash = NULL;
    }
    last = mOpen;
    if (last != NULL) {
        S32 count = 0;
        for (; last != NULL && last->mNext != NULL; count++)
            last = last->mNext;
        last->mNext = DAT_008cf54c;
        DAT_008cf54c = mOpen;
        DAT_008cf558 += count;
        DAT_008cf560 += count;
        mOpen = NULL;
    }
}

bool EEAIAStarGraphStorage::FUN_0041a661(U32 count)
{
    mUnknown38 = mCount;
    mCount = count;
    FUN_0041ac43(count);
    FUN_0041a4e1();
    mClosedByHash = new EEAIAStarGraphNode *[mHashSize];
    mOpenByHash = new EEAIAStarGraphNode *[mHashSize];
    for (S32 i = mHashSize - 1; i >= 0; i--) {
        mClosedByHash[i] = NULL;
        mOpenByHash[i] = NULL;
    }
    return true;
}

void EEAIAStarGraphStorage::FUN_0041a6ba(EEAIAStarGraphNode *node)
{
    S32 hash = FUN_0041a380(node->mX, node->mY);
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
        EEAIAStarGraphNode *at = mCheapest;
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

EEAIAStarGraphNode *EEAIAStarGraphStorage::FUN_0041a7ac(const U2DPoint<S32> &goal)
{
    EEAIAStarGraphNode *closest = NULL;
    S32 least = -1;
    EEAIAStarGraphNode *node;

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
            S32 hash = FUN_0041a380(closest->mX, closest->mY);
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

EEAIAStarGraphNode *EEAIAStarGraphStorage::FUN_0041a8be(const U2DPoint<S32> &goal)
{
    EEAIAStarGraphNode *closest = NULL;
    EEAIAStarGraphNode *node;
    S32 i;
    S32 theLeast = -1;
    S32 least = theLeast;

    for (node = mCheapest; node != NULL; node = node->mNext) {
        S32 distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
        if (least == -1 || distance < least) {
            closest = node;
            least = distance;
        }
    }
    for (node = mOpen; node != NULL; node = node->mNext) {
        const S32 &distance = GetDistance(node->mX, node->mY, goal.GetX(), goal.GetY());
        if (least == -1 || distance < least) {
            closest = node;
            least = distance;
        }
    }
    for (i = mHashSize - 1; i >= 0; i--) {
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
            S32 hash = FUN_0041a380(closest->mX, closest->mY);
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

EEAIAStarGraphNode *EEAIAStarGraphStorage::FUN_0041aa52()
{
    EEAIAStarGraphNode *cheapest[kAStarCheapest];
    EEAIAStarGraphNode *result = NULL;

    if (mCheapest == NULL) {
        S32 most = -1;                              // the dearest of them
        U32 mostTotal = 0;
        S32 seen = 0;
        S32 count = 0;
        for (S32 i = mHashSize - 1; i >= 0; i--) {
            for (EEAIAStarGraphNode *node = mOpenByHash[i]; node != NULL; node = node->mNext) {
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
                EEAIAStarGraphNode *node = cheapest[i];
                if (node->mPrevious != NULL) {
                    node->mPrevious->mNext = node->mNext;
                    if (node->mNext != NULL)
                        node->mNext->mPrevious = node->mPrevious;
                    node->mPrevious = NULL;
                    node->mNext = NULL;
                } else {
                    S32 hash = FUN_0041a380(node->mX, node->mY);
                    mOpenByHash[hash] = node->mNext;
                    if (mOpenByHash[hash] != NULL)
                        mOpenByHash[hash]->mPrevious = NULL;
                    node->mNext = NULL;
                }
                FUN_0041aca8(node);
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
            mNodes[result->mID] = NULL;
        }
    }
    return result;
}

void EEAIAStarGraphStorage::FUN_0041abf2(EEAIAStarGraphNode *node)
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
    mNodes[node->mID] = NULL;
}

void EEAIAStarGraphStorage::FUN_0041ac43(U32 count)
{
    if (mStates == NULL || mNodes == NULL || mUnknown38 != count) {
        delete[] mStates;
        mStates = new unsigned char[count];
        delete[] mNodes;
        mNodes = new EEAIAStarGraphNode *[count];
    }
    memset(mNodes, 0, count * sizeof(EEAIAStarGraphNode *));
    memset(mStates, 0, count);
}

void EEAIAStarGraphStorage::FUN_0041aca8(EEAIAStarGraphNode *node)
{
    EEAIAStarGraphNode *at = mCheapest;
    EEAIAStarGraphNode *last = NULL;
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
