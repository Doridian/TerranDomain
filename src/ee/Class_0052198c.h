// Class_0052198c: a player's civilization: its name and what it has bought.
// Its own name isn't known: it has no virtual functions, and nothing says it.
#ifndef EE_CLASS_0052198C_H
#define EE_CLASS_0052198C_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class Class_0052198c {
public:
    Class_0052198c();

    std::vector<U32> mUnknown0;                 // 0
    std::vector<U32> mUnknown10;                // 10
    UWideString mName;                          // 20
    U32 mUnknown34;                             // 34
    U32 mUnknown38;                             // 38
    bool mUnknown3c;                            // 3c
    bool mUnknown3d;                            // 3d
};

ASSERT_SIZE(Class_0052198c, 0x40);

#endif
