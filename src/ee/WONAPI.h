// What the game's side reads of WON's library, which isn't decompiled: an entry of the lobby's directory and who is
// signed in (both from RTTI). The fields' names are ours.
#ifndef EE_WONAPI_H
#define EE_WONAPI_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "WONCDKey.h"

#include <string>

namespace WONAPI {

// An address
struct Class_006aca30 {
    bool mUnknown0;
    std::string mUnknown4;
    U32 mUnknown14[4];
    bool mUnknown24;
};

ASSERT_SIZE(Class_006aca30, 0x28);

// A server, or a directory with more of them
class DirEntity : public RefCount {
public:
    virtual ~DirEntity();                       // 006db260

    Class_006aca30 FUN_006db3d0() const;        // where it is, if it's a server

    U32 mUnknown8;
    std::wstring mPath;                         // c
    std::wstring mName;                         // 1c
    std::wstring mDisplayName;                  // 2c what is shown instead of the name, if it has it
    unsigned char mUnknown3c[0x40];
};

ASSERT_SIZE(DirEntity, 0x7c);

class AuthContext : public RefCount {
public:
    virtual ~AuthContext();                     // 00685b60

    unsigned char mUnknown8[0x48];
    std::wstring mUserName;                     // 50 of the account
    unsigned char mUnknown60[0x60];
};

ASSERT_SIZE(AuthContext, 0xc0);

}

std::string FUN_006a17e0(const std::wstring &text);     // the same with a byte for each character

#endif
