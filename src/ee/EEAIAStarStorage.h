// EEAIAStarStorage: the open and the closed nodes of a search over tiles.
//
// Nodes are kept by a hash of their tile, in lists of which the newest is first. Taking
// the cheapest open one would mean to look at all of them. So when it's needed, the 15
// cheapest go into a list in order, mCheapest, and are used from there; new ones that
// are cheaper than its last go in there too. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARSTORAGE_H
#define EE_EEAIASTARSTORAGE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"

struct EEAIAStarNode {
    EEAIAStarNode(S32 x, S32 y)
        : mParent(NULL), mNext(NULL), mPrevious(NULL), mTotal(0), mCost(0), mEstimate(0), mX(x), mY(y) {}

    EEAIAStarNode *mParent;             // 0   the one it's reached from
    EEAIAStarNode *mNext;               // 4   of its list
    EEAIAStarNode *mPrevious;           // 8
    U32 mTotal;                         // c   mCost + mEstimate
    U32 mCost;                          // 10  of the way to it
    U32 mEstimate;                      // 14  of the way from it to the goal
    S32 mX;                             // 18  its tile
    S32 mY;                             // 1c
};

ASSERT_SIZE(EEAIAStarNode, 0x20);

// What is known of a tile, in EEAIAStarStorage::mStates.
enum EEAIAStarTileState {
    kTilePassable = 1,                  // looked at, and it can be entered
    kTileBlocked = 2,                   // looked at, and it can't
    kTileOpen = 4,
    kTileClosed = 8
};

const S32 kAStarCheapest = 15;

class EEAIAStarStorage {
public:
    EEAIAStarStorage();
    virtual ~EEAIAStarStorage();
    virtual void FUN_0041f91a();                    // frees the nodes and forgets the way
    virtual void FUN_006048ab(S32) {}
    virtual bool FUN_0041fbef(S32 width, S32 height);   // starts a search on a map of that size
    virtual void FUN_00414cae(S32 width, S32 height);   // makes the grids, or clears them

    static void FUN_0041f863(EEAIAStarNode *node);  // frees a node
    static void FUN_0041f759();                     // frees the memory of all

    void FUN_0041f80b(EEAIAStarNode *node);         // adds a closed node
    void FUN_0041f876(EEAIAStarNode *node);         // adds an open one
    EEAIAStarNode *FUN_0041f92c(S32 x, S32 y);      // the closed node of a tile, or NULL
    EEAIAStarNode *FUN_0041f981(S32 x, S32 y);      // the open one
    bool FUN_0041f9f2(S32 &x, S32 &y);              // the way's last tile
    EEAIAStarNode *FUN_0041fa30(S32 x, S32 y);      // makes a node
    bool FUN_0041fa8b(S32 &x, S32 &y);              // the one before it, till it's false
    void FUN_0041fac6();                            // frees the nodes
    void FUN_0041fc4e(EEAIAStarNode *node);         // an open node's cost is another
    EEAIAStarNode *FUN_0041fd53(const U2DPoint<S32> &goal);     // takes the closed node that's nearest to it
    EEAIAStarNode *FUN_0041fe7e(const U2DPoint<S32> &goal);     // the open one
    EEAIAStarNode *FUN_00420030();                  // takes the cheapest open node, or NULL
    void FUN_004201e8(EEAIAStarNode *node);         // takes a closed node out
    void FUN_0042034e(U32 x, U32 y, bool isPassable);
    void FUN_004203df(S32 x, S32 y);                // a tile was looked at
    void FUN_00420385(EEAIAStarNode *node);         // into mCheapest

    EEAIAStarNode *GetCurrent() const { return mCurrent; }      // (all our names)
    EEAIAStarNode *GetCheapest() const { return mCheapest; }
    EEAIAStarNode *GetClosed() const { return mClosed; }
    EEAIAStarNode *GetOpen() const { return mOpen; }
    S32 GetHashSize() const { return mHashSize; }
    EEAIAStarNode *GetClosedOf(S32 hash) const { return mClosedByHash[hash]; }
    EEAIAStarNode *GetOpenOf(S32 hash) const { return mOpenByHash[hash]; }
    S32 GetHash(S32 x, S32 y) const                 // (our name)
    {
        S32 hash = (x << 4) + y;
        S32 high = hash & 0xf0000000;
        if (high != 0)
            hash = (high >> 24) ^ high;
        return hash % mHashSize;
    }
    unsigned char *GetState(S32 x, S32 y) const { return mStates + mWidth * x + y; }    // (our name)
    S32 GetWidth() const { return mWidth; }         // (our names)
    S32 GetHeight() const { return mHeight; }
    void ForgetLookedAt() { mHasLookedAt = false; } // the states stay as they are (our name)
    void AddState(const EEAIAStarNode *node, unsigned char state)       // (our name)
    {
        unsigned char *at = mStates + node->mX * mWidth + node->mY;
        *at |= state;
    }
    void RemoveState(const EEAIAStarNode *node, unsigned char state)    // (our name)
    {
        unsigned char *at = mStates + node->mX * mWidth + node->mY;
        *at &= ~state;
    }

protected:
    static EEAIAStarNode *DAT_008cf564;             // free nodes

    U2DRectangle<S32> mLookedAt;                    // 4   the tiles that have a state
    EEAIAStarNode **mClosedByHash;                  // 14
    EEAIAStarNode **mOpenByHash;                    // 18
    EEAIAStarNode *mClosed;                         // 1c  those of EEAIAStarFastStorage
    EEAIAStarNode *mOpen;                           // 20  those of EEAIAStarTerrainStorage
    EEAIAStarNode *mCheapest;                       // 24  open nodes too, the cheapest first
    EEAIAStarNode *mCheapestLast;                   // 28
    EEAIAStarNode *mGoalNode;                       // 2c  the end of the way that was found
    EEAIAStarNode *mWayNode;                        // 30  where FUN_0041fa8b is
    EEAIAStarNode *mCurrent;                        // 34  what the search goes on from
    unsigned char *mStates;                         // 38  of each tile, EEAIAStarTileState
    S32 mWidth;                                     // 3c
    S32 mHeight;                                    // 40
    S32 mHashSize;                                  // 44  53
    bool mHasLookedAt;                              // 48  is there something in mLookedAt
};

ASSERT_SIZE(EEAIAStarStorage, 0x4c);

#endif
