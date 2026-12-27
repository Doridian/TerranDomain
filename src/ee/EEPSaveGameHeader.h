// EEPSaveGameHeader: what a saved game says about itself (from RTTI). It isn't
// decompiled yet: this is only what loading one needs of it.
#ifndef EE_EEPSAVEGAMEHEADER_H
#define EE_EEPSAVEGAMEHEADER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/UString.h"
#include "EEGameOptions.h"
#include "EESMMediaStrings.h"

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
    EEGameOptions mOptions;                     // 2c
    EESMMediaStrings mMedia;                    // 438 the scenario's texts
    unsigned char mUnknown4c4[0x24];
    S32 mPlayerCount;                           // 4e8 with the world's own (these two: our names)
    U32 mFileID;                                // 4ec for sending it to the others who play
    unsigned char mUnknown4f0[0x10];
};

ASSERT_SIZE(EEPSaveGameHeader, 0x500);

#endif
