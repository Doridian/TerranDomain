// EEPlayer: a player of the game. It isn't decompiled yet: this is only what
// others need of it.
#ifndef EE_EEPLAYER_H
#define EE_EEPLAYER_H

#include "../common/Types.h"

class EEButtonObject;

class EEPlayer {
public:
    void FUN_0055c0a2(S32 object);
    void FUN_00555a56(S32 object, EEButtonObject *button, S32);

    static EEPlayer *DAT_00918374[];                // by its number
};

#endif
