// EEWUnitsOffMapInfo: what the interface shows of a unit that is in another
// one, and so not on the map. It isn't decompiled yet: this is only what units
// need of it.
#ifndef EE_EEWUNITSOFFMAPINFO_H
#define EE_EEWUNITSOFFMAPINFO_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEUnit;

class EEWUnitsOffMapInfo {
public:
    virtual ~EEWUnitsOffMapInfo();

    unsigned char mUnknown4[8];
    EEUnit *mUnit;                      // c
    unsigned char mUnknown10[4];
    // 14 where it is: 1 in a transport, 5 in a unit class 66, 6 in one of
    // 672, 7 in a garrison
    S32 mUnknown14;
};

ASSERT_SIZE(EEWUnitsOffMapInfo, 0x18);

#endif
