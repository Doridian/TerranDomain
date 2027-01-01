// EEAIAStarPathfindingGoal: a search for a unit that has all of the map.
#ifndef EE_EEAIASTARPATHFINDINGGOAL_H
#define EE_EEAIASTARPATHFINDINGGOAL_H

#include "EEAIAStarGoalBase.h"
#include "EEAIAStarGraphGoalBase.h"
#include "EEAIAStarPathfindingGoalBase.h"
#include "EEAIAStarStorage.h"
#include "EEAIPathGoalModifiers.h"
#include "EEMap.h"
#include "RTSTile.h"

class EEAIAStarPathfindingGoal : public EEAIAStarGoalBase<EEAIAStarStorage, EEMap>, public EEAIAStarPathfindingGoalBase {
public:
    EEAIAStarPathfindingGoal();
    virtual ~EEAIAStarPathfindingGoal();
    virtual void FUN_0041cc0f(EEAIAStarMachineBase *machine);
    virtual bool FUN_0041d3e5();
    virtual void FUN_0041d412();

    void FUN_0041cbfb();                                        // forgets it all
    bool FUN_0041cca8(EEAIAStarNode *node);                     // whether the search ends there
    void FUN_0041cd75(std::vector<U2DPoint<S32> > &way);
    void FUN_0041cdec(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles);
    void FUN_0041ce5f(std::vector<GE3DPoint> &way);
    void FUN_0041cf00(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles);
    U32 FUN_0041cfff(U32 fromX, U32 fromY, U32 x, U32 y);       // what a step costs
    bool FUN_0041d36a(RTSTile *tile, S32 x, S32 y, bool isEnd); // whether the unit can stand there
    bool FUN_0041d4a0(U32 x, U32 y, bool isEnd);                // whether a tile can be entered

    using EEAIAStarPathfindingGoalBase::FUN_004a648d;

    U32 FUN_004a64b5(U32 fromX, U32 fromY, U32 x, U32 y)
    {
        return mModifier == NULL ? FUN_0041cfff(fromX, fromY, x, y) : mModifier->FUN_00414b77(fromX, fromY, x, y);
    }
    bool FUN_00412f15(RTSTile *tile, S32 x, S32 y, bool isEnd)
    {
        return mModifier == NULL ? FUN_0041d36a(tile, x, y, isEnd) : mModifier->FUN_00414b7d(tile, x, y, isEnd);
    }
    bool IsTurnOver(S32 steps) const { return mStepsPerTurn != -1 && steps >= mStepsPerTurn; }      // (our name)
    bool IsOverLimit(S32 steps) const { return mLimit != -1 && steps >= mLimit; }                   // (our name)
    S32 GetEstimate(S32 x, S32 y, S32 toX, S32 toY) const       // (our name)
    {
#ifdef PORT
        if (IsFixed(kFixWaysAreEstimatedWithDiagonals))
            return EstimateWithDiagonals(x - toX, y - toY);
#endif
        return (UMAbs(x - toX) + UMAbs(y - toY)) * 10;
    }
};

ASSERT_SIZE(EEAIAStarPathfindingGoal, 0xa4);

#endif
