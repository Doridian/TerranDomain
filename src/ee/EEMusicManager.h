// EEMusicManager: the thread that chooses the music. It isn't decompiled yet: this
// is only what the world needs of it.
#ifndef EE_EEMUSICMANAGER_H
#define EE_EEMUSICMANAGER_H

#include "../common/Types.h"

class SEConductor;

class EEMusicManager {
public:
    EEMusicManager(SEConductor *conductor, S32 inThreadPriority);
    virtual ~EEMusicManager();

    void FUN_0052721c();
    void FUN_0052723c(U32);                     // what to play next
    void FUN_005272b5();                        // starts it
    void FUN_00527466();                        // stops it
    U32 GetMood() const { return mMood; }       // (our name)

    unsigned char mUnknown4[0x44];
    U32 mMood;                                  // 48 what is played: 1 peace to 3 battle (our name)
};

#endif
