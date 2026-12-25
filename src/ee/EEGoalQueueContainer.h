// EEGoalQueueContainer: a unit's queue of orders.
// "Units\EEGoalQueueContainer.cpp".
#ifndef EE_EEGOALQUEUECONTAINER_H
#define EE_EEGOALQUEUECONTAINER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUnitGoal.h"

#include <deque>

class EEComplexUnit;
class FSFile;
class UString;

class EEGoalQueueContainer {
public:
    EEGoalQueueContainer(EEComplexUnit *unit);
    EEGoalQueueContainer(const EEGoalQueueContainer &other);        // copies the goals
    virtual ~EEGoalQueueContainer();

    EEGoalQueueContainer &operator=(const EEGoalQueueContainer &other);

    EEUnitGoal *FUN_005f3434() { return mGoals.front(); }
    EEUnitGoal *FUN_004fdff9(U32 index) { return mGoals[index]; }
    void AddFirst(EEUnitGoal *goal)                                 // (our name)
    {
        mGoals.push_front(goal);
        goal->FUN_0060b380(mUnit);
    }
    void FUN_005f5aa2();                                            // empties it when its time is over
    void FUN_005f5ac9();                                            // empties it
    bool FUN_005f5b1c();
    U32 FUN_005f5b29();                                             // how much time is left
    void FUN_005f5b43(U32 time);                                    // gives it time, or more of it
    void FUN_005e152f(EEUnitGoal *goal)                             // adds one
    {
        mGoals.push_back(goal);
        goal->FUN_0060b380(mUnit);
    }
    void FUN_005f5b65(U32 index, EEUnitGoal *goal);                 // inserts one
    S32 FUN_005f5bad(U32 major, U32 minor, FSFile &file);           // loads it
    void FUN_005f5c82();                                            // deletes the last
    void FUN_005f5cbb();                                            // deletes the first
    S32 FUN_005f5d0c(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_005f5dcf();                                            // no time

    static const UString sDataStringID;

    std::deque<EEUnitGoal *> mGoals;    // 4
    EEComplexUnit *mUnit;               // 18
    U32 mUnknown1c;                     // 1c  since when it has a time
    U32 mUnknown20;                     // 20  how long
    bool mUnknown24;                    // 24  whether it has one
};

ASSERT_SIZE(EEGoalQueueContainer, 0x28);

#endif
