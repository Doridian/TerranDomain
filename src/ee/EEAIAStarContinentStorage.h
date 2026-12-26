// EEAIAStarContinentStorage: of the search for continents: which one each tile is of.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARCONTINENTSTORAGE_H
#define EE_EEAIASTARCONTINENTSTORAGE_H

#include "EEAIAStarTerrainStorage.h"

struct ContinentTile {          // (our name)
    ContinentTile() : mKind(0), mNumber(0) {}
    ~ContinentTile() {}

    unsigned char mKind;                            // 0   kContinentLand and so on
    U16 mNumber;                                    // 2   of the continent, or 0
};

ASSERT_SIZE(ContinentTile, 0x4);

class EEAIAStarContinentStorage : public EEAIAStarTerrainStorage {
public:
    EEAIAStarContinentStorage();
    virtual ~EEAIAStarContinentStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    ContinentTile &GetTile(S32 x, S32 y) { return mTiles[mWidth * x + y]; }     // (our name)

    ContinentTile *mTiles;                     // 60  of each tile
};

ASSERT_SIZE(EEAIAStarContinentStorage, 0x64);

#endif
