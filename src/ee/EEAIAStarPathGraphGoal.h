// EEAIAStarPathGraphGoal: a search over the graph of subsectors, for a unit or for
// whatever can enter some kinds of them. docs/PATHFINDING.md.
#ifndef EE_EEAIASTARPATHGRAPHGOAL_H
#define EE_EEAIASTARPATHGRAPHGOAL_H

#include "EEAIAStarGraphGoalBase.h"
#include "EEAIAStarGraphStorage.h"
#include "EEAIGraphPathGoalModifierBase.h"
#include "Passable.h"

class EEAIPathSubSector;
class EEComplexUnit;

class EEAIAStarPathGraphGoal : public EEAIAStarGraphGoalBase<EEAIAStarGraphStorage> {
public:
    EEAIAStarPathGraphGoal();
    virtual ~EEAIAStarPathGraphGoal();
    virtual bool FUN_0041e68c();
    virtual void FUN_00464072();                                // lets go of the modifier
    virtual void FUN_0041e318(EEAIAStarGraphMachineBase *machine);      // the search is over
    virtual void FUN_0041e6e8(EEAIGraphPathGoalModifierBase *modifier);

    bool FUN_0041e3c0(EEAIAStarGraphNode *node);                // whether the search ends there
    // the way, from its end
    void FUN_0041e421(std::vector<S32> &way);
    void FUN_0041e48d(std::vector<U2DPoint<S32> > &places, std::vector<S32> &way);
    void FUN_0041e568(EEComplexUnit *unit);                     // what the unit can enter
    S32 FUN_0041e584(EEAIAStarGraphNode *from, EEAIPathSubSector *to);  // what a step costs
    bool FUN_0041e5b6(EEAIPathSubSector *subSector, EEAIPathSubSector *from);   // whether it can be made
    // whether something passable lies between two that touch at a corner only
    bool FUN_0041e5fa(EEAIPathSubSector *subSector, EEAIPathSubSector *from);
    void FUN_0041e6b0();                                        // forgets it all
    void FUN_0041e704(EEComplexUnit *unit);

    void SetPassable(const Passable_0061e60c &passable) { mPassable = passable; }       // (our name)
    S32 FUN_004a65bc(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
    {
        return mModifier == NULL ? FUN_0041e584(from, to) : mModifier->FUN_00414b89(from, to);
    }
    bool FUN_004a65e4(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
    {
        return mModifier == NULL ? FUN_0041e5b6(subSector, from) : mModifier->FUN_00414b8f(subSector, from);
    }

    U2DPoint<S32> mUnknown38;                   // 38
    U2DPoint<S32> mGoalPlace;                   // 40  of the goal's square
    EEComplexUnit *mUnit;                       // 48  or NULL
    EEAIGraphPathGoalModifierBase *mModifier;   // 4c  or NULL
    EEAIPathSubSector *mStartSubSector;         // 50
    EEAIPathSubSector *mGoalSubSector;          // 54
    Passable_0061e60c mPassable;                // 58
    U32 mUnknown70;                             // 70
};

ASSERT_SIZE(EEAIAStarPathGraphGoal, 0x74);

#endif
