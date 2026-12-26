// EEAIAStarPathSectorStorage: of the search for subsectors: the id of the one that each tile is of.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARPATHSECTORSTORAGE_H
#define EE_EEAIASTARPATHSECTORSTORAGE_H

#include "EEAIAStarTerrainStorage.h"

class EEAIAStarPathSectorStorage : public EEAIAStarTerrainStorage {
public:
    EEAIAStarPathSectorStorage();
    virtual ~EEAIAStarPathSectorStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    U16 &GetSubSector(S32 x, S32 y) { return mTileSubSectors[mHeight * x + y]; }     // (our name)

    U16 *mTileSubSectors;                      // 60  of each tile
};

ASSERT_SIZE(EEAIAStarPathSectorStorage, 0x64);

#endif
