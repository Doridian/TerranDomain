// EEUIManager: the windows of the user interface. It isn't decompiled yet: this
// is only what others need of it.
#ifndef EE_EEUIMANAGER_H
#define EE_EEUIMANAGER_H

#include "../common/Types.h"

class UWideString;

// one of its windows
class Class_0060bd19 {
public:
    unsigned char mUnknown0[0x5df];
    bool mUnknown5df;                           // 5df it's to be filled anew
};

class EEUIManager {
public:
    void FUN_0065c6a9(const UWideString &text, S32, S32, S32, S32);     // a message box

    unsigned char mUnknown0[0x12c];
    Class_0060bd19 *mUnknown12c;                // 12c
    unsigned char mUnknown130[0xc];
    bool mUnknown13c;                           // 13c
};

#endif
