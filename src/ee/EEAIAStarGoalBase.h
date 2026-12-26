// EEAIAStarGoalBase: what a search over tiles is for: from where to where, and what its
// ways cost. The search (EEAIAStarMachine) asks its goal about everything; a derived
// class answers with functions that hide those here, or are only there.
#ifndef EE_EEAIASTARGOALBASE_H
#define EE_EEAIASTARGOALBASE_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIAStarMachineBase.h"
#include "EEAIAStarStorage.h"

template <class TStorage, class TMap>
class EEAIAStarGoalBase {
public:
    // whether all steps cost the same, so that a second way to a node is never better (our name)
    enum { kIsUniform = false };

    EEAIAStarGoalBase()
        : mStepsPerTurn(-1), mLimit(-1), mStorage(NULL), mMap(NULL), mMachine(NULL), mIsPartial(false),
          mUnknown29(false), mUnknown2a(false), mUnknown2b(false), mUnknown2c(false), mUnknown2d(false) {}
    virtual ~EEAIAStarGoalBase() {}
    virtual bool FUN_004b129f() { return false; }
    virtual void FUN_0041cc0f(EEAIAStarMachineBase *machine) {}     // the search is over
    virtual bool FUN_0041d3e5() { return true; }                    // it starts
    virtual void FUN_004152ea(TMap *map, TStorage *storage, EEAIAStarMachineBase *machine)
    {
        mMap = map;
        mStorage = storage;
        mMachine = machine;
    }

    void FUN_00429561()                                             // forgets it
    {
        mStart.SetXY(0, 0);
        mGoal.SetXY(0, 0);
        mLimit = -1;
        mStepsPerTurn = -1;
        mIsPartial = false;
        mUnknown29 = false;
        mUnknown2a = false;
        mUnknown2b = false;
        mUnknown2c = false;
        mUnknown2d = false;
    }

    // For a search that only spreads over tiles that belong together, all steps are the same,
    // it ends when there's nothing left, whatever the limits are, and it has no way as its result. Goals for ways hide these.
    void FUN_0041cbfb() { FUN_00429561(); }
    bool FUN_0041cca8(EEAIAStarNode *node) { return node == NULL; }
    void FUN_0041cd75(std::vector<U2DPoint<S32> > &way) {}
    void FUN_0041cdec(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles) {}
    void FUN_0041ce5f(std::vector<GE3DPoint> &way) {}
    void FUN_0041cf00(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles) {}
    S32 FUN_004a648d(const U2DPoint<S32> &from, const U2DPoint<S32> &to) { return 1; }
    U32 FUN_004a64b5(U32 fromX, U32 fromY, U32 x, U32 y) { return 1; }
    S32 GetEstimate(S32 x, S32 y, S32 toX, S32 toY) const { return 1; }                             // (our name)

    bool IsTurnOver(S32 steps) const { return false; }          // a turn is all of it (our names)
    bool IsOverLimit(S32 steps) const { return false; }

    U2DPoint<S32> mStart;               // 4   where from
    U2DPoint<S32> mGoal;                // c   where to
    TStorage *mStorage;                 // 14
    TMap *mMap;                         // 18
    EEAIAStarMachineBase *mMachine;     // 1c
    S32 mStepsPerTurn;                  // 20  or -1
    S32 mLimit;                         // 24  of steps in all, or -1
    bool mIsPartial;                    // 28  no way to it: goes as near as it can
    bool mUnknown29;                    // 29
    bool mUnknown2a;                    // 2a
    bool mUnknown2b;                    // 2b
    bool mUnknown2c;                    // 2c
    bool mUnknown2d;                    // 2d
};

#endif
