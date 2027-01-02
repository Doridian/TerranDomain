#include "EECPAttackGroup.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "EEAIChokePoint.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIFOBestRegionToAttack.h"
#include "EEAIFOContinentScreen.h"
#include "EECPAttackCommander.h"
#include "EECPAttackSubGroup.h"
#include "EECPCombatManager.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatStrategy.h"
#include "EECPDefenseCommander.h"
#include "EECPIntelligence.h"
#include "EECPUnitManager.h"
#include "EECPUnitRequirement.h"
#include "EECPUnitSelectionGroup.h"
#include "EECPUnitSelector.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitClassRows.h"
#include "../common/Fixes.h"

#ifdef PORT
#include "../aoc/EECPASGSpace.h"
#endif
#include <algorithm>
#include <map>

const float kNearGroup = 324.0f;        // a unit joins a group that's within 18 tiles (squared)

const S32 kFlyingTransports = 11;       // the first epoch with helicopters
const U32 kMostGuards = 10;             // units in a part that guards a continent

// UnitFunctions.h's, which puts them in any order. Without its body, or the code of FUN_0045720d is another:
// EECPUnitSelector.cpp makes the instance that no other source has
template <class Iterator>
void FUN_00440311(UNCHANGED Iterator &first, UNCHANGED Iterator &last);

// (our name) towns by their continents, and the one that's worth most last
struct TownWorthLess {
    TownWorthLess(EEComplexUnit *unit) : mUnit(unit) {}
    bool operator()(EETown *a, EETown *b);

    EEComplexUnit *mUnit;       // nothing reads it
};

bool TownWorthLess::operator()(EETown *a, EETown *b)        // ee:004590ab
{
    return a->mArea < b->mArea || (a->mArea == b->mArea && a->mUnknown78 < b->mUnknown78);
}

EECPAttackGroup::EECPAttackGroup(EECPAttackCommander *commander)
{
    mCommander = commander;
    mIsDone = false;
    mUnknown64 = 0;
    mNumber = commander->mPlayer->mCombatManager->TakeGroupNumber();
    mContinent = 0;
}

EECPAttackGroup::~EECPAttackGroup()
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--) {
        mSubGroups[i]->FUN_0045a1b0();
        mSubGroups[i]->Dereference();
    }
    mSubGroups.clear();
}

bool EECPAttackGroup::FUN_00453cf1(EEComplexUnit *from, EEComplexUnit *unit)
{
    EEUnitClass *unitClass = unit->mClass;
    // ee's mistake: the farthest of them comes first, and gets the unit
    typedef std::multimap<float, EECPAttackSubGroup *, std::greater<float> > Near;
    Near reached;
    U2DPoint<S32> tile;
    bool isTaken = false;
    S32 kind = FUN_00455986(unitClass);

    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (mSubGroups[i]->mKind == kind) {
            mSubGroups[i]->FUN_0045a524(tile, true, false);

            KEPT distance = unit->FUN_004446ae(tile.GetX(), tile.GetY());

            if (distance < kNearGroup)
                reached.insert(std::pair<const float, EECPAttackSubGroup *>(distance, mSubGroups[i]));
        }
    if (reached.size() > 0) {
        EECPAttackSubGroup *group = (*reached.begin()).second;
#ifdef PORT
        if (IsFixed(kFixSoldiersJoinTheNearestGroup))
            group = (*reached.rbegin()).second;
#endif

        isTaken = true;
        group->FUN_0045973a(unit);
    }
    return isTaken;
}

bool EECPAttackGroup::FUN_00453e10(EEComplexUnit *unit)
{
    std::multimap<S32, EEAIChokePoint *> nearest;
    std::multimap<S32, EEAIChokePoint *>::iterator at;
    std::vector<EETown *> towns;
    EECPAGTask task;
    EECPILocation place;
    U2DPoint<S32> from(unit->mTileX, unit->mTileY);
    U2DPoint<S32> tile;
    std::vector<EEAIChokePoint *> chokePoints;
    EECPAttackSubGroup *group = NULL;
    U16 continent = DAT_00917bc8.FUN_0041e111(unit->mUnknown1d8 == NULL ? unit : unit->mUnknown1d8);
    S32 kind = FUN_00455986(unit->mClass);
    bool isTaken = false;
    S32 i;

#ifdef PORT
    // carriers and the batteries against missiles are for the defense
    if (IsConquest() && (IsShipClass(unit->mClass->mClassType) || unit->mClass->mIndex == kAntiMissileBattery))
        return false;
#endif
    if (!unit->mClass->FUN_00404b37() || (unit->mClass->mTerrain & kUnitOnLand)) {
        for (i = mSubGroups.size() - 1; i >= 0; i--)
            if (mSubGroups[i]->mUnits.size() < kMostGuards && mSubGroups[i]->mKind == kind) {
                mSubGroups[i]->FUN_0045973a(unit);
                return true;
            }
        task.mPlayer = mCommander->mPlayer->mCombatManager->mIntelligence->FUN_0047d99a(mCommander->mPlayer);
        if (task.mPlayer == NULL)
            task.mPlayer = unit->GetPlayer();
        mTask.mPlayer = task.mPlayer;
        switch (kind) {
        case kSubGroupLand:
            group = new EECPASGLand(this, kSubGroupLand);
            break;
        case kSubGroupSea:
        case kSubGroupHurricane:
            group = new EECPASGSea(this, kind);
            break;
        case kSubGroupAir:
            group = new EECPASGAir(this, kSubGroupAir);
            break;
        case kSubGroupHelicopter:
            group = new EECPASGHelicopter(this, kSubGroupHelicopter);
            break;
        case kSubGroupSubmarine:
            group = new EECPASGSubmarine(this, kSubGroupSubmarine);
            break;
        case kSubGroupAntiMatterStorm:
            group = new EECPASGHelicopter(this, kSubGroupAntiMatterStorm);
            break;
#ifdef PORT
        default:
            group = MakeSpaceGroup(this, kind);
            break;
#endif
        }
        if (group != NULL) {
            bool isWhole = true;

            group->FUN_0045973a(unit);
            mSubGroups.push_back(group);
            if (group->mKind == kSubGroupLand || group->mKind == kSubGroupHelicopter
                || group->mKind == kSubGroupAntiMatterStorm) {
                bool isTown;

                if (gPhysicsThread->FUN_004446a5() < 0.65f) {
                    isTown = mCommander->mPlayer->mTowns.size() > 0;
                } else {
                    DAT_00917bc8.FUN_00425834(chokePoints, continent, true);
                    isTown = chokePoints.size() == 0;
                }
                if (isTown) {
                    EETown *town = NULL;

                    towns = mCommander->mPlayer->mTowns;
                    std::sort(towns.begin(), towns.end(), TownWorthLess(unit));
                    if (towns.size() > 0) {
                        for (i = towns.size() - 1; i >= 0; i--)
                            if (towns[i]->mArea == continent) {
                                town = towns[i];
                                break;
                            }
                        isWhole = town == NULL;
                        if (town != NULL) {
                            place.mArea = town->mID;
                            place.mKind = kAreaTown;
                            place.mTile = town->FUN_004115b4();
                            task.mLocation = place;
                            task.mUnknown28 = 1;
                            task.mUnknown30 = true;
                        }
                    }
                } else if (chokePoints.size() > 0) {
                    S32 distance;

                    isWhole = false;
                    // one of the four that are nearest
                    for (distance = 0; !chokePoints.empty(); chokePoints.pop_back()) {
                        tile = chokePoints.back()->FUN_00411423(from);
                        distance = tile.DistanceToSquared(from);
                        nearest.insert(std::make_pair(distance, chokePoints.back()));
                    }
                    for (at = nearest.begin(), i = 0; at != nearest.end() && i < 4; ++at, i++)
                        chokePoints.push_back((*at).second);
                    FUN_00440311(chokePoints.begin(), chokePoints.end());
                    place.mArea = chokePoints[0]->mID;
                    place.mKind = kAreaChokePoint;
                    place.mTile = chokePoints[0]->FUN_004115b4();
                    task.mLocation = place;
                    task.mUnknown28 = 1;
                    task.mUnknown30 = true;
                }
            }
            isTaken = true;
            if (isWhole) {
                EEAIContinent *whole = DAT_00917bc8.mContinents[continent];

                if (whole != NULL) {
                    place.mArea = whole->mID;
                    place.mKind = kAreaContinent;
                    place.mTile = whole->FUN_004115b4();
                    task.mLocation = place;
                    task.mUnknown28 = 1;
                    task.mUnknown30 = true;
                } else {
                    isTaken = false;
                }
            }
            if (task.mUnknown30)
                group->FUN_00459b93(task);
        }
    }
    return isTaken;
}

