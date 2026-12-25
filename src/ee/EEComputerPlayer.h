// EEComputerPlayer and two of the managers that play for it. They aren't
// decompiled yet: this is only what units need of them. docs/COMPUTERPLAYER.md.
#ifndef EE_EECOMPUTERPLAYER_H
#define EE_EECOMPUTERPLAYER_H

#include "EEPlayer.h"

class EEComplexUnit;

class EECPResourceManager {
public:
    bool FUN_0048b367(EEComplexUnit *unit);         // finds something else to do for a citizen
};

class EECPCivilizationManager {
public:
    virtual ~EECPCivilizationManager();

    unsigned char mUnknown4[0x34];
    EECPResourceManager *mResources;                // 38
};

class EEComputerPlayer : public EEPlayer {
public:
    unsigned char mUnknownb4c[0x44];
    EECPCivilizationManager *mCivilization;         // b90
};

#endif
