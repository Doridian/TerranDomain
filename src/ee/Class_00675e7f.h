// The campaigns a user has played, in a file of his (the class's name isn't
// known). It isn't decompiled yet: this is only what others need of it.
#ifndef EE_CLASS_00675E7F_H
#define EE_CLASS_00675E7F_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class Class_00675e7f {
public:
    Class_00675e7f();
    ~Class_00675e7f();

    // reads the user's file for a campaign, by its archive's number; an error if there is none
    S32 FUN_0067650f(const UWideString &user, const UWideString &campaign, U32 number, bool);
    void FUN_00675f19(std::vector<UWideString> &scenarios) const;       // those that are finished
    void FUN_00675f8a(const UWideString &user, const UWideString &campaign, const UWideString &scenario, U32);
    void FUN_006769f7(const UWideString &user, const UWideString &campaign, const UWideString &scenario, U32);

    std::vector<UWideString> mUnknown0;         // 0  the scenarios that are finished
    std::vector<UWideString> mUnknown10;        // 10
    std::vector<S32> mUnknown20;                // 20
    U32 mUnknown30;                             // 30 how many
};

ASSERT_SIZE(Class_00675e7f, 0x34);

#endif