void EECPAttackGroup::FUN_004543bc(EECPAttackSubGroup *group)
{
    EECPAGTask task;
    EECPILocation place;
    EECPILocation from;

    task.mPlayer = mTask.mPlayer;
    group->FUN_0044e7cb(from);
    if (FUN_00455d09(group, from, place)) {
        task.mUnknown28 = 2;
        task.mLocation = place;
        task.mUnknown30 = true;
    } else {
        mCommander->mPlayer->mCombatManager->mDefenseCommander->FUN_004769f7(group, task, mContinent != 0);
    }

    EECPAGTask &given = task;

    // nothing was found to do: it goes to its gathering place
    if (!given.mUnknown30) {
        task.mUnknown28 = 8;
        task.mLocation = group->mUnknowne4;
        task.mUnknown30 = true;
    }
    group->FUN_00459b93(task);
}

void EECPAttackGroup::FUN_00454485(EECPAttackSubGroup *group)
{
    EECPILocation place;
    EECPILocation from;
    EECPAGTask task;

    task.mPlayer = mTask.mPlayer;
    group->FUN_0044e7cb(from);
    if (group->mRole == kRoleAttack || group->mRole == kRoleNone) {
        if (FUN_00455ecf(group, from, place)) {
            group->mRole = kRoleAttack;
            task.mUnknown28 = 2;
            task.mLocation = place;
            task.mUnknown30 = true;
            group->FUN_00459b93(task);
            U32 time = gPhysicsThread->mTime;

            if (group->FUN_0045f1a3(time))
                goto found;
            task.mUnknown30 = false;
        }
        group->mRole = kRoleNone;
    }
    mCommander->mPlayer->mCombatManager->mDefenseCommander->FUN_004769f7(group, task, mContinent != 0);
    if (!task.mUnknown30 && mContinent != 0) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(mContinent);

        if (mContinent != 0) {
            place.mArea = continent->mID;
            place.mKind = kAreaContinent;
            place.mTile = continent->FUN_004115b4();
            task.mLocation = place;
            task.mUnknown28 = 1;
            task.mUnknown30 = true;
        }
    }
found:
    EECPAGTask &given = task;

    // nothing was found to do: it goes to its gathering place, or stays
    if (!given.mUnknown30) {
        task.mUnknown28 = 8;
        task.mLocation = group->mUnknowne4;
        task.mUnknown30 = task.mLocation.IsOnMap();
    }
    if (!task.mUnknown30) {
        task.mUnknown28 = 8;

        EECPILocation here(group->FUN_0045c904());

        task.mLocation = here;
        task.mUnknown30 = true;
    }
    group->FUN_00459b93(task);
}

