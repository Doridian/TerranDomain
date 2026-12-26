// EEMusicManager: the thread that chooses the music. It isn't decompiled yet: this
// is only what the world needs of it.
#ifndef EE_EEMUSICMANAGER_H
#define EE_EEMUSICMANAGER_H

#include "../common/Types.h"

class EEMusicManager {
public:
    virtual ~EEMusicManager();

    void FUN_0052721c();
    void FUN_0052723c(U32);                     // what to play next
    void FUN_005272b5();                        // starts it
};

#endif
