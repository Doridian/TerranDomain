// EETile: the game's part of a tile. It isn't decompiled yet: this is only what
// orders need of it.
#ifndef EE_EETILE_H
#define EE_EETILE_H

#include "RTSTile.h"

#include <vector>

class EEDoppelganger;

class EETile : public RTSTile {
public:
    U32 FUN_00404c70() const { return mDoppelgangers.size(); }
    EEDoppelganger *GetDoppelganger(U32 index) const { return mDoppelgangers[index]; }

    std::vector<EEDoppelganger *> mDoppelgangers;   // 18  of the units on it, for those who don't see them
};

#endif
