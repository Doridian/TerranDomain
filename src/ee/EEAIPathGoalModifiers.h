// What changes the costs of a search for a unit, and what it may enter: a goal
// (EEAIAStarPathfindingGoal, EEAIAStarBoundedPathGoal) that has one asks it instead of
// using its own. docs/PATHFINDING.md.
#ifndef EE_EEAIPATHGOALMODIFIERS_H
#define EE_EEAIPATHGOALMODIFIERS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/U2DPoint.h"
#include "EEAIAStarStorage.h"

#include <vector>

class EEAIAStarBoundedPathGoal;
class EEAIAStarPathfindingGoalBase;
class EEComplexUnit;
class RTSTile;

class EEAIPathGoalModifierBase : public UReferenceCounter {
public:
    EEAIPathGoalModifierBase(EEAIAStarPathfindingGoalBase *goal) : mGoal(goal) {}
    virtual ~EEAIPathGoalModifierBase() {}

    // of a step from one tile to the next
    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y) { return 1; }
    // whether a tile can be entered; isPart: the end of a way that doesn't get to the goal
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd) { return tile != NULL; }

    EEAIAStarPathfindingGoalBase *mGoal;        // 8
};

ASSERT_SIZE(EEAIPathGoalModifierBase, 0xc);

// Ships keep away from the shore and from ships that stand.
class EEAIPathGoalModifierSea : public EEAIPathGoalModifierBase {
public:
    EEAIPathGoalModifierSea(EEAIAStarPathfindingGoalBase *goal) : EEAIPathGoalModifierBase(goal) {}

    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
};

class EEAIBoundedPathGoalModifierBase : public EEAIPathGoalModifierBase {
public:
    EEAIBoundedPathGoalModifierBase() : EEAIPathGoalModifierBase(NULL), mBoundedGoal(NULL) {}
    EEAIBoundedPathGoalModifierBase(EEAIAStarBoundedPathGoal *goal);

    virtual bool FUN_00414b9b(EEAIAStarNode *node) { return node == NULL; }     // whether the search ends there

    void FUN_00413689(EEAIAStarBoundedPathGoal *goal);

    EEAIAStarBoundedPathGoal *mBoundedGoal;     // c   the same goal as mGoal
};

ASSERT_SIZE(EEAIBoundedPathGoalModifierBase, 0x10);

// EEAIPathGoalModifierSea for the short searches.
class EEAIBPGModifierSea : public EEAIBoundedPathGoalModifierBase {
public:
    EEAIBPGModifierSea(EEAIAStarBoundedPathGoal *goal);

    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
};

ASSERT_SIZE(EEAIBPGModifierSea, 0x10);

// The search ends where the goal is in the range of the unit's weapon. Straight
// or not, a step costs the same.
class EEAIBPGModifierEnemyIsAttackableByUnit : public EEAIBoundedPathGoalModifierBase {
public:
    EEAIBPGModifierEnemyIsAttackableByUnit(EEComplexUnit *unit, EEComplexUnit *enemy);
    virtual ~EEAIBPGModifierEnemyIsAttackableByUnit();

    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
    virtual bool FUN_00414b9b(EEAIAStarNode *node);

    std::vector<U2DPoint<S32> > mUnknown10;     // 10  never used
    EEComplexUnit *mUnit;                       // 20
    EEComplexUnit *mEnemy;                      // 24
    float mRange;                               // 28  squared
};

ASSERT_SIZE(EEAIBPGModifierEnemyIsAttackableByUnit, 0x2c);

// Walls (the classes of the set 9) aren't in the way, for a unit that will tear them down.
class EEAIBPGModifierWallsDoNotBlock : public EEAIBoundedPathGoalModifierBase {
public:
    EEAIBPGModifierWallsDoNotBlock();

    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
};

ASSERT_SIZE(EEAIBPGModifierWallsDoNotBlock, 0x10);

// For where a computer player's wall goes: over water of the type 10, too, and
// through what mUnknown619 says.
class EEAIGPGModifierComputerPlayerWallPather : public EEAIBoundedPathGoalModifierBase {
public:
    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
};

ASSERT_SIZE(EEAIGPGModifierComputerPlayerWallPather, 0x10);

#endif
