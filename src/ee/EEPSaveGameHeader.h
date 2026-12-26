// EEPSaveGameHeader: what a saved game says about itself (from RTTI). It isn't
// decompiled yet: this is only what loading one needs of it.
#ifndef EE_EEPSAVEGAMEHEADER_H
#define EE_EEPSAVEGAMEHEADER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/UString.h"

class EEPSaveGameHeader : public FSRestorable {
public:
    EEPSaveGameHeader();                        // 0053f3d8
    ~EEPSaveGameHeader();                       // 004b029a

    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    S32 FUN_0053f60a(FSFile *file);             // opens the file and reads its header

    UString mName;                              // 4
    UString mDescription;                       // 14
    static const U32 DAT_0082c90c;              // the version that this game writes: 0,
    static const U32 DAT_0082c910;              // and 231

    U32 mMajor;                                 // 24 the version of what comes after
    U32 mMinor;                                 // 28
    unsigned char mUnknown2c[0x4d4];
};

ASSERT_SIZE(EEPSaveGameHeader, 0x500);

#endif
