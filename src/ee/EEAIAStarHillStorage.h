// EEAIAStarHillStorage: of the search for hills: which one each tile is of.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARHILLSTORAGE_H
#define EE_EEAIASTARHILLSTORAGE_H

#include "EEAIAStarTerrainStorage.h"

struct HillTile {               // (our name)
    HillTile() : mContinent(0), mNumber(0) {}
    ~HillTile() {}

    U16 mContinent;                                 // 0   its number
    U16 mNumber;                                    // 2   of the hill, or 0
};

ASSERT_SIZE(HillTile, 0x4);

class EEAIAStarHillStorage : public EEAIAStarTerrainStorage {
public:
    EEAIAStarHillStorage();
    virtual ~EEAIAStarHillStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    HillTile &GetTile(S32 x, S32 y) { return mTiles[mHeight * x + y]; }     // (our name)

    HillTile *mTiles;                          // 60  of each tile
};

ASSERT_SIZE(EEAIAStarHillStorage, 0x64);

#endif
