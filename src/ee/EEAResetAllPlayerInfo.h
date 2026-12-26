// EEAResetAllPlayerInfo: shows the civilization and epochs of players anew (from RTTI).
#ifndef EE_EEARESETALLPLAYERINFO_H
#define EE_EEARESETALLPLAYERINFO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

#include <vector>

class EEAResetAllPlayerInfo : public EEAction {
public:
    EEAResetAllPlayerInfo(std::vector<U32> players) : mPlayers(players) {}
    virtual ~EEAResetAllPlayerInfo() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    std::vector<U32> mPlayers;      // c  their numbers
};

ASSERT_SIZE(EEAResetAllPlayerInfo, 0x1c);

#endif
