// EEAIAStarMachine: the search over tiles itself, A*. TStorage keeps the nodes, TGoal
// says where to, what can be entered and what a step costs. docs/PATHFINDING.md.
//
// A step takes the cheapest open node, looks at the eight tiles around it, in the order
// north, west, east, south, then the corners from the north-west clockwise, and closes
// it. Which of two ways that cost the same is found depends on that order and on that
// of the storage's lists.
#ifndef EE_EEAIASTARMACHINE_H
#define EE_EEAIASTARMACHINE_H

#ifdef PORT
#include "EEAIAStarPathfindingGoalBase.h"
#endif
#include "../common/Fixes.h"
#include "../lle/UMath.h"
#include "EEAIAStarMachineBase.h"
#include "EEAIAStarStorage.h"

#ifdef PORT
// (our names) Where a step's own start was reached from, for the goals that charge for turns
inline void KeepBefore(EEAIAStarPathfindingGoalBase *goal, const EEAIAStarNode *node)
{
    goal->mBeforeX = node->mX;
    goal->mBeforeY = node->mY;
}
inline void KeepBefore(void *, const EEAIAStarNode *) {}
#endif

template <class TStorage, class TGoal, class TMap>
class EEAIAStarMachine : public EEAIAStarMachineBase, public TStorage {
public:
    EEAIAStarMachine(U32 id, TMap *map) : EEAIAStarMachineBase(id), mMap(map), mWidth(0), mHeight(0) {}
    virtual ~EEAIAStarMachine() {}
    virtual void FUN_004a431b()
    {
        this->FUN_0041f91a();
        mIsRunning = false;
        mGoal.FUN_0041cbfb();
    }
    virtual S32 FUN_004a4380() { return mGoal.mLimit; }
    virtual void FUN_004a4366(std::vector<GE3DPoint> &way, std::vector<U2DPoint<S32> > &tiles) { mGoal.FUN_0041cf00(way, tiles); }
    virtual void FUN_004a4357(std::vector<GE3DPoint> &way) { mGoal.FUN_0041ce5f(way); }
    virtual void FUN_004a4348(std::vector<U2DPoint<S32> > &way) { mGoal.FUN_0041cd75(way); }
    virtual void FUN_004a4335(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles) { mGoal.FUN_0041cdec(way, tiles); }
    virtual S32 FUN_004a4379() { return mGoal.mStepsPerTurn; }
    virtual void FUN_004a4fe1();
    virtual void FUN_004a4387(S32 limit) { mGoal.mLimit = limit; }
    virtual void FUN_004a43a5(const U2DPoint<S32> &goal) { mGoal.mGoal = goal; }
    virtual void FUN_004a4394(S32 x, S32 y) { mGoal.mGoal.SetXY(x, y); }
    virtual void FUN_004a43b7(S32 stepsPerTurn) { mGoal.mStepsPerTurn = stepsPerTurn; }
    virtual void FUN_004a43d5(const U2DPoint<S32> &start) { mGoal.mStart = start; }
    virtual void FUN_004a43c4(S32 x, S32 y) { mGoal.mStart.SetXY(x, y); }

    TMap *GetMap() const { return mMap; }                                   // (our name)
    TGoal &GetGoal() { return mGoal; }                                      // (our name)
    // for searches one after the other in the same storage, whose tiles stay as they are (our name)
    void SetSize(S32 width, S32 height) { this->FUN_0041fbef(width, height); }

protected:
    bool FUN_004a53b0();                                                    // opens the first node
    void FUN_004a5428();                                                    // the steps of a turn
    bool FUN_004a5d16();                                                    // the way ends at the nearest node
    void FUN_004a5e13(EEAIAStarNode *from, S32 x, S32 y);                   // there's a way to a tile
    bool FUN_004a5ef5(U32 x, U32 y);                                        // can the tile be entered?
    EEAIAStarNode *FUN_004a6339();                                          // the node that's nearest to the goal

    TGoal mGoal;
    TMap *mMap;
    U32 mWidth;
    U32 mHeight;
};

template <class TStorage, class TGoal, class TMap>
void EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a4fe1()
{
    if (!mIsRunning) {
        mTurns = 0;
        mWidth = mMap->GetWidth();
        mHeight = mMap->GetHeight();
        mSteps = 0;
        this->FUN_0041fbef(mMap->GetWidth(), mMap->GetHeight());
        mGoal.FUN_004152ea(mMap, this, this);
        mGoal.FUN_0041d3e5();
        FUN_004a53b0();
        FUN_004a5428();
    } else {
        FUN_004a5428();
    }
}

