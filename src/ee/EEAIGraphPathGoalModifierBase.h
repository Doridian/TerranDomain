// What changes the costs of a search over the graph, and where it may go: an
// EEAIAStarPathGraphGoal that has one asks it instead of using its own.
// docs/PATHFINDING.md.
#ifndef EE_EEAIGRAPHPATHGOALMODIFIERBASE_H
#define EE_EEAIGRAPHPATHGOALMODIFIERBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

class EEAIAStarPathGraphGoal;
class EEAIPathSubSector;
struct EEAIAStarGraphNode;

class EEAIGraphPathGoalModifierBase : public UReferenceCounter {
public:
    EEAIGraphPathGoalModifierBase() : mGoal(NULL) {}
    virtual ~EEAIGraphPathGoalModifierBase() {}

    // of a step to a subsector
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to) { return 1; }
    // whether one can be entered, from its neighbour
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from) { return subSector != NULL; }

    EEAIAStarPathGraphGoal *mGoal;              // 8
};

ASSERT_SIZE(EEAIGraphPathGoalModifierBase, 0xc);

#endif
