// EEAIPathSubSector: tiles of a sector of the map that hang together
// (docs/PATHFINDING.md). It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIPATHSUBSECTOR_H
#define EE_EEAIPATHSUBSECTOR_H

#include "../common/Types.h"

#include <vector>

class EEAIPathSubSector {
public:
    bool FUN_0041e7c3(EEAIPathSubSector *other);    // whether it's a neighbour

    unsigned char mUnknown0[0x2c];
    std::vector<EEAIPathSubSector *> mNeighbours;   // 2c
    unsigned char mUnknown3c[0x18];
    U32 mKind;                                      // 54
};

#endif
