// What a computer player counts, and gives up, for its defence in The Art of Conquest (names of the classes by RTTI).
#ifndef AOC_EECPSPACEDEFENSE_H
#define AOC_EECPSPACEDEFENSE_H

#include "../ee/EECPDefenseCommander.h"
#include "../ee/EECPUMGatherUnitsScreenBase.h"

// Those there are and that are to be made, of the classes that IsOne names (our name)
class EECPUGatherByClassCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherByClassCount() : EECPUMGatherUnitsScreenBase(true, true, false) {}
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);
    virtual bool FUN_0042dd24(EEUnit *unit);
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);

    virtual bool IsOne(const EEUnitClass *unitClass) const = 0;
};

// Ships and fighters in space
class EECPUGatherSpaceUnitsCount : public EECPUGatherByClassCount {
public:
    virtual bool IsOne(const EEUnitClass *unitClass) const;                     // aoc:00477ae5
};

// Planes of carriers
class EECPUGatherCarrierFightersCount : public EECPUGatherByClassCount {
public:
    virtual bool IsOne(const EEUnitClass *unitClass) const;                     // aoc:0047b880
};

// To make room for ships in space: citizens
class EEAIFOUnitsToKillForSpaceMaintenance : public EEAIFOUnitsToKillForNavalMaintenance {
public:
    EEAIFOUnitsToKillForSpaceMaintenance(EEComputerPlayer *player) : EEAIFOUnitsToKillForNavalMaintenance(player) {}
    virtual bool FUN_0042cf5e(EEComplexUnit *unit);                             // aoc:0047bbf1
};

// Batteries against missiles that are too many
class EEAIFOAMBToKill : public EEAIFOUnitsToKillScoringBase {
public:
    EEAIFOAMBToKill(S32 count);
    virtual bool FUN_0042cf5e(EEComplexUnit *unit);                             // aoc:0047c023
    virtual S32 FUN_0042cfb5(EEComplexUnit *unit);                              // aoc:0047c04f
};

#endif
