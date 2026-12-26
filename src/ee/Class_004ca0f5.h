// The game's own sounds and voices, DAT_00919850. Its class's name isn't known,
// and it isn't decompiled yet: this is only what the world needs of it.
#ifndef EE_CLASS_004CA0F5_H
#define EE_CLASS_004CA0F5_H

#include "../common/Types.h"

class Class_004ca0f5 {
public:
    void FUN_004ca0f5();                        // lets go of the two sounds it plays
    void FUN_004c86a0(S32);
    void FUN_004ca0ff(U32);                     // these two for messages 433 and 434 of the window
    void FUN_004ca114();

    unsigned char mUnknown0[0x186];
    bool mUnknown186;                           // 186 this machine is behind a firewall, for the host
};

#endif
