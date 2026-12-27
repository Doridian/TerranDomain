// EECheatCodes: what is typed to cheat. "Empire Earth\EECheatCodes.cpp", RTTI.
#ifndef EE_EECHEATCODES_H
#define EE_EECHEATCODES_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EECheatCodes {
public:
    EECheatCodes();                             // makes the codes
    virtual ~EECheatCodes();

    unsigned char mUnknown4[0x18];              // two maps, from 4 and from 10
};

ASSERT_SIZE(EECheatCodes, 0x1c);

extern EECheatCodes *gCheatCodes;               // (the original's name, from a condition)

#endif