void EECPAttackGroup::FUN_0045462a(EECPAttackSubGroup *group)
{
    std::vector<U2DPoint<S32> > unused;
    std::vector<EEComplexUnit *> units;
    std::vector<U16> continents;
    EECPILocation place;
    EECPILocation from;
    EECPAGTask task;
    EECPIntelligencePlayerFile *file = mCommander->GetFile(mTask.mPlayer);
#ifdef PORT
    // ships in space choose alike, by what is in space (aoc:00455754)
    const bool isInSpace = IsSpaceGroup(group->mKind);
    const S32 kItsKind = isInSpace ? kContinentSpace : kContinentWater;
#else
    enum { kItsKind = kContinentWater };
#endif
    bool isFound;
    S32 i;


    task.mPlayer = mTask.mPlayer;
    group->FUN_0044e7cb(from);
    isFound = FUN_00456069(group, from, place);
    if (isFound) {
        task.mUnknown28 = 2;
        task.mLocation = place;
        task.mUnknown30 = true;
    }
    // now and then one of the enemy's buildings, by the water they're on or by another
    if (!task.mUnknown30 && gPhysicsThread->FUN_004446a5() <= 0.25f) {
        U16 continent = group->FUN_0045c5f0();

#ifdef PORT
        file->FUN_0047d11c(units, continent, isInSpace);
#else
        file->FUN_0047d11c(units, continent);
#endif
        if (units.size() > 0) {
            U32 index = gPhysicsThread->FUN_005531c2(0, units.size() - 1);

            if (index < units.size()) {
                place.mTile.X() = units[index]->mTileX;
                place.mTile.Y() = units[index]->mTileY;
                task.mUnknown28 = 7;
                task.FUN_00442246(units[index]);
                task.mLocation = place;
                task.mUnknown30 = true;
            }
        } else {
            DAT_00917bc8.FUN_00425541(continents, continent);
            for (i = continents.size() - 1; i >= 0; i--) {
                EEAIContinent *water = DAT_00917bc8.mContinents[continents[i]];

                if (water != NULL && water->mKind == kItsKind) {
#ifdef PORT
                    file->FUN_0047d11c(units, water->GetNumber(), isInSpace);
#else
                    file->FUN_0047d11c(units, water->GetNumber());
#endif
                    if (units.size() > 0) {
                        U32 index = gPhysicsThread->FUN_005531c2(0, units.size() - 1);

                        if (index < units.size()) {
                            place.mTile.X() = units[index]->mTileX;
                            place.mTile.Y() = units[index]->mTileY;
                            task.mUnknown28 = 7;
                            task.FUN_00442246(units[index]);
                            task.mLocation = place;
                            task.mUnknown30 = true;
                        }
                    }
                    break;
                }
            }
        }
    }
    if (!task.mUnknown30 && gPhysicsThread->FUN_004446a5() <= 1.0f) {
        U16 continent = group->FUN_0045c5f0();
        EECPCombatManager *manager = mCommander->mPlayer->mCombatManager;

        if (manager->mDefenseTasks.size() > 0) {
            // mostly one of the tasks that scenarios gave it: nine times in ten at least
            float chance = 0.9f > manager->mDefenseTasks.size() * 0.05f + 0.5f
                               ? 0.9f
                               : manager->mDefenseTasks.size() * 0.05f + 0.5f;

#ifdef PORT
            {
                chance = manager->mDefenseTasks.size() * 0.05f + 0.5f;
                if (chance > 0.9f)
                    chance = 0.9f;
            }
#endif
            if (gPhysicsThread->FUN_004446a5() < chance) {
#ifdef PORT
                // (the original asks for tasks on water here in space, too)
                isFound = mCommander->mPlayer->mCombatManager->FUN_00470160(task, false, !isInSpace, continent, isInSpace);
#else
                isFound = mCommander->mPlayer->mCombatManager->FUN_00470160(task, false, true, continent);
#endif
                task.mUnknown30 = isFound;
            }
        }
        if (!isFound) {
            EEAIContinent *water = DAT_00917bc8.FUN_0042c48a(continent);

            if (water != NULL) {
                if (water->mKind == kItsKind) {
                    place.mArea = water->mID;
                    place.mKind = kAreaContinent;
                    place.mTile = water->EEAIArea::FUN_004115b4();
                    task.mUnknown28 = 1;
                    task.mLocation = place;
                    task.mUnknown30 = true;
                } else {
                    DAT_00917bc8.FUN_00425541(continents, continent);
                    for (i = continents.size() - 1; i >= 0; i--) {
                        water = DAT_00917bc8.FUN_0042c48a(continents[i]);
                        if (water != NULL && water->mKind == kItsKind) {
                            place.mArea = water->mID;
                            place.mKind = kAreaContinent;
                            place.mTile = water->EEAIArea::FUN_004115b4();
                            task.mUnknown28 = 1;
                            task.mLocation = place;
                            task.mUnknown30 = true;
                        }
                    }
                }
            }
        }
    }
    EECPAGTask &given = task;

    if (!given.mUnknown30) {
        task.mUnknown28 = 8;
        task.mLocation = group->mUnknowne4;
        task.mUnknown30 = true;
    }
    if (!given.mUnknown30) {
        task.mUnknown28 = 8;

        EECPILocation here(group->FUN_0045c904());

        task.mLocation = here;
        task.mUnknown30 = true;
    }
    group->FUN_00459b93(task);
}

void EECPAttackGroup::FUN_00454b90(EEPlayer *player, bool isGone)
{
    std::vector<EECPAttackSubGroup *>::iterator at;

    if (player != NULL && mTask.mPlayer == player) {
        if (isGone) {
            for (at = mSubGroups.begin(); at != mSubGroups.end(); ++at) {
                EECPAttackSubGroup *group = *at;

                group->FUN_0045df96();
                FUN_00455c90(group);
                group->FUN_0045b4fb();
                group->FUN_0045a1b0();
                group->Dereference();
            }
            mSubGroups.clear();
            mIsDone = true;
        } else {
            for (at = mSubGroups.begin(); at != mSubGroups.end(); ++at)
                (*at)->FUN_0045a01e(true);
        }
    }
}

bool EECPAttackGroup::FUN_00454c08(EECPAttackSubGroup *group, EECPAttackSubGroup *other)
{
    bool isJoined = group != NULL && other != NULL && group->mKind == other->mKind;

    if (isJoined) {
        for (U32 i = 0; i < other->FUN_00409870(); i++) {
            EEComplexUnit *unit = other->FUN_00409883(i);

            group->FUN_0045973a(unit);
        }
        other->FUN_0045eba5();
    }
    return isJoined;
}

void EECPAttackGroup::FUN_00454c70(const EECPUnitSelectionGroup &units, std::vector<EECPAttackSubGroup *> &groups)
{
    SPEND(12, groups.size());
    typedef std::pair<std::vector<U32>, std::vector<U32> > Units;    // classes, and units there are
    SPEND(12, units.mUnits.size());

    std::map<S32, Units> kinds;
    std::map<S32, Units>::iterator at;
    S32 kind = kSubGroupNone;
    EECPILocation place(mTask.mLocation);
    EECPAGTask task(mTask);
    EECPAttackSubGroup *group = NULL;
    S32 i;

    if (mTask.mUnknown28 != 7 && mTask.mUnknown28 != 11 && mTask.mUnknown28 != 12 && mTask.mUnknown28 != 10
        && mTask.mUnknown28 != 1 && (place.mTile.GetX() != 0 || place.mTile.GetY() != 0 || place.mArea != 0)) {
        if (task.mLocation.mTile.GetX() == 0 && task.mLocation.mTile.GetY() == 0)
            place.FUN_0047c63c();
        task.mLocation = place;
        task.mUnknown28 = 2;
        task.mUnknown30 = true;
    }
    for (i = units.mUnits.size() - 1; i >= 0; i--) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units.mUnits[i]);

        if (unit != NULL && unit->mLink != NULL) {
            kind = FUN_00455986(unit->mClass);
            at = kinds.find(kind);
            if (at != kinds.end()) {
                (*at).second.second.push_back(unit->GetUnitID());
            } else {
                std::pair<std::map<S32, Units>::iterator, bool> added =
                    kinds.insert(std::make_pair(kind, std::make_pair(std::vector<U32>(), std::vector<U32>())));

                if (added.second == true) {
                    at = added.first;
                    (*at).second.second.push_back(unit->GetUnitID());
                }
            }
        }
    }
    for (i = units.mClasses.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[units.mClasses[i]];

        if (unitClass != NULL) {
            kind = FUN_00455986(unitClass);
            at = kinds.find(kind);
            if (at != kinds.end()) {
                (*at).second.first.push_back(units.mClasses[i]);
            } else {
                std::pair<std::map<S32, Units>::iterator, bool> added =
                    kinds.insert(std::make_pair(kind, std::make_pair(std::vector<U32>(), std::vector<U32>())));

                if (added.second == true) {
                    at = added.first;
                    (*at).second.first.push_back(units.mClasses[i]);
                }
            }
        }
    }
    for (at = kinds.begin(); at != kinds.end(); ++at) {
        switch ((*at).first) {
        case kSubGroupLand:
            group = new EECPASGLand(this, kSubGroupLand);
            break;
        case kSubGroupSea:
            group = new EECPASGSea(this, kSubGroupSea);
            break;
        case kSubGroupAir:
            group = new EECPASGAir(this, kSubGroupAir);
            break;
        case kSubGroupSeaTransport:
            group = new EECPASGSeaTransport(this, kSubGroupSeaTransport);
            break;
        case kSubGroupAirTransport:
            group = new EECPASGAirTransport(this, kSubGroupAirTransport);
            break;
        case kSubGroupHelicopter:
            group = new EECPASGHelicopter(this, kSubGroupHelicopter);
            break;
        case kSubGroupAntiMatterStorm:
            group = new EECPASGHelicopter(this, kSubGroupAntiMatterStorm);
            break;
#ifdef PORT
        default:
            group = MakeSpaceGroup(this, (*at).first);
            break;
#endif
        case kSubGroupHurricane:
            group = new EECPASGSea(this, kSubGroupHurricane);
            break;
        case kSubGroupSubmarine:
            group = new EECPASGSubmarine(this, kSubGroupSubmarine);
            break;
        }
        switch (units.mStrategy->mKind) {
        case 1:
        case 5:
            group->mRole = kRoleDefense;
            break;
        case 0:
        case 4:
            group->mRole = kRoleAttack;
            break;
        }
        group->FUN_00459980((*at).second.first, (*at).second.second, units.mStrategy->mUnknown24, units.mStrategy->mUnknown20);
        groups.push_back(group);
        if (group->FUN_0045eb9b(task))
            group->FUN_00459b93(task);
    }
}

