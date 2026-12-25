// EEAIPathSubSector: a node of the path finding's graph: tiles that hang together
// within a square of the map. docs/PATHFINDING.md. It isn't decompiled yet: this is
// only what groups need of it.
#ifndef EE_EEAIPATHSUBSECTOR_H
#define EE_EEAIPATHSUBSECTOR_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEAIPathSubSector {
public:
    virtual ~EEAIPathSubSector();

    unsigned char mUnknown4[0x38];
    U2DPoint<S32> mCenter;             // 3c  one of its tiles
};

#endif