template <class TStorage, class TGoal, class TMap>
bool EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a53b0()
{
    bool result = FUN_004a5ef5(mGoal.mStart.GetX(), mGoal.mStart.GetY());
    mTarget = mGoal.mGoal;
    this->mCurrent = this->FUN_0041fa30(mGoal.mStart.GetX(), mGoal.mStart.GetY());
    this->mCurrent->mCost = 0;
    this->mCurrent->mEstimate = mGoal.FUN_004a648d(mGoal.mStart, mTarget);
    this->mCurrent->mTotal = this->mCurrent->mEstimate + this->mCurrent->mCost;
    TStorage::FUN_0041f876(this->mCurrent);
    return result;
}

template <class TStorage, class TGoal, class TMap>
void EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a5428()
{
    mStepsThisTurn = 0;
    mTurns++;
    mSteps++;
    this->mCurrent = TStorage::FUN_00420030();
    while (!mGoal.FUN_0041cca8(this->mCurrent)) {
        S32 x = this->mCurrent->mX;
        S32 y = this->mCurrent->mY;
        S32 left = x - 1;
        S32 up = y - 1;
        S32 right = x + 1;
        S32 down = y + 1;
        S32 parentX;
        S32 parentY;
        if (this->mCurrent->mParent != NULL) {
            parentX = this->mCurrent->mParent->mX;
            parentY = this->mCurrent->mParent->mY;
        } else {
            parentX = 0;
            parentY = 0;
        }

        bool isUpFree = FUN_004a5ef5(x, up);
        bool isLeftFree = FUN_004a5ef5(left, y);
        bool isRightFree = FUN_004a5ef5(right, y);
        bool isDownFree = FUN_004a5ef5(x, down);
        if (isUpFree && (parentX != x || parentY != up))
            FUN_004a5e13(this->mCurrent, x, up);
        if (isLeftFree && (parentX != left || parentY != y))
            FUN_004a5e13(this->mCurrent, left, y);
        if (isRightFree && (parentX != right || parentY != y))
            FUN_004a5e13(this->mCurrent, right, y);
        if (isDownFree && (parentX != x || parentY != down))
            FUN_004a5e13(this->mCurrent, x, down);

        if (mNoCorners) {
            if ((isLeftFree || isUpFree) && (parentX != left || parentY != up) && FUN_004a5ef5(left, up))
                FUN_004a5e13(this->mCurrent, left, up);
            if ((isUpFree || isRightFree) && (parentX != right || parentY != up) && FUN_004a5ef5(right, up))
                FUN_004a5e13(this->mCurrent, right, up);
            if ((isRightFree || isDownFree) && (parentX != right || parentY != down) && FUN_004a5ef5(right, down))
                FUN_004a5e13(this->mCurrent, right, down);
            if ((isDownFree || isLeftFree) && (parentX != left || parentY != down) && FUN_004a5ef5(left, down))
                FUN_004a5e13(this->mCurrent, left, down);
        } else {
            if (FUN_004a5ef5(left, up) && (parentX != left || parentY != up))
                FUN_004a5e13(this->mCurrent, left, up);
            if (FUN_004a5ef5(right, up) && (parentX != right || parentY != up))
                FUN_004a5e13(this->mCurrent, right, up);
            if (FUN_004a5ef5(right, down) && (parentX != right || parentY != down))
                FUN_004a5e13(this->mCurrent, right, down);
            if (FUN_004a5ef5(left, down) && (parentX != left || parentY != down))
                FUN_004a5e13(this->mCurrent, left, down);
        }

        TStorage::FUN_0041f80b(this->mCurrent);
        if (!mGoal.IsTurnOver(mStepsThisTurn)) {
            if (mGoal.IsOverLimit(mSteps)) {
                this->mCurrent = NULL;
                break;
            }
        } else {
            this->mCurrent = NULL;
            mIsRunning = true;
            goto turnIsOver;
        }
        mStepsThisTurn++;
        mSteps++;
        this->mCurrent = TStorage::FUN_00420030();
    }
    mIsRunning = false;

turnIsOver:
    if (!mIsRunning)
        mGoal.FUN_0041cc0f(this);
    if (mGoal.mIsPartial) {
        if (this->mCurrent != NULL) {
            TStorage::FUN_0041f80b(this->mCurrent);
            this->mCurrent = NULL;
        }
        FUN_004a5d16();
    } else if (!mIsRunning && this->mCurrent != NULL) {
        this->mGoalNode = this->mCurrent;
    } else {
        this->mCurrent = NULL;
    }
}

