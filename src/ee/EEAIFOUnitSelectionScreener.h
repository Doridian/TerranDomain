// EEAIFOUnitSelectionScreener: a test of a unit class, for who looks for one
// that the computer player can or should make.
#ifndef EE_EEAIFOUNITSELECTIONSCREENER_H
#define EE_EEAIFOUNITSELECTIONSCREENER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EETechTree.h"

class EEComputerPlayer;
class EEUnitClass;

class EEAIFOUnitSelectionScreener {
public:
    EEAIFOUnitSelectionScreener() {}                            // ee:0047bda4
    virtual ~EEAIFOUnitSelectionScreener() {}
    virtual bool FUN_0042d99d(EEUnitClass *unitClass) const = 0;      // whether it's one
};

// The ones it can make now.
class EEAIFOCurrentlyBuildableUnitScreener : public EEAIFOUnitSelectionScreener {
public:
    EEAIFOCurrentlyBuildableUnitScreener(EEComputerPlayer *player) : mPlayer(player) {}     // ee:0047a54a
    virtual ~EEAIFOCurrentlyBuildableUnitScreener() {}
    virtual bool FUN_0042d99d(EEUnitClass *unitClass) const;

    EEComputerPlayer *mPlayer;          // 4
};

ASSERT_SIZE(EEAIFOCurrentlyBuildableUnitScreener, 0x8);

// The ones that can be its favourites: for a fight, new enough, and better
// than others of the epoch.
class EEAIFOFavoriteUnitScreener : public EEAIFOUnitSelectionScreener {
public:
    EEAIFOFavoriteUnitScreener(EEComputerPlayer *player, bool inAir, bool onLand, bool onWater, S32 epoch, S32 age)
        : mPlayer(player), mAge(age), mInAir(inAir), mOnWater(onWater), mOnLand(onLand)
    {
        if (epoch >= 0 && epoch < kEpochCount)
            mEpoch = epoch;
        else
            mEpoch = 0;
#ifdef PORT
        mInSpace = false;
#endif
    }
    virtual bool FUN_0042d99d(EEUnitClass *unitClass) const;

    EEComputerPlayer *mPlayer;          // 4
    S32 mEpoch;                         // 8
    S32 mAge;                           // c   how many epochs older it can be
    bool mInAir;                        // 10
    bool mOnWater;                      // 11
    bool mOnLand;                       // 12
#ifdef PORT
    bool mInSpace;                      //      in The Art of Conquest (aoc:0042ddfb)
#endif
};

ASSERT_SIZE(EEAIFOFavoriteUnitScreener, 0x14);

#endif
