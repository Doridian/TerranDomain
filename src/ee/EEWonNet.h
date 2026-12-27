// EEWonNet: the game's end of WON's lobby, DAT_00919850 (from RTTI). It isn't decompiled yet: this is only what others
// need of it.
#ifndef EE_EEWONNET_H
#define EE_EEWONNET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEWonNet {
public:
    virtual ~EEWonNet();                        // 004c5924

    void FUN_004ca0f5();                        // lets go of the two sounds it plays
    void FUN_004c86a0(S32);
    void FUN_004ca0ff(U32);                     // these two for messages 433 and 434 of the window
    void FUN_004ca114();

    unsigned char mUnknown4[0x182];
    bool mUnknown186;                           // 186 this machine is behind a firewall, for the host
    unsigned char mUnknown187[9];
};

ASSERT_SIZE(EEWonNet, 0x190);

#endif
