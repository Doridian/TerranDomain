// EEAIAStarBoundedPathGoal: a search for a unit that stays in a rectangle, for the short
// ways around what's in the way.
#ifndef EE_EEAIASTARBOUNDEDPATHGOAL_H
#define EE_EEAIASTARBOUNDEDPATHGOAL_H

#include "EEAIAStarBoundedStorage.h"
#include "EEAIAStarGoalBase.h"
#include "EEAIAStarPathfindingGoalBase.h"
#include "EEAIPathGoalModifiers.h"
#include "EEMap.h"
#include "RTSTile.h"

class EEAIAStarBoundedPathGoal : public EEAIAStarGoalBase<EEAIAStarBoundedStorage, EEMap>, public EEAIAStarPathfindingGoalBase {
public:
    EEAIAStarBoundedPathGoal();
    virtual ~EEAIAStarBoundedPathGoal();
    virtual void FUN_0041cc0f(EEAIAStarMachineBase *machine);
    virtual bool FUN_0041d3e5();
    virtual void FUN_0041cf00(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles);
    virtual void FUN_0041ce5f(std::vector<GE3DPoint> &way);
    virtual void FUN_0041cd75(std::vector<U2DPoint<S32> > &way);
    virtual void FUN_0041cdec(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles);
    virtual void FUN_0041d5dd();
    virtual void FUN_0041d662(EEAIPathGoalModifierBase *modifier);
    virtual void FUN_0041d412();

    void FUN_0041cbfb();                                        // forgets it all
    bool FUN_0041cca8(EEAIAStarNode *node);                     // whether the search ends there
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
    bool IsOverLimit(S32 steps) const { return mLimit != -1 && steps >= mLimit; }                   // (our name)
    S32 GetEstimate(S32 x, S32 y, S32 toX, S32 toY) const       // (our name)
    {
        return (UMAbs(x - toX) + UMAbs(y - toY)) * 10;
    }
    bool IsTurnOver(S32) const { return false; }                // its searches are done in one turn (our name)

    U2DRectangle<S32> mBounds;                          // a4
    EEAIBoundedPathGoalModifierBase *mBoundedModifier;  // b4  mModifier
    bool mIsLarge;                                      // b8  the bounds are more than 20 tiles both ways
};

ASSERT_SIZE(EEAIAStarBoundedPathGoal, 0xbc);

#endif
