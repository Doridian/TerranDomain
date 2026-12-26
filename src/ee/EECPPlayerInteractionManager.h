// EECPPlayerInteractionManager: what a computer player says to a person. It
// isn't decompiled yet: this is only what others need of it.
#ifndef EE_EECPPLAYERINTERACTIONMANAGER_H
#define EE_EECPPLAYERINTERACTIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComputerPlayer;

class EECPPlayerInteractionManager {
public:
    EECPPlayerInteractionManager(EEComputerPlayer *player);
    virtual ~EECPPlayerInteractionManager();

    // says one of its messages, but not the same one again before so many ms
    // are over (our names)
    void FUN_00484eb3(S32 message, U32 pause);

    unsigned char mUnknown4[0x1c];
    EEComputerPlayer *mPlayer;          // 20
    U32 mUnknown24;                     // 24   its player's mUnknownca0
    bool mUnknown28;                    // 28
};

ASSERT_SIZE(EECPPlayerInteractionManager, 0x2c);

#endif
