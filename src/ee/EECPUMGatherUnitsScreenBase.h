// EECPUMGatherUnitsScreenBase: counts units of a kind that a computer player
// has, is making and is to make. EECPUnitManager::FUN_0048f18f asks it for each.
// The kinds are the classes after it.
#ifndef EE_EECPUMGATHERUNITSSCREENBASE_H
#define EE_EECPUMGATHERUNITSSCREENBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <deque>

class EEComplexUnit;
class EEComputerPlayer;
class EEUnit;
class EEUnitClass;
struct QueuedUnits_0049014f;

// Each says of what it's asked for whether it counts.
class EECPUMGatherUnitsScreenBase {
public:
    EECPUMGatherUnitsScreenBase(bool hasUnits, bool hasQueued, bool isEach)     // ee:0047a55c
        : mCount(0), mQueued(0), mHasUnits(hasUnits), mHasQueued(hasQueued), mIsEach(isEach)
    {
    }
    virtual ~EECPUMGatherUnitsScreenBase() {}
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);    // those to be made
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);     // all of a class

    S32 GetTotal() const { return mCount + mQueued; }       // (our name)

    S32 mCount;                         // 4
    S32 mQueued;                        // 8
    bool mHasUnits;                     // c   asked for those there are
    bool mHasQueued;                    // d   and those to be made
    bool mIsEach;                       // e   one by one and not by the class
};

ASSERT_SIZE(EECPUMGatherUnitsScreenBase, 0x10);

// Those of the hero class type.
class EECPUGatherHeroesCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherHeroesCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
    {
        mPlayer = player;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
};

// Citizens and fishing boats.
class EECPUGatherCitizenUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherCitizenUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
    {
        mPlayer = player;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
};

// Aircraft carriers. The name has no r in the original.
class EECPUGatheAircraftCarriersCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatheAircraftCarriersCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
    {
        mPlayer = player;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
};

// What fights (EECPCombatManager::FUN_00470823), or the places it takes.
class EECPUGatherMilitaryUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherMilitaryUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued, bool isPlaces);
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
    bool mIsPlaces;                     // 14
};

class EECPUGatherTransportUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherTransportUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued);
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
};

// Where those of a class are to be made that will be.
class EECPUGatherUnitsOfTypeAndTownAndContinent : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherUnitsOfTypeAndTownAndContinent()
        : EECPUMGatherUnitsScreenBase(false, true, false), mContinent(0), mTown(0), mUnitClass(0)
    {
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit) { return false; }
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units) { return false; }

    void FUN_00481b13();                // forgets what it found

    U16 mContinent;                     // 10  the last ones' QueuedUnits_0049014f::mContinent
    S32 mTown;                          // 14  and mTown
    U32 mUnitClass;                     // 18
};

// Those of a class, or of a mField_224; 0 for any other.
class EECPUGatherSpecialUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherSpecialUnitsCount(EEComputerPlayer *player, S32 unitClass, S32 family, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false), mPlayer(player)
    {
        mUnitClass = unitClass;
        mFamily = family;
    }
    void Set(S32 unitClass, S32 family)         // to count others (our name)
    {
        mCount = 0;
        mQueued = 0;
        mUnitClass = unitClass;
        mFamily = family;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
    S32 mUnitClass;                     // 14
    S32 mFamily;                        // 18
};

#endif