void EECPAttackGroup::FUN_00455251(const EECPUnitSelectionGroup &units)
{
    std::vector<EECPAttackSubGroup *> groups;
    std::vector<EECPILocation> places;
    EECPIntelligencePlayerFile *file = mCommander->GetFile(mTask.mPlayer);

    switch (mTask.mUnknown28) {
    default:
        file->FUN_0047d258(places, -1);
        if (places.size() <= 0)
            break;
        if (!mTask.mLocation.FUN_0044e547())
            mTask.mLocation = EECPILocation();
    case 1:
    case 7:
    case 10:
    case 11:
    case 12:
        FUN_00454c70(units, groups);
    }
    for (U32 i = 0; i < groups.size(); i++)
        mSubGroups.push_back(groups[i]);
}

EECPAttackSubGroupUnit *FUN_00455331(EEComplexUnit *unit, EECPAttackSubGroup *group, bool isLoaded)
{
    S32 kind = kSubGroupUnitAny;

    if (!isLoaded && unit != NULL) {
        EEUnitClass *unitClass = unit->mClass;

        if (!unitClass->FUN_00404b37()) {
            if (unitClass->mTerrain & kUnitOnWater) {
                kind = unitClass->mField_224 != 15 ? kSubGroupUnitSea : kSubGroupUnitCarrier;
                goto Found;
            }
            if (unitClass->mTerrain & kUnitInAir) {
                if (unitClass->mUnknown61f && unitClass->mIsInSet38) {
                    kind = kSubGroupUnitMechProphet;
                    goto Found;
                }
                if (unitClass->FUN_006264ed())
                    kind = kSubGroupUnitHelicopter;
                else
                    kind = unitClass->mField_224 == 14 ? kSubGroupUnitBomber : kSubGroupUnitFighter;
                goto Found;
            }
#ifdef PORT
            if (unitClass->mTerrain & kUnitInSpace) {
                kind = unitClass->mClassType == kClassSpaceCarrier ? kSubGroupUnitSpaceCarrier : kSubGroupUnitSpace;
                goto Found;
            }
#endif
            if (unitClass->mUnknown61f && unitClass->mField_224 != 27) {
                if (unitClass->mIndex == kProphet) {
                    kind = kSubGroupUnitProphet;
                    goto Found;
                }
                if (unitClass->mIsInSet38) {
                    kind = kSubGroupUnitMechProphet;
                    goto Found;
                }
            }
            if (unitClass->mClassType == kClassLandPriest || unitClass->mClassType == kClassNavalPriest
                || unitClass->mClassType == kClassHelicopterPriest) {
                if (unitClass->mIndex == kPriest) {
                    kind = kSubGroupUnitPriest;
                    goto Found;
                }
                if (unitClass->mIsInSet38) {
                    kind = kSubGroupUnitMechPriest;
                    goto Found;
                }
            }
            if (unitClass->mField_224 == 27)
                kind = kSubGroupUnitHero;
        } else {
            kind = kSubGroupUnitTransport;
        }
    Found:
        return FUN_00455442(unit, group, kind);
    }
    return FUN_00455442(unit, group, kind);
}

EECPAttackSubGroupUnit *FUN_00455442(EEComplexUnit *unit, EECPAttackSubGroup *group, S32 kind)
{
    switch (kind) {
    default:
        if (unit != NULL)
            return new EECPAttackSubGroupUnit(unit, group);
        break;
    case kSubGroupUnitAny:
        if (unit != NULL)
            return new EECPAttackSubGroupUnit(unit, group);
        break;
    case kSubGroupUnitBomber:
        return unit != NULL ? new EECPASGUAirBomber(unit, group) : new EECPASGUAirBomber(group);
    case kSubGroupUnitCarrier:
        return unit != NULL ? new EECPASGUAircraftCarrier(unit, group) : new EECPASGUAircraftCarrier(group);
    case kSubGroupUnitFighter:
        return unit != NULL ? new EECPASGUAirFighter(unit, group) : new EECPASGUAirFighter(group);
    case kSubGroupUnitTransport:
        return unit != NULL ? new EECPASGUTransport(unit, group) : new EECPASGUTransport(group);
    case kSubGroupUnitSea:
        return unit != NULL ? new EECPASGUSea(unit, group) : new EECPASGUSea(group);
    case kSubGroupUnitPriest:
        return unit != NULL ? new EECPASGUPriest(unit, group) : new EECPASGUPriest(group);
    case kSubGroupUnitMechPriest:
        return unit != NULL ? new EECPASGUMechPriest(unit, group) : new EECPASGUMechPriest(group);
    case kSubGroupUnitProphet:
        return unit != NULL ? new EECPASGUProphet(unit, group) : new EECPASGUProphet(group);
    case kSubGroupUnitHero:
        return unit != NULL ? new EECPASGUHero(unit, group) : new EECPASGUHero(group);
    case kSubGroupUnitMechProphet:
        return unit != NULL ? new EECPASGUMechProphet(unit, group) : new EECPASGUMechProphet(group);
    case kSubGroupUnitHelicopter:
        return unit != NULL ? new EECPASGUHelicopter(unit, group) : new EECPASGUHelicopter(group);
#ifdef PORT
    case kSubGroupUnitSpace:
        return unit != NULL ? new EECPASGUSpace(unit, group) : new EECPASGUSpace(group);
    case kSubGroupUnitSpaceCarrier:
        return unit != NULL ? new EECPASGUSpaceCarrier(unit, group) : new EECPASGUSpaceCarrier(group);
#endif
    }
    return new EECPAttackSubGroupUnit(group);
}

