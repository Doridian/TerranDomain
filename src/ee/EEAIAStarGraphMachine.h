// EEAIAStarGraphMachine: a search over the graph, A* as EEAIAStarMachine does it over
// tiles: the storage holds its nodes, the goal says what they cost and where it ends.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARGRAPHMACHINE_H
#define EE_EEAIASTARGRAPHMACHINE_H

#include "EEAIAStarGraphMachineBase.h"
#include "EEAIAStarGraphStorage.h"

// no code, but less is inlined after it (docs/DECOMPILING.md)
#define SPEND_4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND_16(items) SPEND_4(items), SPEND_4(items), SPEND_4(items), SPEND_4(items)

template <class TStorage, class TGoal, class TNode>
class EEAIAStarGraphMachine : public EEAIAStarGraphMachineBase, public TStorage {
public:
    EEAIAStarGraphMachine(U32 id, U32 count) : EEAIAStarGraphMachineBase(id, count) {}
    virtual ~EEAIAStarGraphMachine() {}
    virtual void FUN_004a441d()
    {
        FUN_0041a36e();
        mGoal.FUN_0041e791();
    }
    virtual S32 FUN_004a445c() { return mGoal.mLimit; }
    virtual void FUN_004a4446(std::vector<S32> &way) { mGoal.FUN_0041e421(way); }
    virtual void FUN_004a4433(std::vector<U2DPoint<S32> > &places, std::vector<S32> &way)
    {
        mGoal.FUN_0041e48d(places, way);
    }
    virtual S32 FUN_004a4455() { return mGoal.mStepsPerTurn; }
    virtual void FUN_004a505e();
    virtual void FUN_004a4463(S32 limit) { mGoal.mLimit = limit; }
    virtual void FUN_004a4470(const U2DPoint<S32> &goal, S32 id)
    {
        mGoal.mGoal = goal;
        mGoal.mGoalID = id;
    }
    virtual void FUN_004a448c(S32 stepsPerTurn) { mGoal.mStepsPerTurn = stepsPerTurn; }
    virtual void FUN_004a4499(const U2DPoint<S32> &start, S32 id)
    {
        mGoal.mStart = start;
        mGoal.mStartID = id;
    }

    TGoal &GetGoal() { return mGoal; }                          // (our name)

protected:
    bool FUN_004a578b();                                        // starts
    // whether there's a step to a neighbour (our name)
    bool CanStep(TNode *to, TNode *from) { return from->GetID() != -1 && mGoal.FUN_004a65e4(to, from); }
    void FUN_004a5807();                                        // goes on till it's done or the turn is over
    bool FUN_004a5f68();                                        // there's no way: goes to the nearest node
    void FUN_004a5fd0(EEAIAStarGraphNode *from, TNode *to);     // a step
    EEAIAStarGraphNode *FUN_004a6380();                         // the node that is nearest to the target

    TGoal mGoal;
};

template <class TStorage, class TGoal, class TNode>
void EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a505e()
{
    if (!mIsRunning) {
        mTurns = 0;
        mSteps = 0;
        FUN_0041a661(EEAIAStarGraphMachineBase::mCount);
        mGoal.FUN_0041e7e6(this, this);
        mGoal.FUN_0041e68c();
        FUN_004a578b();
        FUN_004a5807();
    } else {
        FUN_004a5807();
    }
}

template <class TStorage, class TGoal, class TNode>
bool EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a578b()
{
    mTarget = mGoal.mGoal;
    mTargetID = mGoal.mGoalSubSector->mID;
    mCurrent = FUN_0041a3fd(mGoal.mStart.GetX(), mGoal.mStart.GetY(), mGoal.mStartSubSector, mGoal.mStartSubSector->GetID());
    mCurrent->mCost = 0;
    mCurrent->mEstimate = mGoal.FUN_004a648d(mGoal.mStart, mTarget);
    mCurrent->mTotal = mCurrent->mEstimate + mCurrent->mCost;
    FUN_0041a2d7(mCurrent);
    return true;
}

