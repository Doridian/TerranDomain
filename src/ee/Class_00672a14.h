// Class_00672a14: what a campaign's archive says about it. Only what others need of it is here so far.
#ifndef EE_CLASS_00672A14_H
#define EE_CLASS_00672A14_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class Class_00672a14 {
public:
    Class_00672a14();

    const UWideString &FUN_00672f82() const;        // its picture's name
    const std::vector<UWideString> &FUN_00672f8e() const;   // its scenarios
    const UWideString &FUN_00672f86() const;        // its title
    const UWideString &FUN_00672f98() const;        // what it says about itself
    bool FUN_00672f9f(const UWideString &file, UWideString &unknown, bool);  // reads the archive

private:
    std::vector<UWideString> mUnknown0;     // 0
    UWideString mUnknown10;                 // 10
    UWideString mUnknown24;                 // 24
    UWideString mUnknown38;                 // 38
    UWideString mTitle;                     // 4c (our name)
    UWideString mUnknown60;                 // 60
    UWideString mUnknown74;                 // 74
    UWideString mUnknown88;                 // 88
    UWideString mDescription;               // 9c (our name)
};

ASSERT_SIZE(Class_00672a14, 0xb0);

#endif
