// EEAIAStarPathfindingGoalBase: what the goals of the searches for units have in common:
// the unit, what stands near its way, and what changes its costs.
#ifndef EE_EEAIASTARPATHFINDINGGOALBASE_H
#define EE_EEAIASTARPATHFINDINGGOALBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"

#include <set>
#include <vector>

class EEAIPathGoalModifierBase;
class EEComplexUnit;

class EEAIAStarPathfindingGoalBase {
public:
    EEAIAStarPathfindingGoalBase();
    virtual ~EEAIAStarPathfindingGoalBase();
    virtual void FUN_0041d5dd();                                // lets go of the modifier
    virtual bool FUN_0041d3e5();                                // the search starts
    virtual void FUN_0041d662(EEAIPathGoalModifierBase *modifier);
    virtual void FUN_0041d412() = 0;                            // blocks the tiles of ships that stand
    virtual void FUN_0041d73a(const U2DPoint<S32> &goal);       // finds them

    EEComplexUnit *GetUnit() const { return mUnit; }            // (our name)

    void FUN_0041d5ba();
    void FUN_0041d60c();                                        // for another search
    void FUN_0041d67e(EEComplexUnit *unit);
    void FUN_0041d6e6(const U2DPoint<S32> &goal, S32 distance);
    void FUN_0041d710(const U2DPoint<S32> &start, S32 distance);

    void FUN_00412e80()
    {
        FUN_0041d60c();
        FUN_0041d5dd();
        mNearStart.Clear();
        mNearGoal.Clear();
        mBlocked.clear();
    }
    // the estimate of a way: not less than what it costs only if no step is diagonal
    S32 FUN_004a648d(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
    {
        return (UMAbs(from.GetX() - to.GetX()) + UMAbs(from.GetY() - to.GetY())) * 10;
    }

    std::vector<U2DPoint<S32> > mBlocked;           // 4   tiles that ships stand on
    std::vector<U2DPoint<S32> > mUnitTiles;         // 14  those the unit stands on, if it's a ship
    U2DRectangle<S32> mUnknown24;                   // 24
    U2DRectangle<S32> mNearGoal;                    // 34  what is up to three tiles from it
    U2DRectangle<S32> mNearStart;                   // 44
    U2DPoint<S32> mUnknown54;                       // 54
    EEComplexUnit *mUnit;                           // 5c
    EEAIPathGoalModifierBase *mModifier;            // 60  or NULL
    U32 mUnknown64;                                 // 64
    U2DPoint<float> mOffset;                        // 68  of the way's places in their tiles, 0.5
    U16 mArea;                                      // 70  the id of the path area the unit is in
    bool mUnknown72;                                // 72
    bool mAvoidsShips;                              // 73  the unit keeps away from ships that stand, for its size
#ifdef PORT
    S32 mBeforeX = 0;                               // the tile before the one that a step goes from
    S32 mBeforeY = 0;
#endif
};

ASSERT_SIZE(EEAIAStarPathfindingGoalBase, 0x74);

// The tiles near a goal that ships stand on.
class Class_0041d812 {
public:
    Class_0041d812(EEComplexUnit *unit, const std::vector<U2DPoint<S32> > &known, const U2DPoint<S32> &goal,
                   bool isSubmerged, bool isUnknown31);

    bool FUN_0041d8a7(EEComplexUnit *unit);         // a ship near the unit; it's always false
    bool FUN_0041d920(EEComplexUnit *unit);         // adds the tiles it stands on

    std::vector<U2DPoint<S32> > mTiles;             // 0
    std::set<U2DPoint<S32> > mKnown;                // 10  those that it doesn't add
    U2DPoint<S32> mUnknown1c;                       // 1c
    U2DPoint<S32> mGoal;                            // 24  nor this one
    EEComplexUnit *mUnit;                           // 2c
    bool mIsSubmerged;                              // 30  it, and so only what is under water, too
    bool mUnknown31;                                // 31
};

#endif
