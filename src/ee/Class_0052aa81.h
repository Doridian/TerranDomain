// What the game keeps in the registry (its class's name isn't known). It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_CLASS_0052AA81_H
#define EE_CLASS_0052AA81_H

#include "../common/Types.h"
#include "../lle/UWideString.h"

class Class_0052aa81 {
public:
    void FUN_0052aa81();                        // writes it

    unsigned char mUnknown0[0x44c];
    UWideString mUnknown44c;                    // 44c the last saved game
    unsigned char mUnknown460[0x130];
    U32 mUnknown590;                            // 590 how many games to save by itself
    U32 mUnknown594;                            // 594 and after how much time each, in milliseconds
};

#endif