void EECPAttackGroup::FUN_00455790(EECPAttackSubGroup *group)
{
    std::vector<EECPAttackSubGroup *>::iterator at;

    FUN_00455c90(group);
    at = std::find(mSubGroups.begin(), mSubGroups.end(), group);
    if (at != mSubGroups.end()) {
        mSubGroups.erase(at);
        group->FUN_0045b4fb();
        group->FUN_0045a1b0();
        group->Dereference();
    }
    if (!mIsDone)
        mIsDone = mSubGroups.size() == 0;
}

EECPAttackSubGroup *EECPAttackGroup::FUN_00455834(EEComplexUnit *unit)
{
    EECPAttackSubGroup *group = NULL;

    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (mSubGroups[i]->FUN_0045bc50(unit)) {
            group = mSubGroups[i];
            break;
        }
    return group;
}

S32 EECPAttackGroup::FUN_0045587e(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        mSubGroups[i]->FUN_0045bc8c(unit, groups);
    return groups.size();
}

void EECPAttackGroup::FUN_004558cd(std::vector<EEComplexUnit *> &units)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (mSubGroups[i]->mRole != kRoleAttack)
            mSubGroups[i]->FUN_0045c702(units);
}

void EECPAttackGroup::FUN_0045590b(std::vector<EECPILocation> &places)
{
    EEPlayer *enemy = mTask.mPlayer;
    EECPIntelligence *intelligence = mCommander->mIntelligence;
    EECPIntelligencePlayerFile *file = intelligence->FUN_0044471f(enemy);

    places.clear();
    file->FUN_0047d258(places, -1);
    FUN_006048ab(places);
}

EECPAttackSubGroup *EECPAttackGroup::FUN_00455944(U32 number)
{
    EECPAttackSubGroup *group = NULL;

    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (mSubGroups[i]->mNumber == number) {
            group = mSubGroups[i];
            break;
        }
    return group;
}

S32 EECPAttackGroup::FUN_00455986(EEUnitClass *unitClass)
{
    S32 kind = kSubGroupNone;

    if (!(unitClass->mTerrain & kUnitOnLand) && unitClass->mField_224 != 27) {
        if (unitClass->mTerrain & kUnitOnWater) {
            if (unitClass->mIndex != kHurricane) {
                if (!unitClass->FUN_00404b37())
                    kind = unitClass->mClassType == kClassSubmergedNaval ? kSubGroupSubmarine : kSubGroupSea;
                else
                    kind = kSubGroupSeaTransport;
            } else {
                kind = kSubGroupHurricane;
            }
        } else if (unitClass->mTerrain & kUnitInAir) {
            if (unitClass->mIndex != kAntiMatterStorm) {
                if (!unitClass->FUN_00404b37())
                    kind = unitClass->FUN_006264ed() ? kSubGroupHelicopter : kSubGroupAir;
                else
                    kind = kSubGroupAirTransport;
            } else {
                kind = kSubGroupAntiMatterStorm;
            }
        }
#ifdef PORT
        else if (unitClass->mTerrain & kUnitInSpace) {
            if (unitClass->FUN_00404b37())
                kind = kSubGroupSpaceTransport;
            else
                kind = unitClass->mClassType == kClassSpaceFighter ? kSubGroupSpaceFighter : kSubGroupSpace;
        }
#endif
    } else {
        kind = kSubGroupLand;
    }
    return kind;
}

bool EECPAttackGroup::FUN_00455a16(EEComplexUnit *unit)
{
    bool isIn = false;

    if (mContinent != 0)
        isIn = FUN_00455834(unit) != NULL;
    return isIn;
}

S32 EECPAttackGroup::FUN_00455a2f(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count = 0;
    S32 kind = 0;
    U32 i;

    mTask.FUN_0044203e(major, minor, file);
    result = file.Read(count);
    if (result == keseOK) {
        mSubGroups.resize(count, NULL);
        for (i = 0; i < count; i++) {
            EECPAttackSubGroup *group = NULL;

            kind = 0;
            if (result == keseOK)
                result = file.Read(kind);
            switch (kind) {
            case kSubGroupLand:
                group = new EECPASGLand(this, kind);
                break;
            case kSubGroupSea:
            case kSubGroupHurricane:
                group = new EECPASGSea(this, kind);
                break;
            case kSubGroupAir:
                group = new EECPASGAir(this, kind);
                break;
            case kSubGroupSeaTransport:
                group = new EECPASGSeaTransport(this, kind);
                break;
            case kSubGroupAirTransport:
                group = new EECPASGAirTransport(this, kind);
                break;
            case kSubGroupHelicopter:
            case kSubGroupAntiMatterStorm:
                group = new EECPASGHelicopter(this, kind);
                break;
            case kSubGroupSubmarine:
                group = new EECPASGSubmarine(this, kind);
                break;
#ifdef PORT
            default:
                group = MakeSpaceGroup(this, kind);
                break;
#endif
            }
            mSubGroups[i] = group;
            group->Reference();
            group->Dereference();
            if (result == keseOK)
                group->FUN_0045cfea(major, minor, file);          // whatever comes of it
        }
        count = 0;
        result = file.Read(count);
        if (result == keseOK) {
            mOrders.resize(count);
            for (i = 0; i < count; i++)
                if (result == keseOK)
                    result = mOrders[i].FUN_00441d0b(major, minor, file);
            if (result == keseOK)
                result = file.Read(mNumber);
            if (result == keseOK)
                result = file.Read(mContinent);
            if (result == keseOK)
                result = file.Read(mIsDone);
        }
    }
    return result;
}

void EECPAttackGroup::FUN_00455c90(EECPAttackSubGroup *group)
{
    if (group != NULL)
        for (S32 i = mOrders.size() - 1; i >= 0; i--)
            if (mOrders[i].mSubGroup == group || mOrders[i].mOther == group)
                mOrders[i].mIsSet = false;
}

bool EECPAttackGroup::FUN_00455d09(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place)
{
    typedef std::multimap<float, EECPILocation, std::greater<float> > Places;

    EEAIFOBestInfluenceRegionToAirStrike best(group, from.mTile, gPhysicsThread->FUN_004446a5());
    Places sorted;
    std::vector<EECPILocation> places;
    std::vector<EECPILocation> targets;
    EECPILocation here(from);
    EECPASGAir *air = dynamic_cast<EECPASGAir *>(group);
    float value;
    bool isFound = false;

    place.Clear();
    FUN_0045590b(places);
    if (places.size() > 0) {
        if (air != NULL) {
            air->FUN_00443899(places, targets);
            for (S32 i = targets.size() - 1; i >= 0; i--) {
                value = best.FUN_0042dd02(targets[i]);

                sorted.insert(std::make_pair(value, targets[i]));
            }
            if (sorted.size() > 0) {
                place = (*sorted.begin()).second;
                isFound = true;
            }
        } else {
            isFound = true;
            place = places.front();
        }
    }
    return isFound;
}