template <class TStorage, class TGoal, class TNode>
void EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a5807()
{
    mStepsThisTurn = 0;
    mTurns++;
    mSteps++;
    mCurrent = FUN_0041aa52();
    while (!mGoal.FUN_0041e3c0(mCurrent)) {
        TNode *at = mCurrent->mSubSector;
        if (at->FUN_004a65a9() > 0) {
            for (S32 i = at->mNeighbours.size() - 1; i >= 0; i--) {
                if (CanStep(at->GetNeighbour(i), at))
                    FUN_004a5fd0(mCurrent, at->GetNeighbour(i));
            }
        }
        FUN_0041a28c(mCurrent);
        if (!mGoal.IsTurnOver(mStepsThisTurn)) {
            if (mGoal.IsOverLimit(mSteps)) {
                mCurrent = NULL;
                break;
            }
        } else {
            mCurrent = NULL;
            mIsRunning = true;
            goto turnIsOver;
        }
        mStepsThisTurn++;
        mSteps++;
        mCurrent = FUN_0041aa52();
    }
    mIsRunning = false;

turnIsOver:
    if (!mIsRunning)
        mGoal.FUN_0041e318(this);
    if (mGoal.mIsPartial) {
        if (mCurrent != NULL) {
            FUN_0041a28c(mCurrent);
            mCurrent = NULL;
        }
        FUN_004a5f68();
    } else if (!mIsRunning && mCurrent != NULL) {
        mGoalNode = mCurrent;
    } else {
        mCurrent = NULL;
    }
}

template <class TStorage, class TGoal, class TNode>
bool EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a5f68()
{
    mGoalNode = NULL;
    EEAIAStarGraphNode *node = FUN_004a6380();
    if (node != NULL) {
        mTarget.SetX(node->mX);
        mTarget.SetY(node->mY);
        mGoalNode = node;
        mCurrent = node;
        mTargetID = node->mID;
    } else {
        TNode *start = mGoal.mStartSubSector;
        S32 y = mGoal.mStart.GetY();
        S32 x = mGoal.mStart.GetX();
        mCurrent = FUN_0041a3fd(x, y, start, -1);
        mCurrent->mCost = 0;
        mCurrent->mEstimate = 1;
        mCurrent->mTotal = 1;
        mGoalNode = mCurrent;
    }
    mIsRunning = false;
    return true;
}

template <class TStorage, class TGoal, class TNode>
void EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a5fd0(EEAIAStarGraphNode *from, TNode *to)
{
    U2DPoint<S32> place = to->mSector->mPlace;
    SPEND_16(to->mNeighbours), SPEND_16(to->mNeighbours);
    S32 id = to->mID;
    U32 cost = from->mCost + mGoal.FUN_004a65bc(from, to);
    EEAIAStarGraphNode *open = FUN_004a6575(id);
    EEAIAStarGraphNode *closed = FUN_004a658f(id);

    if (open != NULL && open->mCost <= cost)
        return;
    if (closed != NULL) {
        if (closed->mCost <= cost)
            return;
        FUN_0041abf2(closed);
        FUN_0041a2b8(closed);
    }
    if (open == NULL) {
        EEAIAStarGraphNode *node = FUN_0041a3fd(place.GetX(), place.GetY(), to, id);
        node->mParent = from;
        node->mCost = cost;
        node->mEstimate = mGoal.GetEstimate(node->mX, node->mY, mTarget.GetX(), mTarget.GetY());
        node->mTotal = node->mEstimate + cost;
        FUN_0041a2d7(node);
    } else {
        open->mParent = from;
        open->mCost = cost;
        if (open->mTotal != open->mEstimate + cost) {
            open->mTotal = open->mEstimate + cost;
            FUN_0041a6ba(open);
        }
    }
}

template <class TStorage, class TGoal, class TNode>
EEAIAStarGraphNode *EEAIAStarGraphMachine<TStorage, TGoal, TNode>::FUN_004a6380()
{
    EEAIAStarGraphNode *open = FUN_0041a8be(mTarget);
    EEAIAStarGraphNode *closed = FUN_0041a7ac(mTarget);
    if (open != NULL) {
        if (closed != NULL) {
            if (open->mTotal <= closed->mTotal) {
                FUN_0041a28c(closed);
            } else {
                FUN_0041a2d7(open);
                open = closed;
            }
        }
    } else {
        open = closed;
    }
    return open;
}

#undef SPEND_16
#undef SPEND_4

#endif
