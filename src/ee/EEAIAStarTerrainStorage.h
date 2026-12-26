// EEAIAStarTerrainStorage: that of a search for tiles that belong together, where all
// ways cost the same: the open nodes are a list, the newest first.
#ifndef EE_EEAIASTARTERRAINSTORAGE_H
#define EE_EEAIASTARTERRAINSTORAGE_H

#include "EEAIAStarFastStorage.h"

class EEAIAStarTerrainStorage : public EEAIAStarFastStorage {
public:
    EEAIAStarTerrainStorage();
    virtual ~EEAIAStarTerrainStorage();

    void FUN_0041f876(EEAIAStarNode *node);         // adds an open node
    void FUN_004204b6();                            // the bounds are the whole map
    EEAIAStarNode *FUN_00420030();                  // takes the newest open node, or NULL

    U2DRectangle<S32> mBounds;                      // 50
};

ASSERT_SIZE(EEAIAStarTerrainStorage, 0x60);

#endif
