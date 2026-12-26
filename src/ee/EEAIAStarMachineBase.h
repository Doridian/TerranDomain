// EEAIAStarMachineBase: a search over tiles, as those who use it see it. Which one it is
// (EEAIAStarMachine) depends on what is searched for. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARMACHINEBASE_H
#define EE_EEAIASTARMACHINEBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEAIAStarMachineBase {
public:
    EEAIAStarMachineBase(U32 id);
    virtual ~EEAIAStarMachineBase() {}
    virtual void FUN_004a431b() {}                              // forgets the search and its goal
    virtual S32 FUN_004a4380() { return 0; }                    // how many steps it may take in all
    // the way that was found, from its end: as places, and as tiles; the second ones
    // also give the tiles that were looked at
    virtual void FUN_004a4366(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles) = 0;
    virtual void FUN_004a4357(std::vector<GE3DPoint> &way) = 0;
    virtual void FUN_004a4348(std::vector<U2DPoint<S32> > &way) = 0;
    virtual void FUN_004a4335(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles) = 0;
    virtual S32 FUN_004a4379() { return 0; }                    // how many it takes in one turn
    virtual void FUN_004a4fe1() = 0;                            // searches, for a turn
    virtual void FUN_004a4387(S32 limit) {}
    virtual void FUN_004a43a5(const U2DPoint<S32> &goal) = 0;   // where to
    virtual void FUN_004a4394(S32 x, S32 y) = 0;
    virtual void FUN_004a43b7(S32 stepsPerTurn) {}
    virtual void FUN_00421527() { mIsRunning = false; }         // stops it
    virtual void FUN_004a43d5(const U2DPoint<S32> &start) = 0;  // where from
    virtual void FUN_004a43c4(S32 x, S32 y) = 0;

    void SetNoCorners(bool noCorners) { mNoCorners = noCorners; }   // (our name)
    U32 GetID() const { return mID; }                           // (our name)
    S32 GetSteps() const { return mSteps; }                     // (our name)
    bool GetIsRunning() const { return mIsRunning; }            // (our name)

    U2DPoint<S32> mTarget;              // 4   the tile that estimates are to; at the end where the way ends
    U32 mID;                            // c
    S32 mSteps;                         // 10  nodes it has looked at
    S32 mTurns;                         // 14
    S32 mStepsThisTurn;                 // 18
    bool mNoCorners;                    // 1c  goes diagonally only next to a tile that can be entered
    bool mIsRunning;                    // 1d  it isn't done, the next turn goes on
};

ASSERT_SIZE(EEAIAStarMachineBase, 0x20);

#endif
