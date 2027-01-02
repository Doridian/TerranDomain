// EECPIntelligence: what a computer player knows about the players, itself
// too: a file for each. It's all counted from the player's own list of units,
// seen or not (docs/COMPUTERPLAYER.md).
#ifndef EE_EECPINTELLIGENCE_H
#define EE_EECPINTELLIGENCE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "EECPILocation.h"
#include "EEPlayer.h"

#include <map>
#include <vector>

class EECPIArmy;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;

class EECPIntelligencePlayerFile {
public:
    // (our names) how many units of a class, and of a mField_224
    struct ClassCount {
        ClassCount() {}
        ClassCount(const ClassCount &other)
        {
            mUnitClass = other.mUnitClass;
            mCount = other.mCount;
            mFamily = other.mFamily;
        }
        ClassCount &operator=(const ClassCount &other)
        {
            mUnitClass = other.mUnitClass;
            mCount = other.mCount;
            mFamily = other.mFamily;
            return *this;
        }

        S32 mCount;
        U32 mUnitClass;
        S32 mFamily;
    };
    struct FamilyCount {
        FamilyCount() {}
        FamilyCount(const FamilyCount &other)
        {
            mFamily = other.mFamily;
            mCount = other.mCount;
        }
        FamilyCount &operator=(const FamilyCount &other)
        {
            mFamily = other.mFamily;
            mCount = other.mCount;
            return *this;
        }

        S32 mCount;
        S32 mFamily;
    };

    EECPIntelligencePlayerFile(EEComputerPlayer *computer, EEPlayer *player);
    virtual ~EECPIntelligencePlayerFile();

    void FUN_0047c94a(EEComplexUnit *unit);         // puts a soldier on land into an army, or makes it one
    // counts the player's units, all there are; twice a minute unless isNow
    void FUN_0047cbcc(EEComputerPlayer *computer, bool isNow, bool withArmies);
    U32 FUN_0047d060();                             // deletes the armies
    void FUN_0047d06b();                            // empties it
    KEPT FUN_0047d0d9(float value);                // 2.5 times that
    S32 FUN_0047d0e6(S32 family) const;                   // how many units of a mField_224
#ifdef PORT
    void FUN_0047d11c(std::vector<EEComplexUnit *> &units, U16 continent, bool isInSpace = false);  // or in space
#else
    void FUN_0047d11c(std::vector<EEComplexUnit *> &units, U16 continent);  // what can be on water, on a continent; 0: all
#endif
    // its places to attack: buildings, or units if it has none, one for each region of the influence
    // table, the strongest region first
    void FUN_0047d258(std::vector<EECPILocation> &places, S32);
    S32 FUN_0047d5c4(S32 x, S32 y, S32 distance);   // how strong it is around a tile, in regions both ways
    void FUN_0047d675(EEUnit *unit);                // counts one in mFamilies
    void FUN_0047d6d9(EEUnit *unit);                // in mClasses, and in the powers
    void FUN_0047d7ed(EEUnit *unit);                // and in all of it
    void FUN_0047d1c0(U16 continent, std::vector<EEComplexUnit *> &units);  // all its units there

    U32 FUN_0040dd91() const { return mArmies.size(); }

    // (our names) how strong it is, and which share of that flies or is at sea
    U32 GetPower() const { return mAirPower + mLandPower + mNavalPower; }
    KEPT GetAirPart() const { return (float)mAirPower / (mLandPower + mNavalPower + mAirPower); }
    KEPT GetNavalPart() const { return (float)mNavalPower / (mAirPower + mLandPower + mNavalPower); }

    std::vector<EECPIArmy *> mArmies;               // 4
    std::vector<ClassCount> mClasses;               // 14   the most numerous first
    std::vector<FamilyCount> mFamilies;             // 24
    U2DRectangle<S32> mBounds;                      // 34   around its units (our name)
    EEPlayer *mPlayer;                              // 44
    EEComputerPlayer *mComputer;                    // 48   whose this is
    float mStrength;                                // 4c   how many soldiers it has
    U32 mNavalPower;                                // 50   the sums of the mField_370 of its ships,
    U32 mLandPower;                                 // 54   of what goes on land
    U32 mAirPower;                                  // 58   and of what flies
    U32 mNextUpdate;                                // 5c
    S32 mUnknown60;                                 // 60
    S32 mUnknown64;                                 // 64
    S32 mUnknown68;                                 // 68
    S32 mBuildingCount;                             // 6c
    U32 mCitizenCount;                              // 70
    S32 mShipCount;                                 // 74
    S32 mAircraftCount;                             // 78
    S32 mLandCount;                                 // 7c
    S32 mUnknown80;                                 // 80   how much of the time its team's wonders have to stand is left, %
    S32 mUnknown84;                                 // 84
    S32 mHitPoints;                                 // 88
    S32 mGatherers[7];                              // 8c   the places its citizens gather at, by the resource
    S32 mUnknowna8;                                 // a8
#ifdef PORT
    // of what fights in space, in The Art of Conquest (5c and 84 there)
    U32 mSpacePower;
    S32 mSpaceCount;
#endif
};

ASSERT_SIZE(EECPIntelligencePlayerFile, 0xac);

// Classes: those of the least numerous family first, and in one the least
// numerous first
class EEAIFOIntelligenceAIFamilyAndUnitTypeSorter {
public:
    EEAIFOIntelligenceAIFamilyAndUnitTypeSorter(EECPIntelligencePlayerFile *file) { mFile = file; }
    EEAIFOIntelligenceAIFamilyAndUnitTypeSorter(const EEAIFOIntelligenceAIFamilyAndUnitTypeSorter &other) { mFile = other.mFile; }
    virtual ~EEAIFOIntelligenceAIFamilyAndUnitTypeSorter() {}
    bool operator()(const EECPIntelligencePlayerFile::ClassCount &a,
                    const EECPIntelligencePlayerFile::ClassCount &b) const;     // ee:0047f3f5

    EECPIntelligencePlayerFile *mFile;              // 4
};

class EECPIntelligence {
public:
    EECPIntelligence(EEComputerPlayer *player);
    virtual ~EECPIntelligence();

    EECPIntelligencePlayerFile *FUN_0044471f(EEPlayer *player)      // made when there's none
    {
        std::map<U32, EECPIntelligencePlayerFile *>::iterator at = mFiles.find(player->GetPlayerNumber());

        if (at != mFiles.end())
            return (*at).second;
        return FUN_0047d90b(mPlayer, player);
    }
    // one with its units counted, made when there is none
    EECPIntelligencePlayerFile *FUN_0047d90b(EEComputerPlayer *computer, EEPlayer *player);
    EEPlayer *FUN_0047d99a(EEPlayer *player);                   // any of its enemies, by chance; without one player 0

    EEComputerPlayer *mPlayer;                                  // 4
    std::map<U32, EECPIntelligencePlayerFile *> mFiles;         // 8   by the player's number
};

ASSERT_SIZE(EECPIntelligence, 0x14);

#endif
