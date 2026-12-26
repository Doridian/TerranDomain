// EECPCombatStrategy: how large a group of a computer player's soldiers is to
// be, and of what. "EECPCombatStrategy" by its RTTI.
#ifndef EE_EECPCOMBATSTRATEGY_H
#define EE_EECPCOMBATSTRATEGY_H

#include "EECPUnitRequirement.h"

#include <vector>

class EECPIntelligencePlayerFile;

// EECPCombatStrategy::mKind (our names)
enum {
    kStrategyAttack = 0,
    kStrategyDefense = 1,
    kStrategyDeathmatchAttack = 4,      // with everything it has the resources for
    kStrategyDeathmatchDefense = 5
};

class EECPCombatStrategy {
public:
    EECPCombatStrategy();
    EECPCombatStrategy(const EECPCombatStrategy &other);
    virtual ~EECPCombatStrategy();

    U32 FUN_00473b9e() const { return mRequirements.size(); }
    void FUN_00473ca7();                            // empties it
    // deals its size out to air, sea and land by their shares
    void FUN_00473ce2(EECPIntelligencePlayerFile *own, EECPIntelligencePlayerFile *enemy);
    EECPCombatStrategy *FUN_00473e71() const;       // a copy
    void FUN_00497401();                            // one of its units was found
    std::vector<EECPUnitRequirement> &FUN_0049740f() { return mRequirements; }

    float GetAirShare() const { return mAirShare; }     // (our names)
    float GetNavalShare() const { return mNavalShare; }
    float GetLandShare() const { return mLandShare; }

    std::vector<EECPUnitRequirement> mRequirements; // 4
    float mAirShare;                                // 14
    float mNavalShare;                              // 18
    float mLandShare;                               // 1c
    S32 mUnknown20;                                 // 20
    U16 mUnknown24;                                 // 24
    S32 mSize;                                      // 28   how many units
    S32 mLeft;                                      // 2c   how many of them are still to be found
    S32 mAirCount;                                  // 30   and how many that fly,
    S32 mNavalCount;                                // 34   at sea
    S32 mLandCount;                                 // 38   and on land
    S32 mKind;                                      // 3c   kStrategyAttack and so on
    bool mUsesFavorites;                            // 40   its favourites are what's missing
};

ASSERT_SIZE(EECPCombatStrategy, 0x44);

#endif
