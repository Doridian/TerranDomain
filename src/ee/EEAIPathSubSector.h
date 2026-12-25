// EEAIPathSubSector: a node of the path finding's graph: tiles that hang together
// within a square of the map. docs/PATHFINDING.md. It isn't decompiled yet: this is
// only what units and groups need of it.
#ifndef EE_EEAIPATHSUBSECTOR_H
#define EE_EEAIPATHSUBSECTOR_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEAIPathSubSector {
public:
    virtual ~EEAIPathSubSector();

    bool FUN_0041e7c3(EEAIPathSubSector *other);    // whether it's a neighbour

    unsigned char mUnknown4[0x28];
    std::vector<EEAIPathSubSector *> mNeighbours;   // 2c
    U2DPoint<S32> mCenter;                          // 3c  one of its tiles
    unsigned char mUnknown44[0x10];
    U32 mKind;                                      // 54
};

#endif
