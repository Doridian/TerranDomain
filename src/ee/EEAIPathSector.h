// EEAIPathSector: one of the squares that the path finding divides the map into,
// each in turn into subsectors. docs/PATHFINDING.md. It isn't decompiled yet: this
// is only what units need of it.
#ifndef EE_EEAIPATHSECTOR_H
#define EE_EEAIPATHSECTOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEAIPathSector {
public:
    virtual ~EEAIPathSector();

    unsigned char mUnknown4[0x3c];
    U2DPoint<S32> mUnknown40;           // 40  its place among the squares
    unsigned char mUnknown48[4];
};

ASSERT_SIZE(EEAIPathSector, 0x4c);

#endif
