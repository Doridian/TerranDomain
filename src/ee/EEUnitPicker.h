// EEUnitPicker: which units are at a place of the screen. It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EEUNITPICKER_H
#define EE_EEUNITPICKER_H

#include "../common/Types.h"

#include <vector>

class EEPlayer;
class EEUnit;
class GE2DPoint;
class GERectangle;
class TSCriticalSection;

class EEUnitPicker {
public:
    void FUN_0050f589(const GERectangle &rectangle, EEPlayer *player, U32 kinds, std::vector<U32> &unitIDs);

    void FUN_0050f663();                        // empties it
    EEUnit *FUN_0050ec37(const GE2DPoint &mouse, U32);      // the one under the mouse, with a reference more

    unsigned char mUnknown0[0x29c];
    TSCriticalSection *mUnknown29c;             // 29c

    static EEUnitPicker DAT_009125d8;
};

#endif
