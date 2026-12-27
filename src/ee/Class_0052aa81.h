// What the game keeps in the registry (its class's name isn't known). It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_CLASS_0052AA81_H
#define EE_CLASS_0052AA81_H

#include "../common/Types.h"
#include "../lle/UWideString.h"

class EEGameOptions;

class Class_0052aa81 {
public:
    void FUN_0052aa81();                        // writes it
    void FUN_0052bc48(const EEGameOptions &options);        // keeps those of a random map, for the next time

    float GetUnknown500() const { return mUnknown500; }
    U32 GetUnknown578() const { return mUnknown578; }

    unsigned char mUnknown0[0x44c];
    UWideString mUnknown44c;                    // 44c the last saved game
    unsigned char mUnknown460[0xa0];
    float mUnknown500;                          // 500 an option: how fast the mouse moves the camera
    unsigned char mUnknown504[0x74];
    U32 mUnknown578;                            // 578 EEServer's constructor gets it
    unsigned char mUnknown57c[0x14];
    U32 mUnknown590;                            // 590 how many games to save by itself
    U32 mUnknown594;                            // 594 and after how much time each, in milliseconds
};

#endif
