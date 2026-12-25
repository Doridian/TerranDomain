// EEAIPathArea: an area of a continent for the path finding, a forest for one.
// It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIPATHAREA_H
#define EE_EEAIPATHAREA_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEAIPathArea {
public:
    void FUN_0042c935(const U2DPoint<S32> &tile, S32 least, S32 most);

    unsigned char mUnknown0[0x1c];
    S32 mUnknown1c;                             // 1c
    unsigned char mUnknown20[0x5a];
    unsigned short mID;                         // 7a
    U32 mUnknown7c;                             // 7c a time
    unsigned char mUnknown80[2];
    U16 mNumber;                                // 82
};

#endif
