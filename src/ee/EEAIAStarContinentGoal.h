// EEAIAStarContinentGoal: finds the tiles of a continent, those that hang together and are of one kind by their terrain.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARCONTINENTGOAL_H
#define EE_EEAIASTARCONTINENTGOAL_H

#include "EEAIAStarContinentStorage.h"
#include "EEAIAStarGoalBase.h"
#include "EEAIContinent.h"
#include "EEMap.h"

#include <map>
#include <vector>

class EEAIAStarContinentGoal : public EEAIAStarGoalBase<EEAIAStarContinentStorage, EEMap> {
public:
    enum { kIsUniform = true };

    EEAIAStarContinentGoal();
    virtual ~EEAIAStarContinentGoal();

    void FUN_00419a35();                                        // after a search: notes which tiles it found
    void FUN_00419ae0();                                        // makes a continent of them
    bool FUN_0041d4a0(U32 x, U32 y, bool isEnd);                // whether a tile belongs to it; the first one decides the kind

    std::map<U16, EEAIContinent *> mContinents;     // 30  those found, by their numbers
    std::vector<U2DPoint<S32> > mTiles;             // 3c  of the present one
    S32 mCount;                                     // 4c  how many it will be
    unsigned char mKind;                            // 50  kContinentLand and so on, or 0
    U16 mNumber;                                    // 52  the present one's
};

ASSERT_SIZE(EEAIAStarContinentGoal, 0x54);

#endif
