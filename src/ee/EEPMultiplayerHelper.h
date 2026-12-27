// EEPMultiplayerHelper: the physics thread and how far the communications have got, as a
// saved game has them (from RTTI).
#ifndef EE_EEPMULTIPLAYERHELPER_H
#define EE_EEPMULTIPLAYERHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"

class EEPMultiplayerHelper : public FSPersistent {
public:
    EEPMultiplayerHelper();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEPMultiplayerHelper();
    virtual FSPersistent *CreateDefault() const;
};

ASSERT_SIZE(EEPMultiplayerHelper, 8);

#endif
