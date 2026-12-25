// EEPathManager: the searches for ways, a few steps of them each tick.
// docs/PATHFINDING.md. It isn't decompiled yet: this is only what groups need of it.
#ifndef EE_EEPATHMANAGER_H
#define EE_EEPATHMANAGER_H

#include "../common/Types.h"


class EEAutoPathRequest;
struct Passable_0061e60c;

class EEPathManager {
public:
    // searches the graph alone: the result has a reference for the caller
    EEAutoPathRequest *FUN_004a15e7(U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                    const Passable_0061e60c &passable, bool isUrgent, S32, S32, S32);
    void FUN_004a351e(EEAutoPathRequest *request);              // gives up a search
};

extern EEPathManager DAT_00917d00;

#endif
