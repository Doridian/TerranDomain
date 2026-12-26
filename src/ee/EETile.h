// EETile: the game's part of a tile. It isn't decompiled yet: this is only what
// orders and doppelgangers need of it.
#ifndef EE_EETILE_H
#define EE_EETILE_H

#include "RTSTile.h"

#include <vector>

class EEDoppelganger;

class EETile : public RTSTile {
public:
    U32 FUN_00404c70() const { return mDoppelgangers.size(); }
    EEDoppelganger *GetDoppelganger(U32 index) const { return mDoppelgangers[index]; }
    void FUN_00516bb1(EEDoppelganger *doppelganger);    // one more is on it
    void FUN_00516d09(EEDoppelganger *doppelganger);    // one less

    std::vector<EEDoppelganger *> mDoppelgangers;   // 18  what players remember here
};

#endif
