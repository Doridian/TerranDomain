// What the computer player counts its units by, ee:0042cc8b to 0042dfe0. The
// file's name is ours: the original's isn't known.
#include "EECPUMGatherUnitsScreenBase.h"

#include "EECPCombatManager.h"
#include "EECPUnitManager.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEUnitClass.h"
#include "UnitClassRows.h"
#include "UnitFamilies.h"
#ifdef PORT
#include "../common/Edition.h"
#endif

// (our names)
#ifdef PORT
// The Art of Conquest asks what it is, as it has more of them (aoc:00429f57). Navy yards are none
static bool IsAircraftCarrier(EEUnitClass *unitClass)
{
    if (IsConquest())
        return unitClass->mClassType == kClassNavalBuilding && unitClass->mField_344 != 0;
    return unitClass->mIndex == kAircraftCarrier1 || unitClass->mIndex == kAircraftCarrier2;
}

// It doesn't count carriers and what only shoots at missiles as soldiers (aoc:0042b239)
static bool CountsAsSoldier(EEUnitClass *unitClass)
{
    return !IsConquest() || (unitClass->mIndex != kAntiMissileBattery && !IsShipClass(unitClass->mClassType));
}
#else
#define IsAircraftCarrier(unitClass) ((unitClass)->mIndex == kAircraftCarrier1 || (unitClass)->mIndex == kAircraftCarrier2)
#endif

bool EECPUGatheAircraftCarriersCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL && IsAircraftCarrier(unitClass)) {
        mQueued += queued->mCount;
        result = true;
    }
    return result;
}

bool EECPUGatheAircraftCarriersCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && IsAircraftCarrier(unit->mClass)) {
        mCount++;
        result = true;
    }
    return result;
}

bool EECPUGatheAircraftCarriersCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && IsAircraftCarrier(unitClass) && units != NULL) {
        mCount += units->size();
        result = true;
    }
    return result;
}

bool EECPUGatherCitizenUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL && unitClass->GetIsCitizen()) {
        mQueued += queued->mCount;
        result = true;
    }
    return result;
}

bool EECPUGatherCitizenUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && unit->mClass->GetIsCitizen()) {
        mCount++;
        result = true;
    }
    return result;
}

bool EECPUGatherCitizenUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL && unitClass->GetIsCitizen()) {
        mCount += units->size();
        result = true;
    }
    return result;
}

bool EECPUMGatherUnitsScreenBase::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = unitClass != NULL;

    if (result == true)
        mQueued += queued->mCount;
    return result;
}

bool EECPUMGatherUnitsScreenBase::FUN_0042dd24(EEUnit *unit)
{
    bool result = unit != NULL;

    if (result == true)
        mCount++;
    return result;
}

bool EECPUMGatherUnitsScreenBase::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL) {
        result = true;
        mCount += units->size();
    }
    return result;
}

EECPUGatherMilitaryUnitsCount::EECPUGatherMilitaryUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued,
                                                             bool isPlaces)      // ee:0042dd51
    : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
{
    mPlayer = player;
    mIsPlaces = isPlaces;
}

bool EECPUGatherMilitaryUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = unitClass != NULL && mPlayer->GetCombatManager()->FUN_00470823(unitClass)
#ifdef PORT
               && CountsAsSoldier(unitClass)
#endif
        ;

    if (result) {
        if (mIsPlaces)
            mQueued += unitClass->FUN_00605692() * queued->mCount;
        else
            mQueued += queued->mCount;
    }
    return result;
}

bool EECPUGatherMilitaryUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = unit != NULL && mPlayer->GetCombatManager()->FUN_00470823(unit->GetClass())
#ifdef PORT
               && CountsAsSoldier(unit->GetClass())
#endif
        ;

    if (result) {
        if (mIsPlaces)
            mCount += unit->mClass->FUN_00605692();
        else
            mCount++;
    }
    return result;
}

bool EECPUGatherMilitaryUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = unitClass != NULL && units != NULL && mPlayer->GetCombatManager()->FUN_00470823(unitClass)
#ifdef PORT
               && CountsAsSoldier(unitClass)
#endif
        ;

    if (result) {
        if (mIsPlaces)
            mCount += units->size() * unitClass->FUN_00605692();
        else
            mCount += units->size();
    }
    return result;
}

EECPUGatherTransportUnitsCount::EECPUGatherTransportUnitsCount(EEComputerPlayer *player, bool hasUnits,
                                                               bool hasQueued)      // ee:0042de71
    : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
{
    mPlayer = player;
}

bool EECPUGatherTransportUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL && unitClass->FUN_00404b37()) {
        mQueued += queued->mCount;
        result = true;
    }
    return result;
}

bool EECPUGatherTransportUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && unit->mClass->FUN_00404b37()) {
        mCount++;
        result = true;
    }
    return result;
}

bool EECPUGatherTransportUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && unitClass->FUN_00404b37() && units != NULL) {
        mCount += units->size();
        result = true;
    }
    return result;
}

bool EECPUGatherSpecialUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL) {
        result = (mUnitClass != 0 && unitClass->mIndex == mUnitClass) || (mFamily != 0 && unitClass->mField_224 == mFamily);
        if (result)
            mQueued += queued->mCount;
    }
    return result;
}

bool EECPUGatherSpecialUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL) {
        EEUnitClass *unitClass = unit->mClass;

        result = (mUnitClass != 0 && unitClass->mIndex == mUnitClass) || (mFamily != 0 && unitClass->mField_224 == mFamily);
        if (result)
            mCount++;
    }
    return result;
}

bool EECPUGatherSpecialUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL) {
        result = (mUnitClass != 0 && unitClass->mIndex == mUnitClass) || (mFamily != 0 && unitClass->mField_224 == mFamily);
        if (result)
            mCount += units->size();
    }
    return result;
}

bool EECPUGatherHeroesCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL) {
        result = unitClass->mField_224 == kFamilyHero;
        if (result)
            mQueued += queued->mCount;
    }
    return result;
}

bool EECPUGatherHeroesCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL) {
        result = unit->mClass->mField_224 == kFamilyHero;
        if (result)
            mCount++;
    }
    return result;
}

bool EECPUGatherHeroesCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL) {
        result = unitClass->mField_224 == kFamilyHero;
        if (result)
            mCount += units->size();
    }
    return result;
}
