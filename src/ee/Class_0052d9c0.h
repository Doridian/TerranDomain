// Which campaign or scenario was chosen, DAT_00943518: the interface makes it
// (00665626) and the world's end deletes it. Its class's name isn't known, and it
// isn't decompiled yet: this is only what the world needs of it.
#ifndef EE_CLASS_0052D9C0_H
#define EE_CLASS_0052D9C0_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class Class_0052d9c0 {
public:
    U32 mUnknown0;
    std::vector<U32> mUnknown4;                 // 4
    U32 mUnknown14[2];
    UWideString mUnknown1c;                     // 1c
};

#endif
