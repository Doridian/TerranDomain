// EEPSaveGameHeader: what a saved game says about itself (from RTTI). The list
// in front of its parts, too: docs/GAMECODE.md has the file's order.
#ifndef EE_EEPSAVEGAMEHEADER_H
#define EE_EEPSAVEGAMEHEADER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/UString.h"
#include "EEGameOptions.h"
#include "EESMMediaStrings.h"

#include <vector>

class EEPSaveGameHeader : public FSRestorable {
public:
    EEPSaveGameHeader();                        // 0053f3d8

    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    S32 FUN_0053f496(FSFile *file);             // the first part: the names and the version
    S32 FUN_0053f4ec(FSFile *file);             // the rest
    S32 FUN_0053f60a(FSFile *file);             // opens the file and reads its header
    S32 FUN_0053f69d(FSFile *file);             // writes the first part
    S32 FUN_0053f6e6(FSFile *file);             // and the rest

    UString mName;                              // 4
    UString mDescription;                       // 14
    static const U32 DAT_0082c90c;              // the version that this game writes: 0,
#ifdef PORT
    static const U32 &DAT_0082c910;             // and the edition's
#else
    static const U32 DAT_0082c910;              // and 231
#endif

    U32 mMajor;                                 // 24 the version of what comes after
    U32 mMinor;                                 // 28
    EEGameOptions mOptions;                     // 2c
    EESMMediaStrings mMedia;                    // 438 the scenario's texts
    UString mPlayers;                           // 4c4 the names of all but the first, with spaces between
    UString mDate;                              // 4d4 when it was saved: asctime's
    U32 mPlayTime;                              // 4e4 nothing sets it: 0
    S32 mPlayerCount;                           // 4e8 with the world's own (these two: our names)
    U32 mFileID;                                // 4ec the time when it was saved, to tell it from another when it is sent to those who play
    std::vector<S32> mChunks;                   // 4f0 the tags of the parts that follow

    // the names of what is saved
    static UString DAT_009199e8;
    static UString DAT_009199d0;
    static UString DAT_009199c0;
    static UString DAT_009199b0;
    static UString DAT_009199a0;
};

ASSERT_SIZE(EEPSaveGameHeader, 0x500);

#endif
