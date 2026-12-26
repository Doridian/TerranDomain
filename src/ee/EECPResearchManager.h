// EECPResearchManager: what a computer player researches next. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECPRESEARCHMANAGER_H
#define EE_EECPRESEARCHMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EECPResearchManager {
public:
    virtual ~EECPResearchManager();

    void FUN_00486977(S32 technology);              // the player has a technology

    unsigned char mUnknown4[0x116];
    bool mIsActive;                     // 11a  it has chosen the task
    unsigned char mUnknown11b;
};

ASSERT_SIZE(EECPResearchManager, 0x11c);

#endif
