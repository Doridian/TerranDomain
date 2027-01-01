// EEAIAStarGraphGoalBase: what any goal of a search over the graph has: where from and
// to, and how long it may take. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARGRAPHGOALBASE_H
#define EE_EEAIASTARGRAPHGOALBASE_H

#include "../common/Fixes.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"

#ifdef PORT
// What a way costs over open ground, by steps of 10 and 14. A little more, so that of ways that cost the same the one that
// is nearer to its end goes on
inline S32 EstimateWithDiagonals(S32 x, S32 y)
{
    S32 width = UMAbs(x);
    S32 height = UMAbs(y);
    S32 estimate = (width + height) * 10 - 6 * (width < height ? width : height);
    return estimate + estimate / 64;
}
#endif

class EEAIAStarGraphMachineBase;

template <class TStorage>
class EEAIAStarGraphGoalBase {
public:
    EEAIAStarGraphGoalBase()
        : mStepsPerTurn(-1), mLimit(-1), mStorage(NULL), mMachine(NULL), mPlayer(0), mIsPartial(false),
          mUnknown31(false), mUnknown32(false), mUnknown33(false), mUnknown34(false), mUnknown35(false) {}
    virtual ~EEAIAStarGraphGoalBase() {}
    virtual bool FUN_004b129f() { return false; }
    virtual void FUN_0054a4c7(EEAIAStarGraphMachineBase *machine) {}
    virtual bool FUN_0041e68c() { return true; }                    // the search starts
    virtual void FUN_0041e7e6(TStorage *storage, EEAIAStarGraphMachineBase *machine)
    {
        mStorage = storage;
        mMachine = machine;
    }

    void FUN_0041e791()                                             // forgets it
    {
        mStart.SetXY(0, 0);
        mGoal.SetXY(0, 0);
        mLimit = -1;
        mStepsPerTurn = -1;
        mStartID = 0;
        mGoalID = 0;
        mPlayer = 0;
        mIsPartial = false;
        mUnknown31 = false;
        mUnknown32 = false;
        mUnknown33 = false;
        mUnknown34 = false;
        mUnknown35 = false;
    }
    // the estimate of a way
    S32 FUN_004a648d(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
    {
        return (UMAbs(from.GetX() - to.GetX()) + UMAbs(from.GetY() - to.GetY())) * 10;
    }

    static S32 GetEstimate(S32 x, S32 y, S32 toX, S32 toY)      // (our name)
    {
#ifdef PORT
        if (IsFixed(kFixWaysAreEstimatedWithDiagonals))
            return EstimateWithDiagonals(x - toX, y - toY);
#endif
        return (UMAbs(x - toX) + UMAbs(y - toY)) * 10;
    }
    bool IsTurnOver(S32 steps) const { return mStepsPerTurn != -1 && steps >= mStepsPerTurn; }      // (our name)
    bool IsOverLimit(S32 steps) const { return mLimit != -1 && steps >= mLimit; }                   // (our name)

    U2DPoint<S32> mStart;               // 4   where from, among the squares
    U2DPoint<S32> mGoal;                // c   where to
    TStorage *mStorage;                 // 14
    EEAIAStarGraphMachineBase *mMachine;        // 18
    U32 mPlayer;                        // 1c  whose gates are open
    S32 mStepsPerTurn;                  // 20  or -1
    S32 mLimit;                         // 24  of steps in all, or -1
    S32 mStartID;                       // 28
    S32 mGoalID;                        // 2c
    bool mIsPartial;                    // 30  no way to it: goes as near as it can
    bool mUnknown31;                    // 31
    bool mUnknown32;                    // 32
    bool mUnknown33;                    // 33
    bool mUnknown34;                    // 34
    bool mUnknown35;                    // 35
};

#endif
