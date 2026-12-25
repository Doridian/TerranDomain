// EEMiniMap: the small map. It isn't decompiled yet: this is only what units need
// of it.
#ifndef EE_EEMINIMAP_H
#define EE_EEMINIMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"

class EEUnit;
class GE2DPoint;

class EEMiniMap {
public:
    void FUN_0051426e(S32 x, S32 y);                                        // a tile is seen
    void FUN_005141e9(S32 x, S32 y);                                        // by one unit less
    void FUN_00515d68(EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY);      // a unit moves
    void FUN_00519bc1(const GE2DPoint &where);                              // a flare
    void FUN_005141e9(S32 x, S32 y);                                        // a tile that nobody shows any more
    void FUN_0051426e(S32 x, S32 y);                                        // and one shown

    void ShowEvent(float x, float y)                                        // (our name)
    {
        mUnknown1216c = x;
        mUnknown12170 = y;
        mUnknown12185 = true;
    }

    unsigned char mUnknown0[0x1216c];
    float mUnknown1216c;                                                    // 1216c the place of the last event
    float mUnknown12170;                                                    // 12170
    unsigned char mUnknown12174[0x11];
    bool mUnknown12185;                                                     // 12185 whether it shows it
    unsigned char mUnknown12186[2];
};

ASSERT_SIZE(EEMiniMap, 0x12188);

extern EEMiniMap *DAT_009428a8;

#endif
