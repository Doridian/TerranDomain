// EEPMultiplayerHelper: the physics thread and how far the communications have got, as a
// saved game has them (from RTTI).
#ifndef EE_EEPMULTIPLAYERHELPER_H
#define EE_EEPMULTIPLAYERHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/UString.h"

class EEPMultiplayerHelper : public FSPersistent {
public:
    EEPMultiplayerHelper();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEPMultiplayerHelper();
    virtual FSPersistent *CreateDefault() const;

    // the names of what is saved
    static UString DAT_00919948;
    static UString DAT_00919930;
    static UString DAT_00919920;
    static UString DAT_00919910;
    static UString DAT_00919900;
    static UString DAT_009198f0;
    static UString DAT_009198e0;
    static UString DAT_009198d0;
};

ASSERT_SIZE(EEPMultiplayerHelper, 8);

#endif
