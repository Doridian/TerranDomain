// EEAIAStarPathAreaStorage: of the search for path areas: the id of the one that each tile is of.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARPATHAREASTORAGE_H
#define EE_EEAIASTARPATHAREASTORAGE_H

#include "EEAIAStarTerrainStorage.h"

class EEAIAStarPathAreaStorage : public EEAIAStarTerrainStorage {
public:
    EEAIAStarPathAreaStorage();
    virtual ~EEAIAStarPathAreaStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    U16 &GetArea(S32 x, S32 y) { return mTileAreas[mHeight * x + y]; }     // (our name)

    U16 *mTileAreas;                           // 60  of each tile
};

ASSERT_SIZE(EEAIAStarPathAreaStorage, 0x64);

#endif
