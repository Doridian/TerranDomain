// EECPIntelligence: what a computer player knows about the players, itself
// too: a file for each. It isn't decompiled yet: this is only what others need
// of it.
#ifndef EE_EECPINTELLIGENCE_H
#define EE_EECPINTELLIGENCE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "EECPILocation.h"

#include <map>
#include <vector>

class EECPIArmy;
class EEComputerPlayer;
class EEPlayer;

class EECPIntelligencePlayerFile {
public:
    // (our names) how many units of a class, and of a mField_224
    struct ClassCount {
        S32 mCount;
        U32 mUnitClass;
        S32 mFamily;
    };
    struct FamilyCount {
        S32 mCount;
        S32 mFamily;
    };

    EECPIntelligencePlayerFile(EEComputerPlayer *computer, EEPlayer *player);
    virtual ~EECPIntelligencePlayerFile();

    // counts the player's units, all there are; twice a minute unless isNow
    void FUN_0047cbcc(EEComputerPlayer *computer, bool isNow, bool withArmies);
    float FUN_0047d0d9(float sight) const;          // how far a group looks whose unit sees that far
    S32 FUN_0047d0e6(S32 family);                   // how many units of a mField_224
    void FUN_0047d11c(std::vector<EEComplexUnit *> &units, U16 continent);  // the buildings that make towns, on a continent; 0: all
    // its places to attack, the least defended first
    void FUN_0047d258(std::vector<EECPILocation> &places, S32);
    void FUN_0047d1c0(U16 continent, std::vector<EEComplexUnit *> &units);  // all its units there

    // (our names) how strong it is, and which share of that flies or is at sea
    U32 GetPower() const { return mAirPower + mLandPower + mNavalPower; }
    float GetAirPart() const { return (float)mAirPower / (mLandPower + mNavalPower + mAirPower); }
    float GetNavalPart() const { return (float)mNavalPower / (mAirPower + mLandPower + mNavalPower); }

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
    S32 mCitizenCount;                              // 70
    S32 mShipCount;                                 // 74
    S32 mAircraftCount;                             // 78
    S32 mLandCount;                                 // 7c
    S32 mUnknown80;                                 // 80   how near it is to a victory by wonders, %
    S32 mUnknown84;                                 // 84
    S32 mHitPoints;                                 // 88
    S32 mGatherers[7];                              // 8c   by the resource
    S32 mUnknowna8;                                 // a8
};

ASSERT_SIZE(EECPIntelligencePlayerFile, 0xac);

class EECPIntelligence {
public:
    EECPIntelligence(EEComputerPlayer *player);
    virtual ~EECPIntelligence();

    EECPIntelligencePlayerFile *FUN_0044471f(EEPlayer *player);     // made when there's none
    // one with its units counted, made when there is none
    EECPIntelligencePlayerFile *FUN_0047d90b(EEComputerPlayer *computer, EEPlayer *player);
    EEPlayer *FUN_0047d99a(EEPlayer *player);                   // any of its enemies, by chance; without one player 0

    EEComputerPlayer *mPlayer;                                  // 4
    std::map<U32, EECPIntelligencePlayerFile *> mFiles;         // 8   by the player's number
};

ASSERT_SIZE(EECPIntelligence, 0x14);

#endif
