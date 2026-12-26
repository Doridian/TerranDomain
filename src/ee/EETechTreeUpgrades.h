#ifndef EE_EETECHTREEUPGRADES_H
#define EE_EETECHTREEUPGRADES_H

#include "EEGameVariant.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

#include <vector>

// The technologies that change a unit or building, by the kind of effect.
struct Upgrades_005bca73 {
    Upgrades_005bca73() : mObsoleteBy(kNoTechnology) {}

    std::vector<S32> mGraphics;
    std::vector<S32> mSounds15;
    std::vector<S32> mSounds20;
    std::vector<S32> mSounds16;
    std::vector<S32> mSounds17;
    std::vector<S32> mSounds18;
    std::vector<S32> mSounds21;
    S32 mObsoleteBy;                                // what makes the one that makes it obsolete
};

ASSERT_SIZE(Upgrades_005bca73, 0x74);

// Only the technologies use it.
inline EEGameVariant *EEWorld::FUN_005be772() const
{
    return EEGameVariant::Get(mOptions.mGameVariant);
}

#endif
