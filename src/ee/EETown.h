// EETown: a town of a player: the tiles its buildings stand on. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EETOWN_H
#define EE_EETOWN_H

#include "../lle/U2DConvexHull.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DSparseArray.h"

class EEPPatrolGroup;

class EETown {
public:
    bool FUN_0040dd2e(const U2DPoint<S32> &tile);               // whether a tile is in it

    unsigned char mUnknown0[4];
    U2DSparseArrayPointContainer mTiles;                        // 4
    U2DConvexHull<S32> mHull;                                   // 20
    unsigned char mUnknown50[0x1c];
    EEPPatrolGroup *mPatrolGroup;                               // 6c  the route that its units go
};

#endif
