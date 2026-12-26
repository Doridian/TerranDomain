// EECPUMGatherUnitsScreenBase: counts units of a kind that a computer player
// has, is making and is to make. EECPUnitManager::FUN_0048f18f asks it for each.
#ifndef EE_EECPUMGATHERUNITSSCREENBASE_H
#define EE_EECPUMGATHERUNITSSCREENBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <deque>

class EEComplexUnit;
class EEComputerPlayer;
class EEUnit;
class EEUnitClass;
struct Class_0049109b;

class EECPUMGatherUnitsScreenBase {
public:
    EECPUMGatherUnitsScreenBase(bool hasUnits, bool hasQueued, bool isEach)     // ee:0047a55c
        : mCount(0), mQueued(0), mHasUnits(hasUnits), mHasQueued(hasQueued), mIsEach(isEach)
    {
    }
    virtual ~EECPUMGatherUnitsScreenBase() {}
    virtual void FUN_0042dd0b(EEUnitClass *unitClass, Class_0049109b *queued);
    virtual void FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);     // whether they count

    S32 GetTotal() const { return mCount + mQueued; }       // (our name)

    S32 mCount;                         // 4
    S32 mQueued;                        // 8
    bool mHasUnits;                     // c   asked for those there are
    bool mHasQueued;                    // d   and those to be made
    bool mIsEach;                       // e   one by one and not by the class
};

ASSERT_SIZE(EECPUMGatherUnitsScreenBase, 0x10);

class EECPUGatherHeroesCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherHeroesCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
    {
        mPlayer = player;
    }
    virtual void FUN_0042dd0b(EEUnitClass *unitClass, Class_0049109b *queued);
    virtual void FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    EEComputerPlayer *mPlayer;          // 10
};

#endif
