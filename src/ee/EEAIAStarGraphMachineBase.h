// EEAIAStarGraphMachineBase: what any search over the graph has. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARGRAPHMACHINEBASE_H
#define EE_EEAIASTARGRAPHMACHINEBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEAIAStarGraphMachineBase {
public:
    EEAIAStarGraphMachineBase(U32 id, U32 count);
    virtual ~EEAIAStarGraphMachineBase() {}
    virtual void FUN_004a441d() {}                              // forgets the search and its goal
    virtual S32 FUN_004a445c() { return 0; }                    // how many steps it may take in all
    // the way that was found, from its end: the ids of its nodes, and with their places
    virtual void FUN_004a4446(std::vector<S32> &way) = 0;
    virtual void FUN_004a4433(std::vector<U2DPoint<S32> > &places, std::vector<S32> &way) = 0;
    virtual S32 FUN_004a4455() { return 0; }                    // how many it takes in one turn
    virtual void FUN_004a505e() = 0;                            // searches, for a turn
    virtual void FUN_004a4463(S32 limit) {}
    virtual void FUN_004a4470(const U2DPoint<S32> &goal, S32 id) = 0;   // where to
    virtual void FUN_004a448c(S32 stepsPerTurn) {}
    virtual void FUN_004a6553() { mIsRunning = false; }         // stops it
    virtual void FUN_004a4499(const U2DPoint<S32> &start, S32 id) = 0;  // where from

    S32 GetSteps() const { return mSteps; }                     // (our name)
    bool GetIsRunning() const { return mIsRunning; }            // (our name)

    U2DPoint<S32> mTarget;              // 4   the place that estimates are to; at the end where the way ends
    U32 mID;                            // c
    S32 mSteps;                         // 10  nodes it has looked at
    S32 mTurns;                         // 14
    S32 mStepsThisTurn;                 // 18
    S32 mTargetID;                      // 1c  of the node there
    U32 mCount;                         // 20  how many ids there are
    bool mIsRunning;                    // 24  it isn't done, the next turn goes on
};

ASSERT_SIZE(EEAIAStarGraphMachineBase, 0x28);

#endif
