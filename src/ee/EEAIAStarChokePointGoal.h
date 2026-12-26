// EEAIAStarChokePointGoal: finds the tiles of a choke point: those that hang together where ChokePoints.cpp left marks.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARCHOKEPOINTGOAL_H
#define EE_EEAIASTARCHOKEPOINTGOAL_H

#include "EEAIAStarChokePointStorage.h"
#include "EEAIAStarGoalBase.h"
#include "EEAIChokePoint.h"
#include "EEMap.h"

#include <map>
#include <vector>

class EEAIAStarChokePointGoal : public EEAIAStarGoalBase<EEAIAStarChokePointStorage, EEMap> {
public:
    enum { kIsUniform = true };

    EEAIAStarChokePointGoal();
    virtual ~EEAIAStarChokePointGoal();
    virtual void FUN_004152ea(EEMap *map, EEAIAStarChokePointStorage *storage, EEAIAStarMachineBase *machine);

    void FUN_00414e7b();                                        // after a search: notes which tiles it found
    void FUN_00414f0c();                                        // makes a choke point of them
    bool FUN_0041d4a0(S32 x, S32 y, bool isEnd);                // whether a tile belongs to it

    std::map<S32, EEAIChokePoint *> mChokePoints;   // 30  those found, by their numbers
    std::vector<U2DPoint<S32> > mTiles;             // 3c  of the present one
    S32 mWidth;                                     // 4c  the map's
    S32 mHeight;                                    // 50
    std::vector<S32> mOwners;                       // 54  the ids of the areas that meet there, one of each tile (our name)
    S32 mCount;                                     // 64  how many tiles it will be
    S32 mNumber;                                    // 68  the present one's
};

ASSERT_SIZE(EEAIAStarChokePointGoal, 0x6c);

#endif
