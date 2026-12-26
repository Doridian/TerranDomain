// EECPUnitSelectionGroup: the units that EECPUnitSelector chooses for a group:
// what is asked for, what there is to choose from, and what it chose.
#ifndef EE_EECPUNITSELECTIONGROUP_H
#define EE_EECPUNITSELECTIONGROUP_H

#include "EEAIFOPAvailablePersonnelGatherer.h"
#include "EECPAGTask.h"
#include "EECPCombatStrategy.h"
#include "EECPILocation.h"

#include <map>
#include <vector>

class EEComplexUnit;
class EECPIntelligencePlayerFile;
class EEComputerPlayer;
class EEPlayer;

class EECPUnitSelectionGroup {
public:
    EECPUnitSelectionGroup();
    virtual ~EECPUnitSelectionGroup();

    std::vector<U32> mClasses;                      // 4    the classes it chose, one for each unit
    std::vector<U32> mUnits;                        // 14   and the ids of units there are, of those
    std::map<U32, std::vector<U32> *> mBuildable;   // 24   the classes that can be made, by their mField_224
    EECPAGTask mTask;                               // 30
    EEAIFOPAvailablePersonnelGatherer mAvailable;   // 64   units that are free, by class
    std::vector<EEComplexUnit *> mAvailableUnits;   // 74   units it takes from others
    EECPILocation mLocation;                        // 84   where it gathers
    EEComputerPlayer *mPlayer;                      // 9c
    EEPlayer *mEnemy;                               // a0
    EECPIntelligencePlayerFile *mEnemyFile;         // a4
    EECPIntelligencePlayerFile *mOwnFile;           // a8
    EECPCombatStrategy *mStrategy;                  // ac   its own
};

ASSERT_SIZE(EECPUnitSelectionGroup, 0xb0);

#endif
