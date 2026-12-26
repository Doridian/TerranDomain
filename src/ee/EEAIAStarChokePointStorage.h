// EEAIAStarChokePointStorage: of the search for choke points: which one each tile is of.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARCHOKEPOINTSTORAGE_H
#define EE_EEAIASTARCHOKEPOINTSTORAGE_H

#include "EEAIAStarTerrainStorage.h"

class EEAIAStarChokePointStorage : public EEAIAStarTerrainStorage {
public:
    EEAIAStarChokePointStorage();
    virtual ~EEAIAStarChokePointStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    S32 &GetChokePoint(S32 x, S32 y) { return mTileChokePoints[mHeight * x + y]; }     // (our name)

    S32 *mTileChokePoints;                     // 60  of each tile
};

ASSERT_SIZE(EEAIAStarChokePointStorage, 0x64);

#endif
