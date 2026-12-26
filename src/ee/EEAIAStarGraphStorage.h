// EEAIAStarGraphStorage: EEAIAStarStorage's counterpart for a search over the graph of
// subsectors (EEAIPathSubSector). Its nodes go by the id of their subsector, for which it
// has the state and the node itself; their places are those of the squares the subsectors
// are in. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARGRAPHSTORAGE_H
#define EE_EEAIASTARGRAPHSTORAGE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIAStarStorage.h"

class EEAIPathSubSector;

struct EEAIAStarGraphNode {
    EEAIAStarGraphNode(S32 x, S32 y, S32 id)
        : mParent(NULL), mNext(NULL), mPrevious(NULL), mID(id), mTotal(0), mCost(0), mEstimate(0), mX(x), mY(y) {}

    EEAIPathSubSector *mSubSector;      // 0
    EEAIAStarGraphNode *mParent;        // 4   the one it's reached from
    EEAIAStarGraphNode *mNext;          // 8   of its list
    EEAIAStarGraphNode *mPrevious;      // c
    S32 mID;                            // 10  the subsector's
    U32 mTotal;                         // 14  mCost + mEstimate
    U32 mCost;                          // 18  of the way to it
    U32 mEstimate;                      // 1c  of the way from it to the goal
    S32 mX;                             // 20  its square's place among the squares
    S32 mY;                             // 24
};

ASSERT_SIZE(EEAIAStarGraphNode, 0x28);

class EEAIAStarGraphStorage {
public:
    EEAIAStarGraphStorage();
    virtual ~EEAIAStarGraphStorage();
    virtual void FUN_0041a36e();                    // frees the nodes and forgets the way
    virtual void FUN_006048ab(S32) {}
    virtual bool FUN_0041a661(U32 count);           // starts a search with so many ids
    virtual void FUN_0041ac43(U32 count);           // makes the tables by id, or clears them

    static void FUN_0041a2b8(EEAIAStarGraphNode *node);     // frees a node
    static void FUN_0041a1bd();                     // frees the memory of all

    void FUN_0041a28c(EEAIAStarGraphNode *node);    // adds a closed node
    void FUN_0041a2d7(EEAIAStarGraphNode *node);    // adds an open one
    S32 FUN_0041a380(S32 x, S32 y);                 // the hash of a place
    bool FUN_0041a3a5(U2DPoint<S32> &place, S32 &id);       // the way's last node
    EEAIAStarGraphNode *FUN_0041a3fd(S32 x, S32 y, EEAIPathSubSector *subSector, S32 id);   // makes a node
    bool FUN_0041a49c(U2DPoint<S32> &place, S32 &id);       // the one before it, till it's false
    void FUN_0041a4e1();                            // frees the nodes
    void FUN_0041a6ba(EEAIAStarGraphNode *node);    // an open node's cost is another
    EEAIAStarGraphNode *FUN_0041a7ac(const U2DPoint<S32> &goal);    // takes the closed node that's nearest to it
    EEAIAStarGraphNode *FUN_0041a8be(const U2DPoint<S32> &goal);    // the open one
    EEAIAStarGraphNode *FUN_0041aa52();             // takes the cheapest open node, or NULL
    void FUN_0041abf2(EEAIAStarGraphNode *node);    // takes a closed node out
    void FUN_0041aca8(EEAIAStarGraphNode *node);    // into mCheapest

    EEAIAStarGraphNode *FUN_004a6575(S32 id) const  // the open node of a subsector, or NULL
    {
        return mStates[id] & kTileOpen ? mNodes[id] : NULL;
    }
    EEAIAStarGraphNode *FUN_004a658f(S32 id) const  // the closed one
    {
        return mStates[id] & kTileClosed ? mNodes[id] : NULL;
    }
    EEAIAStarGraphNode *GetCurrent() const { return mCurrent; }     // (all our names)
    EEAIAStarGraphNode *GetCheapest() const { return mCheapest; }
    EEAIAStarGraphNode *GetOpen() const { return mOpen; }
    U32 GetCount() const { return mCount; }
    S32 GetHashSize() const { return mHashSize; }
    EEAIAStarGraphNode *GetOpenOf(S32 hash) const { return mOpenByHash[hash]; }
    void AddState(EEAIAStarGraphNode *node, unsigned char state)
    {
        unsigned char *at = mStates + node->mID;
        *at |= state;
        mNodes[node->mID] = node;
    }
    void RemoveState(const EEAIAStarGraphNode *node, unsigned char state) 
    {
        unsigned char *at = mStates + node->mID;
        *at &= ~state;
    }

protected:
    static EEAIAStarGraphNode *DAT_008cf54c;        // free nodes
    static S32 DAT_008cf550;                        // how many were asked for
    static S32 DAT_008cf554;                        // of which so many were free ones
    static S32 DAT_008cf558;
    static S32 DAT_008cf55c;                        // how many there are
    static S32 DAT_008cf560;                        // and how many are free

    EEAIAStarGraphNode **mClosedByHash;             // 4   never used
    EEAIAStarGraphNode **mOpenByHash;               // 8
    EEAIAStarGraphNode *mClosed;                    // c
    EEAIAStarGraphNode *mOpen;                      // 10  never used
    EEAIAStarGraphNode *mCheapest;                  // 14  open nodes too, the cheapest first
    EEAIAStarGraphNode *mCheapestLast;              // 18
    EEAIAStarGraphNode *mGoalNode;                  // 1c  the end of the way that was found
    EEAIAStarGraphNode *mWayNode;                   // 20  where FUN_0041a49c is
    EEAIAStarGraphNode *mCurrent;                   // 24  what the search goes on from
    unsigned char *mStates;                         // 28  of each id, EEAIAStarTileState
    EEAIAStarGraphNode **mNodes;                    // 2c  of each id
    U32 mCount;                                     // 30  of ids
    S32 mHashSize;                                  // 34  27
    U32 mUnknown38;                                 // 38  mCount in the search before
};

ASSERT_SIZE(EEAIAStarGraphStorage, 0x3c);

#endif
