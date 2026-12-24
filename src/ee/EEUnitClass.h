// EEUnitClass: a kind of unit, made from a row of dbobjects. It isn't
// decompiled yet: this is only what the tables need of it.
#ifndef EE_EEUNITCLASS_H
#define EE_EEUNITCLASS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEButtonObject;

class EEUnitClass {
public:
    static EEUnitClass *DAT_009418a0[768];      // by dbobjects.index; NULL for a deleted row

    unsigned char mUnknown[0x3e0];
    EEButtonObject *mButton;
    unsigned char mUnknown3e4[0x244];
};

ASSERT_SIZE(EEUnitClass, 0x628);

#endif