template <class TStorage, class TGoal, class TMap>
bool EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a5d16()
{
    const bool &evenIfNot = mGoal.mUnknown2a;
    bool isDone = evenIfNot;

    this->mGoalNode = NULL;
    if (evenIfNot) {
        EEAIAStarNode *node = FUN_004a6339();
        if (node != NULL) {
            this->mGoalNode = node;
            this->mCurrent = node;
            mTarget.SetX(node->mX);
                mTarget.SetY(node->mY);
        } else {
            this->mCurrent = this->FUN_0041fa30(mGoal.mStart.GetX(), mGoal.mStart.GetY());
            this->mCurrent->mCost = 0;
            this->mCurrent->mEstimate = 1;
            this->mCurrent->mTotal = 1;
            this->mGoalNode = this->mCurrent;
        }
        mIsRunning = false;
        isDone = true;
    }
    while (!isDone) {
        EEAIAStarNode *node = FUN_004a6339();
        if (node != NULL) {
            isDone = mGoal.FUN_0041d4a0(node->mX, node->mY, true);
            if (isDone) {
                this->mGoalNode = node;
                this->mCurrent = node;
                mTarget.SetX(node->mX);
                mTarget.SetY(node->mY);
                mIsRunning = false;
            } else {
                this->FUN_0041f863(node);
            }
        } else {
            this->mCurrent = this->FUN_0041fa30(mGoal.mStart.GetX(), mGoal.mStart.GetY());
            this->mCurrent->mCost = 0;
            this->mCurrent->mEstimate = 1;
            this->mCurrent->mTotal = 1;
            mIsRunning = false;
            this->mGoalNode = this->mCurrent;
            isDone = true;
        }
    }
    return isDone;
}

template <class TStorage, class TGoal, class TMap>
void EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a5e13(EEAIAStarNode *from, S32 x, S32 y)
{
#ifdef PORT
    KeepBefore(&mGoal, from->mParent != NULL ? from->mParent : from);
#endif
    U32 cost = from->mCost + mGoal.FUN_004a64b5(from->mX, from->mY, x, y);
    EEAIAStarNode *open = TStorage::FUN_0041f981(x, y);
    EEAIAStarNode *closed = TStorage::FUN_0041f92c(x, y);

    if (open != NULL && (TGoal::kIsUniform || open->mCost <= cost))
        return;
    if (closed != NULL) {
        if (TGoal::kIsUniform || closed->mCost <= cost)
            return;
        TStorage::FUN_004201e8(closed);
        this->FUN_0041f863(closed);
    }
    if (open == NULL) {
        EEAIAStarNode *node = this->FUN_0041fa30(x, y);
        node->mParent = from;
        node->mCost = cost;
        node->mEstimate = mGoal.GetEstimate(node->mX, node->mY, mTarget.GetX(), mTarget.GetY());
        node->mTotal = node->mEstimate + cost;
        TStorage::FUN_0041f876(node);
    } else {
        open->mParent = from;
        open->mCost = cost;
        if (open->mTotal != open->mEstimate + cost) {
            open->mTotal = open->mEstimate + cost;
            this->FUN_0041fc4e(open);
        }
    }
}

template <class TStorage, class TGoal, class TMap>
bool EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a5ef5(U32 x, U32 y)
{
    bool result = false;

    if (x < mWidth && y < mHeight) {
        unsigned char *state = this->GetState(x, y);
        if ((*state & kTilePassable) == 0 && (*state & kTileBlocked) == 0) {
            result = mGoal.FUN_0041d4a0(x, y, false);
            if (!result)
                *state |= kTileBlocked;
            else
                *state |= kTilePassable;
        } else {
            result = (*state & kTilePassable) != 0;
        }
        this->FUN_004203df(x, y);
    }
    return result;
}

template <class TStorage, class TGoal, class TMap>
EEAIAStarNode *EEAIAStarMachine<TStorage, TGoal, TMap>::FUN_004a6339()
{
    EEAIAStarNode *open = this->FUN_0041fe7e(mTarget);
    EEAIAStarNode *closed = this->FUN_0041fd53(mTarget);

    if (open != NULL) {
        if (closed != NULL) {
#ifdef PORT
            bool isOpen = open->mTotal <= closed->mTotal;

            if (IsFixed(kFixUnitsStopNearestToTheirGoal)) {
                S32 x = open->mX - mTarget.GetX(), y = open->mY - mTarget.GetY();
                S32 otherX = closed->mX - mTarget.GetX(), otherY = closed->mY - mTarget.GetY();
                S32 one = x * x + y * y, other = otherX * otherX + otherY * otherY;

                if (one != other)
                    isOpen = one < other;
            }
            if (isOpen) {
#else
            if (open->mTotal <= closed->mTotal) {
#endif
                TStorage::FUN_0041f80b(closed);
            } else {
                TStorage::FUN_0041f876(open);
                open = closed;
            }
        }
    } else {
        open = closed;
    }
    return open;
}

#endif
