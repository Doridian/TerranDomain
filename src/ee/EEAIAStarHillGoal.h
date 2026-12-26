// EEAIAStarHillGoal: finds the tiles of a hill: those of one continent that stand high and hang together.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARHILLGOAL_H
#define EE_EEAIASTARHILLGOAL_H

#include "EEAIAStarGoalBase.h"
#include "EEAIAStarHillStorage.h"
#include "EEAIHill.h"
#include "EEMap.h"

#include <map>
#include <vector>

class EEAIAStarHillGoal : public EEAIAStarGoalBase<EEAIAStarHillStorage, EEMap> {
public:
    enum { kIsUniform = true };

    EEAIAStarHillGoal();
    virtual ~EEAIAStarHillGoal();

    void FUN_0041ad4a();                                        // after a search: notes which tiles it found
    void FUN_0041adf8();                                        // makes a hill of them
    bool FUN_0041d4a0(U32 x, U32 y, bool isEnd);                // whether a tile belongs to it; the first one decides the continent

    std::map<U16, EEAIHill *> mHills;               // 30  those found, by their numbers
    std::vector<U2DPoint<S32> > mTiles;             // 3c  of the present one
    S32 mCount;                                     // 4c  how many it will be
    S32 mLevels;                                    // 50  the sum of how high they are (never set to 0)
    U16 mNumber;                                    // 54  the present one's
    U16 mContinent;                                 // 56  the number of its continent, or 0
};

ASSERT_SIZE(EEAIAStarHillGoal, 0x58);

#endif
