// EEAIAStarBoundedStorage: that of a search that stays in a rectangle, so that only a
// part of the grids has to be cleared after it.
#ifndef EE_EEAIASTARBOUNDEDSTORAGE_H
#define EE_EEAIASTARBOUNDEDSTORAGE_H

#include "EEAIAStarFastStorage.h"

class EEAIAStarBoundedStorage : public EEAIAStarFastStorage {
public:
    EEAIAStarBoundedStorage();
    virtual ~EEAIAStarBoundedStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    U2DRectangle<S32> mBounds;                      // 50  the goal's
};

ASSERT_SIZE(EEAIAStarBoundedStorage, 0x60);

#endif
