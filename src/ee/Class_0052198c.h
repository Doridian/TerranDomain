// Class_0052198c: a player's civilization: its name and what it has bought.
// Its own name isn't known: it has no virtual functions, and nothing says it.
#ifndef EE_CLASS_0052198C_H
#define EE_CLASS_0052198C_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class EEPlayer;
class FSFile;

class Class_0052198c {
public:
    Class_0052198c();

    S32 FUN_00521b50(U32 major, U32 minor, FSFile &file);       // loads it
    S32 FUN_00521df2(FSFile &file);             // saves it
    void FUN_00521d1a(EEPlayer *player, U32 major, U32 minor);      // after loading everything
    void FUN_00521b3f(U32 points);              // more of them, given by a scenario
    void FUN_00521ea7(S32 value);
    void FUN_00521c9c(const std::vector<unsigned short> &bought, U32 player, bool);
    void FUN_00521eb4(const UWideString &name);
    const std::vector<unsigned short> &FUN_00672f8e() const { return mUnknown0; }
    bool FUN_00521b09() const { return mUnknown3c; }
    bool FUN_00521b3b() const;
    S32 FUN_00521da5(EEPlayer *player, U32 major, U32 minor);   // gives the player what it has bought
    void FUN_00521cd2();
    UWideString GetName() const { return mName; }   // (our name)
    U32 FUN_004aab0a() const { return mUnknown34; }

    std::vector<unsigned short> mUnknown0;      // 0   what it has bought
    std::vector<unsigned short> mUnknown10;     // 10
    UWideString mName;                          // 20
    U32 mUnknown34;                             // 34
    U32 mUnknown38;                             // 38
    bool mUnknown3c;                            // 3c
    bool mUnknown3d;                            // 3d
};

ASSERT_SIZE(Class_0052198c, 0x40);

#endif