bool EECPAttackGroup::FUN_00455ecf(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place)
{
    typedef std::multimap<float, EECPILocation, std::greater<float> > Places;

    EEAIFOBestInfluenceRegionToAttack best(group, from.mTile);
    Places sorted;
    Places::iterator at;
    std::vector<EECPILocation> places;
    EECPILocation here(from);
    float value;
    bool isFound = false;

    place.Clear();
    if (mContinent == 0 && here.FUN_0047c537()) {
        FUN_0045590b(places);
        if (places.size() > 0) {
            if (group != NULL) {
                for (S32 i = places.size() - 1; i >= 0; i--) {
                    value = best.FUN_0042dd02(places[i]);

                    sorted.insert(std::make_pair(value, places[i]));
                }
                for (at = sorted.begin(); at != sorted.end(); ++at)
                    if (group->FUN_0045c8ba((*at).second)) {
                        place = (*at).second;
                        isFound = true;
                        break;
                    }
            } else {
                place = places.begin()[0];
                isFound = true;
            }
        }
    }
    return isFound;
}

bool EECPAttackGroup::FUN_00456069(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place)
{
    place.Clear();
    return false;
}

void EECPAttackGroup::FUN_00456077(const EECPCombatStrategy &strategy, const std::vector<U32> &units)
{
    EECPUnitSelectionGroup group;

    group.mLocation = mTask.mLocation;
    group.mPlayer = mCommander->mPlayer;
    group.mEnemy = mTask.mPlayer;
    group.mUnits = units;
    group.mStrategy = strategy.FUN_00473e71();
    group.mTask = mTask;
    mCommander->mPlayer->mCombatManager->mUnitSelector->FUN_00494f0d(&group);
    if (EEWorld::DAT_00918300.mUnknownb9b && mCommander->mPlayer->mCombatManager->mIsActive
        && mCommander->mPlayer->mDifficulty != 0)
        FUN_0045720d(group);
    FUN_00455251(group);
    mIsDone = mSubGroups.size() == 0;
}

void EECPAttackGroup::FUN_00456154()
{
    SPEND(3, mSubGroups.size());
    std::map<U16, S32> counts;
    std::map<U16, S32>::iterator at;
    U16 continent = 0;
    S32 i;

    for (i = mSubGroups.size() - 1; i >= 0; i--) {
        mSubGroups[i]->FUN_0045d624();
        if (mContinent != 0) {
            continent = mSubGroups[i]->FUN_0045c5f0();
            if (continent != 0) {
                at = counts.find(continent);
                if (at != counts.end())
                    (*at).second += mSubGroups[i]->FUN_00409870();
                else
                    counts.insert(std::pair<const U16, S32>(continent, mSubGroups[i]->FUN_00409870()));
            }
        }
    }
    // it guards the one where most of it are
    S32 most = 0;

    if (mContinent != 0) {
        continent = 0;
        for (at = counts.begin(); at != counts.end(); ++at)
            if (continent == 0 || (*at).second > most) {
                continent = (*at).first;
                most = (*at).second;
            }
        mContinent = continent;
    }
}

bool EECPAttackGroup::FUN_004562c0(EECPAGOrder *order, U32 time)
{
    switch (order->mKind) {
    case kOrderLoseUnit:
        FUN_00456379(order);
        break;
    case kOrderSplit:
        FUN_00456e92(order->mSubGroup);
        break;
    case kOrderRemove:
        FUN_00455790(order->mSubGroup);
        break;
    case kOrderState:
        order->mSubGroup->FUN_0045e6d1(order->mState, time);
        break;
    case kOrderJoin:
        if (order->mOther != NULL)
            FUN_00454c08(order->mSubGroup, order->mOther);
        break;
    case kOrderState1004:
        order->mSubGroup->FUN_0045e6d1(1004, time);
        break;
    case kOrderNewTask:
        FUN_004564fb(order->mSubGroup);
        break;
    case kOrderState6007:
        order->mSubGroup->FUN_0045e6d1(6007, time);
        break;
    }
    return true;
}

bool EECPAttackGroup::FUN_0045636d(EEUnit *unit) { return FUN_004570e5(unit); }

void EECPAttackGroup::FUN_00456379(EECPAGOrder *order)
{
    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(order->mUnit));

    if (unit != NULL)
        order->mSubGroup->FUN_0045ef36(unit);
    if (order->mSubGroup->FUN_00409870() == 0)
        FUN_00455790(order->mSubGroup);
}

S32 EECPAttackGroup::FUN_004563d1(U32 major, U32 minor)
{
    S32 result = mTask.FUN_004420da(major, minor);
    U32 i;
    std::vector<EECPAttackSubGroup *>::iterator at;

    if (result == keseOK) {
        bool hasTask = mTask.mPlayer != NULL;

        for (i = 0; i < mSubGroups.size(); i++)
            if (result == keseOK)
                result = mSubGroups[i]->FUN_0045da13(major, minor);
        for (i = 0; i < mOrders.size(); i++)
            if (result == keseOK)
                result = mOrders[i].FUN_00441dde(major, minor, this);
        // a group without a task goes, and parts without units
        i = 0;
        while (i < mSubGroups.size()) {
            if (!hasTask || ((at = mSubGroups.begin() + i, (*at)->FUN_00409870() == 0) && mSubGroups[i]->mUnknown188 == NULL)) {
                U32 count = mSubGroups.size();

                FUN_00455790(mSubGroups[i]);
                if (count != mSubGroups.size())
                    i = 0;
                else
                    i++;
            } else {
                i++;
            }
        }
        if (!hasTask)
            mContinent = 0;
    }
    return result;
}

void EECPAttackGroup::FUN_004564fb(EECPAttackSubGroup *group)
{
    if (dynamic_cast<EECPASGLand *>(group) != NULL)
        FUN_00454485(group);
    else if (dynamic_cast<EECPASGSea *>(group) != NULL)
        FUN_0045462a(group);
    else if (dynamic_cast<EECPASGAir *>(group) != NULL)
        FUN_004543bc(group);
}

S32 EECPAttackGroup::FUN_00456d76(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    S32 result;
    U32 i;

    mTask.FUN_0044213e(major, minor, file);
    count = mSubGroups.size();
    result = file.Write(count);
    if (result == keseOK)
        for (i = 0; i < count; i++) {
            S32 kind = mSubGroups[i]->mKind;

            if (result == keseOK)
                result = file.Write(kind);
            if (result == keseOK)
                result = mSubGroups[i]->FUN_0045dc5c(major, minor, file);
        }
    count = mOrders.size();
    result = file.Write(count);
    if (result == keseOK)
        for (i = 0; i < count; i++)
            if (result == keseOK)
                result = mOrders[i].FUN_00441e2d(major, minor, file);
    if (result == keseOK)
        result = file.Write(mNumber);
    if (result == keseOK)
        result = file.Write(mContinent);
    if (result == keseOK)
        result = file.Write(mIsDone);
    return result;
}

