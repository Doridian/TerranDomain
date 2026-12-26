// What a scenario changes of the buildings that a computer player wants: the
// player's own number and the one that his EECPCivilizationManager goes by.
#ifndef EE_EECOMPUTERPLAYERBUILDINGS_H
#define EE_EECOMPUTERPLAYERBUILDINGS_H

#include "EECPCivilizationManager.h"
#include "EEComputerPlayer.h"
#include "UnitClassRows.h"

#define SET_BUILDINGS(function, field, numbers, building)       \
    inline void EEComputerPlayer::function(S32 number)          \
    {                                                           \
        field = number;                                         \
        if (mCivilization != NULL)                              \
            mCivilization->numbers(building, number);           \
    }

// at most so many
SET_BUILDINGS(FUN_005b47cc, mAntiAirMax, SetMost, kAntiAirGun)
SET_BUILDINGS(FUN_005b480b, mAirportsMax, SetMost, kAirport)
SET_BUILDINGS(FUN_005b484a, mArcheryRangesMax, SetMost, kArcheryRange)
SET_BUILDINGS(FUN_005b4889, mBarracksMax, SetMost, kBarracks)
SET_BUILDINGS(FUN_005b48c8, mDocksMax, SetMost, kDock)
SET_BUILDINGS(FUN_005b4907, mGranariesMax, SetMost, kFarm)
SET_BUILDINGS(FUN_005b4946, mHospitalsMax, SetMost, kHospital)
SET_BUILDINGS(FUN_005b4985, mCyberFactoriesMax, SetMost, kCyberFactory)
SET_BUILDINGS(FUN_005b49c4, mCyberLaboratoriesMax, SetMost, kCyberLaboratory)
SET_BUILDINGS(FUN_005b4a03, mNavalYardsMax, SetMost, kNavalYard)
SET_BUILDINGS(FUN_005b4a42, mSiegeFactoriesMax, SetMost, kSiegeFactory)
SET_BUILDINGS(FUN_005b4a81, mStablesMax, SetMost, kStable)
SET_BUILDINGS(FUN_005b4ac0, mTankFactoriesMax, SetMost, kTankFactory)
SET_BUILDINGS(FUN_005b4aff, mTemplesMax, SetMost, kTemple)
SET_BUILDINGS(FUN_005b4b3e, mTowersMax, SetMost, kGuardTower)
SET_BUILDINGS(FUN_005b4b7d, mUniversitiesMax, SetMost, kUniversity)

// one for so many units
SET_BUILDINGS(FUN_005b4bbc, mAntiAirPerUnits, SetPerUnits, kAntiAirGun)
SET_BUILDINGS(FUN_005b4bfb, mAirportsPerUnits, SetPerUnits, kAirport)
SET_BUILDINGS(FUN_005b4c3a, mArcheryRangesPerUnits, SetPerUnits, kArcheryRange)
SET_BUILDINGS(FUN_005b4c79, mBarracksPerUnits, SetPerUnits, kBarracks)
SET_BUILDINGS(FUN_005b4cb8, mDocksPerUnits, SetPerUnits, kDock)
SET_BUILDINGS(FUN_005b4cf7, mGranariesPerUnits, SetPerUnits, kFarm)
SET_BUILDINGS(FUN_005b4d36, mHospitalsPerUnits, SetPerUnits, kHospital)
SET_BUILDINGS(FUN_005b4d75, mCyberFactoriesPerUnits, SetPerUnits, kCyberFactory)
SET_BUILDINGS(FUN_005b4db4, mCyberLaboratoriesPerUnits, SetPerUnits, kCyberLaboratory)
SET_BUILDINGS(FUN_005b4df3, mNavalYardsPerUnits, SetPerUnits, kNavalYard)
SET_BUILDINGS(FUN_005b4e32, mSiegeFactoriesPerUnits, SetPerUnits, kSiegeFactory)
SET_BUILDINGS(FUN_005b4e71, mStablesPerUnits, SetPerUnits, kStable)
SET_BUILDINGS(FUN_005b4eb0, mTankFactoriesPerUnits, SetPerUnits, kTankFactory)
SET_BUILDINGS(FUN_005b4eef, mTemplesPerUnits, SetPerUnits, kTemple)
SET_BUILDINGS(FUN_005b4f2e, mTowersPerUnits, SetPerUnits, kGuardTower)
SET_BUILDINGS(FUN_005b4f6d, mUniversitiesPerUnits, SetPerUnits, kUniversity)

#undef SET_BUILDINGS

#endif
