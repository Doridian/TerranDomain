// EEMiniMap: the small map. It isn't decompiled yet: this is only what units need
// of it.
#ifndef EE_EEMINIMAP_H
#define EE_EEMINIMAP_H

#include "../common/Types.h"

class EEUnit;
class GE2DPoint;

class EEMiniMap {
public:
    void FUN_0051426e(S32 x, S32 y);                                        // a tile is seen
    void FUN_005141e9(S32 x, S32 y);                                        // by one unit less
    void FUN_00515d68(EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY);      // a unit moves
    void FUN_00519bc1(const GE2DPoint &where);                              // a flare
};

extern EEMiniMap *DAT_009428a8;

#endif
