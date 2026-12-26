// EEAIFOUnitsToKillScoringBase: which of its own units a computer player can
// do without, to make room for others.
#ifndef EE_EEAIFOUNITSTOKILLSCORINGBASE_H
#define EE_EEAIFOUNITSTOKILLSCORINGBASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComplexUnit;

class EEAIFOUnitsToKillScoringBase {
public:
    virtual ~EEAIFOUnitsToKillScoringBase() {}
    // how well a unit can go, the higher the better: a citizen (by what it
    // does and gathers), a soldier (by what it is), a transport
    virtual S32 FUN_0042ce80(EEComplexUnit *unit);
    virtual S32 FUN_0042cd06(EEComplexUnit *unit);
    virtual S32 FUN_0042ce13(EEComplexUnit *unit);
    virtual bool FUN_0042cf5e(EEComplexUnit *unit) = 0;     // whether it can go at all
    virtual S32 FUN_0042cfb5(EEComplexUnit *unit) = 0;      // the one of the three that is for it

    S32 mPopulation;                    // 4   how much is to go
    S32 mCitizens;                      // 8   how many of these can go at most
    S32 mTransports;                    // c   and of these
};

class EEComputerPlayer;

// To make room for soldiers
class EEAIFOUnitsToKillForMilitary : public EEAIFOUnitsToKillScoringBase {
public:
    EEAIFOUnitsToKillForMilitary(EEComputerPlayer *player, S32 citizens, S32 transports, S32 soldiers);
    virtual bool FUN_0042cf5e(EEComplexUnit *unit);
    virtual S32 FUN_0042cfb5(EEComplexUnit *unit);

    S32 mSoldiers;                      // 10  and of what fights
    EEComputerPlayer *mPlayer;          // 14
};

ASSERT_SIZE(EEAIFOUnitsToKillForMilitary, 0x18);

// how many citizens a computer player has beyond the share of its population
// that it wants; also their share, and how many there are
S32 FUN_0042d017(EEComputerPlayer *player, float *share, S32 *count);
S32 FUN_0042d0de(EEComputerPlayer *player);

#endif