EECPASGTransport *EECPAttackGroup::FUN_0045656e(EECPAttackSubGroup *group)
{
    std::vector<U32> onLand;
    std::vector<U16> waters;
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPUnitSelectionGroup units;
    EECPAttackSubGroup *made = NULL;
    EECPASGTransport *transport = NULL;
    EECPASGLand *land = dynamic_cast<EECPASGLand *>(group);
    S32 onlyAir = 0;
    S32 air = 0;
    S32 sea = 0;
    U16 water = 0;
    S32 room = 0;
    S32 perUnit;
    S32 unitClass;
    S32 i;

    units.mPlayer = mCommander->mPlayer;
    units.mEnemy = mTask.mPlayer;
    if (land != NULL) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(land->mUnknown1f4.mTile.GetX(), land->mUnknown1f4.mTile.Y());

        land->Slot1F4(air, sea, onlyAir);
#ifdef PORT
        transport = MakeSpaceTransport(land, sea);      // what goes on ships fits in those, too
        if (transport != NULL)
            return transport;
        if (EEWorld::DAT_00918300.GetMap()->GetIsPlanets())
            onlyAir = 0;
#endif
        if (mCommander->mPlayer->mTechTree->GetCurrentEpoch() >= kFlyingTransports && onlyAir > 0) {
            std::deque<EEComplexUnit *> *airports = mCommander->mPlayer->mCivilization->mUnits->FUN_0048f8af(kAirport);
            bool canFly = airports != NULL && airports->size() != 0;

            if (!canFly) {
                unitClass = mCommander->mPlayer->mCivilization->FUN_0046d0ef();
                if (unitClass != 0 && EEUnitClass::DAT_009418a0[unitClass] != NULL)
                    canFly = (EEUnitClass::DAT_009418a0[unitClass]->mTerrain & kUnitInAir) != 0;
            }
            if (canFly) {
                strategy.FUN_00473ca7();
                unitClass = mCommander->mPlayer->mCivilization->FUN_0046d327(false, true);
                if (unitClass != 0 && EEUnitClass::DAT_009418a0[unitClass] != NULL) {
                    perUnit = EEUnitClass::DAT_009418a0[unitClass]->mField_1b0;
                    if (perUnit > 0) {
                        S32 count = (S32)URoundUp((KEPT)onlyAir / perUnit);

                        strategy.mSize = count;
                        strategy.mLeft = count;
                        strategy.mUsesFavorites = false;
                        strategy.mKind = kStrategyAttack;
                        requirement.Clear();
                        requirement.mClassType = kClassHelicopterTransport;
                        requirement.mKind = kUnitsSpecified;
                        strategy.mRequirements.push_back(requirement);
                        units.mStrategy = strategy.FUN_00473e71();
                        mCommander->mPlayer->mCombatManager->mUnitSelector->FUN_00494f0d(&units);
                        if (units.mClasses.size() > 0) {
                            made = new EECPASGAirTransport(this, kSubGroupAirTransport);
                            transport = dynamic_cast<EECPASGTransport *>(made);
                            for (i = units.mClasses.size() - 1; i >= 0; i--) {
                                EEUnitClass *chosen = EEUnitClass::DAT_009418a0[units.mClasses[i]];

                                if (chosen != NULL)
                                    room += chosen->mField_1b0;
                            }
                            // one more if there isn't room for all
                            if (room > 0 && onlyAir > 0 && room < onlyAir && (KEPT)room / onlyAir < 1.0f)
                                units.mClasses.push_back(units.mClasses.front());
                            for (i = units.mUnits.size() - 1; i >= 0; i--) {
                                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units.mUnits[i]);

                                if (unit != NULL && (unit->mClass->mTerrain & kUnitOnLand)) {
                                    onLand.push_back(unit->GetUnitID());
                                    units.mUnits.erase(units.mUnits.begin() + i);
                                }
                            }
                            made->FUN_00459980(units.mClasses, onLand, 0, 0);
                            transport->FUN_00450cea(dynamic_cast<EECPASGLand *>(group));
                            mSubGroups.push_back(made);
                        } else {
                            land->mUnknown248 = true;
                        }
                    }
                }
            }
        }
        if (sea > 0 && (S32)DAT_00917bc8.mWaterTileCount > 0 && made == NULL
            && (continent == NULL || continent->mKind != kContinentCliff)) {
            strategy.FUN_00473ca7();
            unitClass = mCommander->mPlayer->mCivilization->FUN_0046d327(true, false);
            if (unitClass != 0 && EEUnitClass::DAT_009418a0[unitClass] != NULL) {
                perUnit = EEUnitClass::DAT_009418a0[unitClass]->mField_1b0;
                if (perUnit > 0) {
                    strategy.FUN_00473ca7();

                    S32 count = (S32)URoundUp((KEPT)sea / perUnit);

                    strategy.mSize = count;
                    strategy.mLeft = count;
                    strategy.mUsesFavorites = false;
                    strategy.mKind = kStrategyAttack;
                    requirement.Clear();
                    requirement.mClassType = kClassNavalTransport;
                    requirement.mKind = kUnitsSpecified;
                    strategy.mRequirements.push_back(requirement);
                    units.mStrategy = strategy.FUN_00473e71();
                    mCommander->mPlayer->mCombatManager->mUnitSelector->FUN_00494f0d(&units);
                    if (units.mClasses.size() > 0) {
                        made = new EECPASGSeaTransport(this, kSubGroupSeaTransport);
                        made->Reference();
                        made->Dereference();
                        transport = dynamic_cast<EECPASGTransport *>(made);
                        for (i = units.mClasses.size() - 1; i >= 0; i--) {
                            EEUnitClass *chosen = EEUnitClass::DAT_009418a0[units.mClasses[i]];

                            if (chosen != NULL)
                                room += chosen->mField_1b0;
                        }
                        if (room > 0 && sea > 0 && room < sea && (KEPT)room / sea < 1.0f)
                            units.mClasses.push_back(units.mClasses.front());
                        // the water between where it goes aboard and where ashore
                        if ((land->mEmbark.GetX() != 0 || land->mEmbark.GetY() != 0)
                            && (land->mLand.GetX() != 0 || land->mLand.GetY() != 0)) {
                            U16 from = DAT_00917bc8.FUN_00412f4c(land->mEmbark.GetX(), land->mEmbark.GetY());
                            U16 to = DAT_00917bc8.FUN_00412f4c(land->mLand.GetX(), land->mLand.GetY());
                            EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID screen(from, to);

                            DAT_00917bc8.FUN_00425a1c(from, to, waters, screen);
                            if (waters.size() > 0)
                                water = waters[0];
                        }
                        for (i = units.mUnits.size() - 1; i >= 0; i--) {
                            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units.mUnits[i]);

                            if (unit != NULL && (unit->mClass->mTerrain & kUnitOnLand)) {
                                onLand.push_back(unit->GetUnitID());
                                units.mUnits.erase(units.mUnits.begin() + i);
                            }
                        }
                        made->FUN_00459980(units.mClasses, onLand, water, 0);
                        transport->FUN_00450cea(dynamic_cast<EECPASGLand *>(group));
                        mSubGroups.push_back(made);
                    }
                }
            }
        }
    }
    return transport;
}

