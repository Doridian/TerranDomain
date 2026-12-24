// EEUnitPicker: which units are at a place of the screen. It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EEUNITPICKER_H
#define EE_EEUNITPICKER_H

#include "../common/Types.h"

#include <vector>

class EEPlayer;
class GERectangle;

class EEUnitPicker {
public:
    void FUN_0050f589(const GERectangle &rectangle, EEPlayer *player, U32 kinds, std::vector<U32> &unitIDs);

    static EEUnitPicker DAT_009125d8;
};

#endif
