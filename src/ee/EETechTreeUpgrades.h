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
    Upgrades_005bca73(const Upgrades_005bca73 &other)
    {
        mGraphics = other.mGraphics;
        mSounds15 = other.mSounds15;
        mSounds20 = other.mSounds20;
        mSounds16 = other.mSounds16;
        mSounds17 = other.mSounds17;
        mSounds18 = other.mSounds18;
        mSounds21 = other.mSounds21;
        mObsoleteBy = other.mObsoleteBy;
    }
    ~Upgrades_005bca73()
    {
        mGraphics.clear();
        mSounds15.clear();
        mSounds20.clear();
        mSounds16.clear();
        mSounds17.clear();
        mSounds18.clear();
        mSounds21.clear();
    }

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