bool EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID::FUN_00459075(U16 continent)
{
    bool is;
    U32 number = continent;

    if (continent == mFirst || continent == mSecond)
        return true;
    is = false;

    EEAIContinent *const &water = DAT_00917bc8.mContinents[number];

#ifdef PORT
    if (water != NULL && water->mKind == (mIsSpace ? kContinentSpace : kContinentWater)) {
#else
    if (water != NULL && water->mKind == kContinentWater) {
#endif
        is = DAT_00917bc8.IsConnected(mFirst, continent);
        if (is)
            is = DAT_00917bc8.IsConnected(mSecond, continent);
    }
    return is;
}

void EECPAttackGroup::FUN_00456e92(EECPAttackSubGroup *group)
{
    std::vector<EEComplexUnit *> units;
    EECPAttackSubGroup *other = NULL;
    EECPAGOrder order;

    if (group != NULL) {
        if (group->FUN_00409870() > 1) {
            group->FUN_0045bfc9(units);
            if (units.size() > 0) {
                switch (FUN_00455986(units[0]->mClass)) {
                case kSubGroupLand:
                    other = new EECPASGLand(this, kSubGroupLand);
                    break;
                case kSubGroupSea:
                    other = new EECPASGSea(this, kSubGroupSea);
                    break;
                case kSubGroupHurricane:
                    other = new EECPASGSea(this, kSubGroupHurricane);
                    break;
                case kSubGroupSubmarine:
                    other = new EECPASGSubmarine(this, kSubGroupSubmarine);
                    break;
                case kSubGroupAir:
                    other = new EECPASGAir(this, kSubGroupAir);
                    break;
                case kSubGroupAirTransport:
                    other = new EECPASGAirTransport(this, kSubGroupAirTransport);
                    break;
                case kSubGroupSeaTransport:
                    other = new EECPASGSeaTransport(this, kSubGroupSeaTransport);
                    break;
                case kSubGroupHelicopter:
                    other = new EECPASGHelicopter(this, kSubGroupHelicopter);
                    break;
                case kSubGroupAntiMatterStorm:
                    other = new EECPASGHelicopter(this, kSubGroupAntiMatterStorm);
                    break;
#ifdef PORT
                default:
                    other = MakeSpaceGroup(this, FUN_00455986(units[0]->mClass));
                    break;
#endif
                }
                if (other != NULL) {
                    group->FUN_0045b231(other, units);
                    if (other->FUN_00409870() != 0) {
                        mSubGroups.push_back(other);
                    } else {
                        FUN_00455c90(other);
                        other->FUN_0045a1b0();
                        other->Dereference();
                        other = NULL;
                    }
                }
            }
        } else {
            group->mTask.mUnknown30 = false;
        }
    }
}

bool EECPAttackGroup::FUN_004570a3(EEComplexUnit *old, EEComplexUnit *unit)
{
    bool isIn = false;

    for (S32 i = mSubGroups.size() - 1; i >= 0; i--) {
        isIn = mSubGroups[i]->FUN_0045edac(old, unit);
        if (isIn)
            break;
    }
    return isIn;
}

bool EECPAttackGroup::FUN_004570e5(EEUnit *unit)
{
    EECPAGOrder order;
    EEComplexUnit *leaving = unit->mComplexUnit;
    bool isIn = false;

    for (S32 i = mSubGroups.size() - 1; i >= 0; i--) {
        isIn = mSubGroups[i]->FUN_0045ef36(leaving);
        if (isIn && mSubGroups[i]->FUN_00409870() == 0) {
            order.mKind = kOrderRemove;
            order.FUN_00441f22(mSubGroups[i]);
            order.mIsSet = true;
            mOrders.push_back(order);
            break;
        }
    }
    return isIn;
}

void EECPAttackGroup::FUN_0045717d(U32 time)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (mSubGroups[i]->mNextUpdate <= time)
            mSubGroups[i]->FUN_0045eb89(time);
    while (!mOrders.empty()) {
        if (mOrders.front().mIsSet)
            FUN_004562c0(&mOrders.front(), time);
        mOrders.pop_front();
    }
}

#ifdef PORT
#define LISTED (IsFixed(kFixBetterUnitsAreListedOnce) ? classes : improvements)
#else
#define LISTED improvements
#endif

void EECPAttackGroup::FUN_0045720d(EECPUnitSelectionGroup &units)
{
    std::vector<U32> classes;
    std::vector<U32> improvements;
    EEComputerPlayer *player = mCommander->mPlayer;
    S32 count;
    S32 most;
    U32 i;
    U32 j;
    U32 k;

    count = player->mImprovedUnits;
    most = player->mImprovementsPerUnit;
    // ee's mistake: it looks for them in the other list, so one can be there several times
    for (j = 0; j < units.mClasses.size(); j++)
        if (std::find(LISTED.begin(), LISTED.end(), units.mClasses[j]) == LISTED.end())
            classes.push_back(units.mClasses[j]);
    for (j = 0; j < units.mUnits.size(); j++) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units.mUnits[j]);

        if (unit != NULL
            && std::find(LISTED.begin(), LISTED.end(), (U32)unit->mClass->GetIndex()) == LISTED.end())
            classes.push_back(unit->mClass->GetIndex());
    }
    FUN_00440311(classes.begin(), classes.end());
    for (i = 0; i < (U32)count; i++)
        if (classes.size() > i) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[classes[i]];

            player->GetUpgrade(unitClass->mIndex);
            improvements.clear();
            for (j = 0; j < 16; j++)
                if (player->FUN_00555575(unitClass->GetIndex(), j, NULL))
                    improvements.push_back(j);
            FUN_00440311(improvements.begin(), improvements.end());
            for (j = 0; j < (U32)most; j++)
                if (improvements.size() > j) {
                    U32 improvement = improvements[j];

                    SPEND(12, classes.size());
                    for (k = 0; k <= j; k++)
                        if (player->FUN_00555575(unitClass->GetIndex(), improvement, NULL)) {
                            player->FUN_0055bf4a(unitClass, improvement);
                            player->FUN_0055c0e0(unitClass->mIndex, improvement, false);
                        }
                }
        }
}

// the same code as others, which the linker folds
void EECPAttackGroup::FUN_006048ab(std::vector<EECPILocation> &)
{
}
