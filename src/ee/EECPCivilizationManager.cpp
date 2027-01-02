#include "EECPCivilizationManager.h"

#include "../aoc/SpacePlaces.h"
#include "../common/Edition.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "EECPResourceCenter.h"
#include "EECPUnitManager.h"
#include "DbCPBehavior.h"
#include "EEAIContinentManager.h"
#include "EECPBuildManager.h"
#include "EECPResearchManager.h"
#include "EECPResourceManager.h"
#include "EECPWallManager.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EETechTree.h"
#include "EEUCGate.h"
#include "EEUGBuildRepair.h"
#include "EEUGLoadGarrison.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#ifdef PORT
#include "../aoc/Farms.h"
#endif
#ifdef PORT
#include "../../port/FairComputer.h"
#endif

#include <algorithm>
#include <deque>

const S32 kTimeMachine = 14020;         // dbtechtree.id
const S32 kEffectSettlement = 7;        // a kind of area effect

const UString EECPCivilizationManager::DAT_008cf638("EECPCivilizationManager-Data");

// (our name) the units that are on the same continent as a tile
struct IsOnContinentOf {
    IsOnContinentOf(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(EEUnit *unit) const
    {
        return DAT_00917bc8.FUN_0042c49a(unit) == DAT_00917bc8.FUN_0042c4c2(mTile);
    }

    U2DPoint<S32> mTile;
};

bool EEUnit::FUN_0046efcf() const
{
    return mClass->mIndex == kWaypoint || mClass->mIndex == kPathPoint;
}

EECPCivilizationManager::EECPCivilizationManager(EEComputerPlayer *player)
{
    mPlayer = player;
    mResources = new EECPResourceManager(this);
    mBuild = new EECPBuildManager(this);
    mUnits = new EECPUnitManager(this);
    mResearch = new EECPResearchManager(this);
    mWalls = new EECPWallManager(this);

    mUnitCounts[kBarracks] = 0;
    mUnitCounts[kArcheryRange] = 0;
    mUnitCounts[kStable] = 0;
    mUnitCounts[kDock] = 0;
    mUnitCounts[kSiegeFactory] = 0;
    mUnitCounts[kNavalYard] = 0;
    mUnitCounts[kAirport] = 0;
    mUnitCounts[kCyberFactory] = 0;
    mUnitCounts[kUniversity] = 0;
    mUnitCounts[kTemple] = 0;
    mUnitCounts[kHospital] = 0;
    mUnitCounts[kFarm] = 0;
    mUnitCounts[kCyberLaboratory] = 0;
    mUnitCounts[kGuardTower] = 0;
    mUnitCounts[kTankFactory] = 0;
    mUnitCounts[kAntiAirGun] = 0;
#ifdef PORT
    if (IsConquest()) {
        mUnitCounts[kSpaceDock] = mUnitCounts[kSpaceTurret] = mUnitCounts[kPriestTower] = 0;
        mPerUnits[kSpaceDock] = mPlayer->mSpaceDocksPerUnits;
        mPerUnits[kSpaceTurret] = mPlayer->GetTowersPerUnits();
        mPerUnits[kPriestTower] = 12;
        mMost[kSpaceDock] = mPlayer->mSpaceDocksMax;
        mMost[kSpaceTurret] = mPlayer->GetTowersMax();
        mMost[kPriestTower] = 16;
    }
#endif

    mPerUnits[kBarracks] = mPlayer->GetBarracksPerUnits();
    mPerUnits[kArcheryRange] = mPlayer->GetArcheryRangesPerUnits();
    mPerUnits[kStable] = mPlayer->GetStablesPerUnits();
    mPerUnits[kDock] = mPlayer->GetDocksPerUnits();
    mPerUnits[kSiegeFactory] = mPlayer->GetSiegeFactoriesPerUnits();
    mPerUnits[kNavalYard] = mPlayer->GetNavalYardsPerUnits();
    mPerUnits[kAirport] = mPlayer->GetAirportsPerUnits();
    mPerUnits[kCyberFactory] = mPlayer->GetCyberFactoriesPerUnits();
    mPerUnits[kUniversity] = mPlayer->GetUniversitiesPerUnits();
    mPerUnits[kTemple] = mPlayer->GetTemplesPerUnits();
    mPerUnits[kHospital] = mPlayer->GetHospitalsPerUnits();
    mPerUnits[kFarm] = mPlayer->GetGranariesPerUnits();
    mPerUnits[kCyberLaboratory] = mPlayer->GetCyberLaboratoriesPerUnits();
    mPerUnits[kGuardTower] = mPlayer->GetTowersPerUnits();
    mPerUnits[kTankFactory] = mPlayer->GetTankFactoriesPerUnits();
    mPerUnits[kAntiAirGun] = mPlayer->GetAntiAirPerUnits();

    mMost[kBarracks] = mPlayer->GetBarracksMax();
    mMost[kArcheryRange] = mPlayer->GetArcheryRangesMax();
    mMost[kStable] = mPlayer->GetStablesMax();
    mMost[kDock] = mPlayer->GetDocksMax();
    mMost[kSiegeFactory] = mPlayer->GetSiegeFactoriesMax();
    mMost[kNavalYard] = mPlayer->GetNavalYardsMax();
    mMost[kAirport] = mPlayer->GetAirportsMax();
    mMost[kCyberFactory] = mPlayer->GetCyberFactoriesMax();
    mMost[kUniversity] = mPlayer->GetUniversitiesMax();
    mMost[kTemple] = mPlayer->GetTemplesMax();
    mMost[kHospital] = mPlayer->GetHospitalsMax();
    mMost[kFarm] = mPlayer->GetGranariesMax();
    mMost[kCyberLaboratory] = mPlayer->GetCyberLaboratoriesMax();
    mMost[kGuardTower] = mPlayer->GetTowersMax();
    mMost[kTankFactory] = mPlayer->GetTankFactoriesMax();
    mMost[kAntiAirGun] = mPlayer->GetAntiAirMax();

    mHasStarted = false;
    mMeetsRequirements = false;
    mUnknown77 = false;
    mIsAdvancing = false;
    mNextEpochAdvanceTime = 0;
    mUnknown74 = false;
    mBuildingsTime = 0;
    mRepairTime = 0;
    mBuilds = false;
    mAdvances = false;
    mSettlement = NULL;
    mTownCenter = NULL;
    mSettlementTime = 0;
    mTownCenterTime = 0;
    mHouseTime = 0;
    mAirportTime = 0;
#ifdef PORT
    mSpaceDockTime = 0;
#endif
    mIsTimeNeeded = true;
}

EECPCivilizationManager::~EECPCivilizationManager()
{
    delete mResources;
    delete mBuild;
    delete mResearch;
    delete mUnits;
    delete mWalls;
    if (mSettlement != NULL)
        mSettlement->FUN_004fcad3();
    if (mTownCenter != NULL)
        mTownCenter->FUN_004fcad3();
}

bool EECPCivilizationManager::FUN_0046c777(U32 unitClass, S32 change)
{
    bool isChanged = false;
    EETechTree *tree = mPlayer->mTechTree;
    EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(unitClass));

    if (technology != NULL) {
        U32 maker;
        EEUnitClass *unit = EEUnitClass::DAT_009418a0[unitClass];

        if (!unit->Slot54()) {
            mUnitCounts[kFarm] += change;
            mUnitCounts[kUniversity] += change;
            mUnitCounts[kTemple] += change;
            SPEND(8, technology->mData->mObjects.size());
            mUnitCounts[kHospital] += change;
            mUnitCounts[kGuardTower] += change;
#ifdef PORT
            if (IsConquest()) {
                mUnitCounts[kSpaceTurret] += change;
                mUnitCounts[kPriestTower] += change;
            }
#endif
            isChanged = true;
        }
        if (unitClass != kCitizen && unitClass != kFemaleCitizen) {
            if (unit->Slot54()) {
#ifdef PORT
                if (unitClass != kFarm && unitClass != kAntiAirGun && unitClass != kAntiAirMissile && unitClass != kRoboticFarm
                    && unitClass != kMissileTower) {
#else
                if (unitClass != kFarm && unitClass != kAntiAirGun && unitClass != kAntiAirMissile) {
#endif
                    mUnitCounts[kAntiAirGun] += change;
                    isChanged = true;
                }
            } else {
                for (U32 i = 0; i < technology->FUN_00487268(); i++) {
                    maker = technology->FUN_0042e31f(i);
                    EEUnitClass *building = EEUnitClass::DAT_009418a0[maker];
                    EETechTreeNode *node = tree->FUN_004019a1(EEUnitClass::GetTechOf(maker));

                    if (node != NULL && node->mData->mMakesObject && building != NULL && building->Slot54()) {
                        std::map<U32, S32>::iterator at = mUnitCounts.find(maker);

                        if (at != mUnitCounts.end()) {
                            (*at).second += change;
                            isChanged = true;
                        }
                    }
                }
            }
        }
    }
    return isChanged;
}

void EECPCivilizationManager::AttemptEpochAdvance(U32 time)
{
    EETechTree *tree = mPlayer->mTechTree;
    S32 epoch = tree->GetCurrentEpoch();

    if (epoch < EEWorld::DAT_00918300.mOptions.mEndingEpoch) {
        S32 next = epoch + 1;
        EETechTreeEpoch *node = tree->GetEpoch(next);

        if (time >= mNextEpochAdvanceTime) {
            S32 missing = node->GetField_fc() - node->FUN_005bd681();

            if (missing > 0) {
                if (!mMeetsRequirements && mAdvances) {
                    ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance meeting SOL requirements(1)\n");
                    mResearch->FUN_004860d6(missing);
                    mMeetsRequirements = true;
                }
            } else {
                mMeetsRequirements = false;
                mUnits->FUN_0048feb9(next);
                mBuild->FUN_00468386(next);
                missing = node->GetField_fc() - node->FUN_005bd681();
                if (missing > 0 && mAdvances) {
                    ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance meeting SOL requirements(2)\n");
                    mResearch->FUN_004860d6(missing);
                    mMeetsRequirements = true;
                } else if (!mPlayer->mIgnoresHumansLevel && epoch > FUN_0046d436()) {
                    SetNextEpochAdvanceTime(time + 60000, true);
                } else {
                    mResearch->FUN_00485f57(node->mData->mId);
                    ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance advancing epoch at time %d\n", time);
                    mIsAdvancing = true;
                }
            }
        }
    }
}

void EECPCivilizationManager::FUN_0046ca7e(EEComplexUnit *building)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEComplexUnit *> citizens;
    EETechTree *tree = mPlayer->mTechTree;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U16 area = DAT_00917bc8.FUN_0041e111(building);
    bool isIslands = map != NULL && map->GetIsApart();
    S32 trained;
    S32 room = building->GetClass()->mField_338 - building->mUnknown284;

    if (building->GetClass()->mIndex == kTownCenter && isIslands) {
        if (room > 0) {
            EETechTreeNode *technology = tree != NULL ? tree->FUN_004019a1(EEUnitClass::GetTechOf(kCitizen)) : NULL;

            if (technology != NULL && mPlayer->FUN_00557115(technology, kTownCenter, room)) {
                QueuedUnits_0049014f queued;

                queued.mUnitClass = kCitizen;
                queued.mCount = room;
                queued.mTown = 0;
                queued.mContinent = area;
                mUnits->FUN_0049014f(queued, trained);
                room -= trained;
            }
            if (room > 0)
                mUnits->FUN_0048fb70(kCitizen, room, 0, area);
        }
    } else {
        mUnits->FUN_0048f725(citizens);
        for (std::vector<EEComplexUnit *>::iterator at = citizens.begin(); at != citizens.end() && room > 0; ++at) {
            EEComplexUnit *citizen = *at;

            if ((citizen->IsIdle() || citizen->GetState() == kStateWaitForOpenPosition
                 || (isIslands && mUnits->FUN_0048f7cb(citizen)))
#ifdef PORT
                && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(citizen), area, mPlayer) && citizen->mUnknown1d8 == NULL) {
#else
                && DAT_00917bc8.FUN_0041e111(citizen) == area && citizen->mUnknown1d8 == NULL) {
#endif
                EEUGLoadGarrison *goal = dynamic_cast<EEUGLoadGarrison *>(building->GetUnknown1ec());

                if (goal == NULL) {
                    units.clear();
                    units.push_back(citizen);
                    goal = new EEUGLoadGarrison(building, units, true);
                    building->FUN_005f05bd(goal, false, 0);
                    building->FUN_005efcf0(kStateWaitForGarrisonCost);
                    building->GetClass()->FUN_0061ad41(building);
                } else
                    goal->FUN_0061321d(citizen);
                citizen->FUN_005e9664(0);
                citizen->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                citizen->FUN_005efcf0(kStatePrepareToMove);
                citizen->GetClass()->FUN_0061ad41(citizen);
                room--;
            }
        }
        if (room > 0)
            building->FUN_005e88c6(building->mUnknown284 + room, building->mUnknown288);
    }
}

// (our names) Farms can be robotic ones
#ifdef PORT
#define IS_FARMS (kind == kFarm)
#define FARM_CLASS unitClass
#else
#define IS_FARMS (unitClass == kFarm)
#define FARM_CLASS kFarm
#endif

void EECPCivilizationManager::FUN_0046cd18()
{
    std::deque<EEComplexUnit *>::iterator farm;
    std::map<U32, S32>::iterator at;
    U32 count = 0;
    U32 unfinished = 0;
    EETechTree *tree = mPlayer->mTechTree;
    U32 theIsWithoutSea = EEWorld::DAT_00918300.GetMap()->GetIsWithoutSea();
    bool isWithoutSea = EEWorld::DAT_00918300.GetMap() != NULL && theIsWithoutSea;

    if (mPlayer->mBuildsAndRepairs && mBuilds) {
        for (at = mUnitCounts.begin(); at != mUnitCounts.end(); ++at) {
            S32 kind = (*at).first;
            S32 units = (*at).second;
            U32 unitClass;

            if (kind == kGuardTower)
                unitClass = FUN_0046d2b1();
            else if (kind == kAntiAirGun)
                unitClass = FUN_0046d1dd();
#ifdef PORT
            else if (kind == kFarm)
                unitClass = GetFarmClass();
#endif
            else
                unitClass = kind;

            EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(unitClass));

            if (technology != NULL && !technology->FUN_005be74a() && tree->GetCurrentEpoch() >= technology->mEpoch) {
                S32 perUnits = mPerUnits[kind];
#ifdef PORT
                if (perUnits == 0)              // a scenario's: none for any number
                    continue;
                if (IsConquest() && !technology->FUN_005be746())
                    continue;
#endif
                S32 most = mMost[kind];
                S32 wanted = units / perUnits;

                if (units % perUnits != 0)
                    wanted++;
                if (most > 0 && wanted > most)
                    wanted = most;
                if (IS_FARMS) {
                    if (mPlayer->mUnknownefa) {
                        count = wanted;
                    } else {
                        std::deque<EEComplexUnit *> *farms = mUnits->FUN_0048f8af(FARM_CLASS);

                        // without one, count is still that of the kind before
                        if (farms != NULL) {
                            count = 0;
                            unfinished = 0;
                            for (farm = farms->begin(); farm != farms->end(); farm++)
                                if ((*farm)->GetComplexUnit()->GetUnknown340())
                                    count++;
                                else
                                    unfinished++;
                        }
#ifdef PORT
                        else if (IsFixed(kFixFarmsAreCounted))
                            count = unfinished = 0;
#endif
                    }
                } else
                    count = mUnits->FUN_0048f885(unitClass);

                U32 toBuild = 0;

                switch (unitClass) {
#ifdef PORT
                case kSpaceDock:
#endif
                case kBarracks:
                case kDock:
                case kArcheryRange:
                case kSiegeFactory:
                case kStable:
                case kNavalYard:
                case kAirport:
                case kTankFactory:
                case kCyberFactory:
                case kCyberLaboratory: {
                    S32 least;

                    if (mPlayer->FUN_00431141()) {
                        if (mPlayer->mDifficulty == 0)
                            least = mPlayer->mMilitaryBuildingsMinDeathmatchEasy;
                        else if (mPlayer->mDifficulty == 2)
                            least = mPlayer->mMilitaryBuildingsMinDeathmatchHard;
                        else
                            least = mPlayer->mMilitaryBuildingsMinDeathmatchMedium;
                    } else {
                        if (mPlayer->mDifficulty == 0)
                            least = mPlayer->mMilitaryBuildingsMinEasy;
                        else if (mPlayer->mDifficulty == 2)
                            least = mPlayer->mMilitaryBuildingsMinHard;
                        else
                            least = mPlayer->mMilitaryBuildingsMinMedium;
                    }
                    if (count == 0)
                        toBuild = least;
                    else if ((S32)count < wanted)
                        toBuild = mPlayer->FUN_00431141() ? wanted - count : 1;
                    if (isWithoutSea && (unitClass == kDock || unitClass == kNavalYard))
                        toBuild = 0;
                    if (unitClass == kAirport && !mPlayer->mHasAttacked)
                        toBuild = 0;
                    break;
                }
                default:
                    if (wanted > 0 && (S32)count < wanted)
                        toBuild = 1;
                    break;
                }
#ifdef PORT
                // without space there's no use for them
                if ((unitClass == kSpaceDock || unitClass == kSpaceTurret) && !DAT_00917bc8.HasSpace())
                    toBuild = 0;
#endif
                if (toBuild > 0 && !mBuild->FUN_00465640(unitClass)) {
                    // the farms come with a granary
                    if (!(IS_FARMS && unfinished == 0)) {
                        for (S32 i = 0; i < toBuild; i++)
                            mBuild->FUN_0046802d(unitClass, true, false);
                    } else {
                        if (!mBuild->FUN_00465640(kGranary))
                            mBuild->FUN_0046802d(kGranary, true, false);
                    }
                }
            }
        }
        mUnknown74 = true;
    }
}

void EECPCivilizationManager::FUN_0046d06b()
{
    U2DPoint<S32> place;

    if (!mBuild->FUN_00465640(kHouse)) {
        for (U32 i = 0; i < mPlayer->FUN_0046bf56(); i++) {
            EECPResourceCenter *area = mPlayer->FUN_0043142d(i);

            if (area->mDropOff != NULL && area->FUN_004882ec() < 1.0f && area->FUN_004874f6(kHouse, place)) {
                mBuild->FUN_00468189(kHouse, place.GetX(), place.GetY());
                break;
            }
        }
    }
}

#ifdef PORT
// What farms it builds
U32 EECPCivilizationManager::GetFarmClass() const
{
    return ::GetFarmClass(mPlayer);
}

// As below, for The Art of Conquest (aoc:0046fbe2): in space it's by space docks
S32 EECPCivilizationManager::GetConquestTransport()
{
    U2DPoint<S32> place;
    EETechTree *tree = mPlayer->mTechTree;
    bool isSpace = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap();
    bool isBySea = mUnits->FUN_0048f885(kDock) != 0;
    bool isByAir = mUnits->FUN_0048f885(kAirport) != 0 && !isSpace;
    bool isBySpace = mUnits->FUN_0048f885(kSpaceDock) != 0;

    if (!isByAir && !isBySea && !isBySpace && tree != NULL) {
        U32 time = gPhysicsThread->mTime;
        U32 &next = isSpace ? mSpaceDockTime : mAirportTime;
        U32 building = isSpace ? kSpaceDock : kAirport;
        EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(building));

        if (technology != NULL && tree->GetCurrentEpoch() >= technology->mEpoch && (next == 0 || time > next)) {
            (isSpace ? isBySpace : isByAir) = mBuild->FUN_00467b1e(building, place);
            next = time + 120000 + (next == 0 ? mPlayer->GetPlayerNumber() * 17000 : 0);
        }
        isBySea = !isSpace && !isByAir;
    }
    return FUN_0046d327(isBySea, isByAir, isBySpace);
}
#endif

S32 EECPCivilizationManager::FUN_0046d0ef()
{
#ifdef PORT
    if (IsConquest())
        return GetConquestTransport();
#endif
    U2DPoint<S32> place;
    EETechTree *tree = mPlayer->mTechTree;
    U32 time = gPhysicsThread->mTime;
    bool isBySea = mUnits->FUN_0048f885(kDock) != 0;
    bool isByAir = mUnits->FUN_0048f885(kAirport) != 0;

    if (!isByAir && !isBySea) {
        if (tree != NULL) {
            EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(kAirport));

            if (technology != NULL && tree->GetCurrentEpoch() >= technology->mEpoch
                && (mAirportTime == 0 || time > mAirportTime)) {
                isByAir = mBuild->FUN_00467b1e(kAirport, place);
                // not at the same time as the other players
                if (mAirportTime == 0)
                    mAirportTime = time + mPlayer->GetPlayerNumber() * 17000 + 120000;
                else
                    mAirportTime = time + 120000;
            }
        }
        isBySea = !isByAir;
    }
    return FUN_0046d327(isBySea, isByAir);
}

S32 EECPCivilizationManager::FUN_0046d1dd()
{
    S32 unitClass = 0;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 9:
    case 10:
    case 11:
        unitClass = kAntiAirGun;
        break;
    case 12:
    case 13:
        unitClass = kAntiAirMissile;
        break;
#ifdef PORT
    case 14:
        unitClass = kMissileTower;
        break;
#endif
    }
    return unitClass;
}

S32 EECPCivilizationManager::FUN_0046d209()
{
    S32 unitClass = 0;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 0:
    case 1:
    case 2:
        unitClass = kFishingBoatStone;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        unitClass = kFishingBoatBronze;
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
#ifdef PORT
    case 14:
#endif
        unitClass = kFishingBoatModern;
        break;
    }
    return unitClass;
}

S32 EECPCivilizationManager::FUN_0046d23b()
{
    S32 unitClass = 0;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 0:
    case 1:
        unitClass = kGate;
        break;
    case 2:
        unitClass = 473;
        break;
    case 3:
    case 4:
        unitClass = 454;
        break;
    case 5:
    case 6:
        unitClass = 444;
        break;
    case 7:
    case 8:
        unitClass = 443;
        break;
    case 9:
    case 10:
    case 11:
        unitClass = 442;
        break;
    case 12:
    case 13:
        unitClass = 294;
        break;
#ifdef PORT
    case 14:
        unitClass = kSpaceGate;
        break;
#endif
    }
    return unitClass;
}

S32 EECPCivilizationManager::FUN_0046d2b1()
{
    S32 unitClass = 0;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 0:
    case 1:
        unitClass = kGuardTower;
        break;
    case 2:
        unitClass = 461;
        break;
    case 3:
    case 4:
        unitClass = 462;
        break;
    case 5:
    case 6:
        unitClass = 463;
        break;
    case 7:
    case 8:
        unitClass = 464;
        break;
    case 9:
    case 10:
    case 11:
        unitClass = 465;
        break;
    case 12:
    case 13:
        unitClass = 466;
        break;
#ifdef PORT
    case 14:
        unitClass = 765;
        break;
#endif
    }
    return unitClass;
}

#ifdef PORT
S32 EECPCivilizationManager::FUN_0046d327(bool isBySea, bool isByAir, bool isBySpace)
#else
S32 EECPCivilizationManager::FUN_0046d327(bool isBySea, bool isByAir)
#endif
{
#ifdef PORT
    if (isBySpace && mPlayer->mTechTree->GetCurrentEpoch() == 14)
        return kSpaceTransport;
#endif
    S32 unitClass = 0;
    S32 ship;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 0:
    case 1:
        if (isBySea)
            unitClass = kTransportStone;
        break;
    case 2:
        if (isBySea)
            unitClass = kTransportCopper;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (isBySea)
            unitClass = kTransportBronze;
        break;
    case 7:
    case 8:
        if (isBySea)
            unitClass = kTransportImperial;
        break;
    case 9:
    case 10:
        if (isBySea)
            unitClass = kTransportAtomic;
        break;
    case 11:
    case 12:
        ship = kTransportAtomic;
        goto byAirOrSea;
    case 13:
#ifdef PORT
    case 14:
#endif
        ship = kTransportGargantua;
    byAirOrSea:
        if (isByAir)
            unitClass = kTransportHelicopter;
        else if (isBySea)
            unitClass = ship;
        break;
    }
    return unitClass;
}

S32 EECPCivilizationManager::FUN_0046d3c7()
{
    S32 unitClass = 0;

    switch (mPlayer->mTechTree->GetCurrentEpoch()) {
    case 2:
        unitClass = 467;
        break;
    case 3:
    case 4:
        unitClass = 468;
        break;
    case 5:
    case 6:
        unitClass = 469;
        break;
    case 7:
    case 8:
        unitClass = 470;
        break;
    case 9:
    case 10:
    case 11:
        unitClass = 471;
        break;
    case 12:
    case 13:
        unitClass = 472;
        break;
#ifdef PORT
    case 14:
        unitClass = kSpaceWall;
        break;
#endif
    }
    return unitClass;
}

S32 EECPCivilizationManager::FUN_0046d436()
{
    S32 latest = 0;

    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

        if (player->Slot74()) {
            EETechTree *tree = player->mTechTree;

            if (tree != NULL) {
                S32 epoch = tree->GetCurrentEpoch();

                if (latest > epoch)
                    epoch = latest;
                latest = epoch;
            }
        }
    }
    return latest;
}

bool EECPCivilizationManager::FUN_0046d485()
{
    EETechTree *tree = mPlayer->mTechTree;
    bool isLater = false;

    if (tree != NULL) {
        S32 epoch = tree->GetCurrentEpoch();

        isLater = FUN_0046d436() > epoch;
    }
    return isLater;
}

S32 EECPCivilizationManager::FUN_0046d4a7(U32 major, U32 minor, FSFile &file)
{
    std::vector<U2DPoint<S32> > unused;         // of a type with a destructor; nothing else shows
    U32 id;
    S32 result = mResources->FUN_0048c5b2(major, minor, file);

    if (result == keseOK)
        result = mBuild->FUN_00467d18(major, minor, file);
    if (result == keseOK)
        result = mResearch->FUN_00485d95(major, minor, file);
    if (result == keseOK)
        result = mUnits->FUN_0048f8d6(major, minor, file);
    if (result == keseOK)
        result = file.Read(mHasStarted);
    if (result == keseOK)
        result = file.Read(mMeetsRequirements);
    if (result == keseOK)
        result = file.Read(mUnknown77);
    if (result == keseOK)
        result = file.Read(mIsAdvancing);
    if (result == keseOK)
        result = file.Read(mNextEpochAdvanceTime);
    if (result == keseOK)
        result = file.Read(mIsTimeNeeded);
    if (result == keseOK)
        result = file.Read(mBuildingsTime);
    if (result == keseOK)
        result = file.Read(mUnknown74);
    if (result == keseOK)
        result = file.Read(mAdvances);
    if (result == keseOK)
        result = file.Read(mBuilds);
    if (result == keseOK) {
        result = file.Read(id);
        mSettlement = (EEComplexUnit *)id;          // until FUN_0046db0e
    }
    if (result == keseOK)
        result = file.Read(mSettlementTime);
    if (result == keseOK)
        result = file.Read(mHouseTime);
    if (result == keseOK)
        result = mWalls->FUN_00499178(major, minor, file);
    if (result == keseOK) {
        result = file.Read(id);
        mTownCenter = (EEComplexUnit *)id;
    }
    if (result == keseOK)
        result = file.Read(mTownCenterTime);
    if (result == keseOK)
        result = file.Read(mBuildsHouses);
    return result;
}

bool EECPCivilizationManager::FUN_0046d68f(S32 resource, S32 amount)
{
    return amount < mPlayer->mResources[resource];
}

void EECPCivilizationManager::FUN_0046d6ad(std::vector<EEReplacedUnit> &units)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (mSettlement != NULL || mTownCenter != NULL)
        for (std::vector<EEReplacedUnit>::iterator at = units.begin(); at != units.end(); ++at) {
            if (mSettlement == (*at).mFrom) {
                FUN_0046df6b();
                // on islands the citizens are from elsewhere: new ones for the place they left
                if (map != NULL && map->GetIsApart()) {
                    EEComplexUnit *settlement = (*at).mFrom;
                    S32 room = settlement->GetClass()->mField_338;

                    mUnits->FUN_0048fb70(kCitizen, room, 0, DAT_00917bc8.FUN_0041e111(settlement));
                }
                break;
            }
            if (mTownCenter == (*at).mFrom) {
                FUN_0046e012();
                break;
            }
        }
    mResources->FUN_0048c760(units);
    mWalls->FUN_004997ee(units);
}

void EECPCivilizationManager::FUN_0046d745()
{
    mBuild->FUN_0046831b();
    mResearch->FUN_00486511();
    mResources->FUN_0048c95a();
    mUnits->FUN_0048fe8d();
    mWalls->FUN_004998a2();
    mMeetsRequirements = mUnknown77 = mIsAdvancing = false;
}

void EECPCivilizationManager::FUN_0046d77d()
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEComplexUnit *> damaged;
    std::vector<EEComplexUnit *>::iterator at;
    U32 count;
    U32 i;
    EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;

    damaged = mUnknown28;
    for (; unit != NULL; unit = (EEUnit *)unit->mNext) {
        EEUnitClass *unitClass = unit->GetClass();

        if (unitClass->Slot54() && unit->mLink != NULL
            && (unit->GetComplexUnit()->GetUnknown340() || unit->GetComplexUnit()->mUnknown274 == 0)
            && (KEPT)unit->mHitPoints / unit->GetUpgrade()->mHitPoints < 0.8f
            && unit->GetComplexUnit()->mUnknown1cc == NULL && unitClass->mIndex != kVolcano
#ifdef PORT
            && unitClass->mIndex != kRoboticFarm
#endif
            && unitClass->mIndex != kFarm && (!unitClass->mIsInSet9 || unit->mHitPoints > 1)) {
            EEComplexUnit *building = unit->GetComplexUnit();

            std::vector<EEComplexUnit *>::iterator found = std::find(damaged.begin(), damaged.end(), building);

            if (found == damaged.end())
                damaged.push_back(unit->GetComplexUnit());
        }
    }
    count = damaged.size();
    if (count > 0) {
        mUnits->FUN_0048f3a6(citizens);
        if (citizens.size() > 0)
            for (i = 0; i < count && citizens.size() > 0; i++) {
                EEComplexUnit *building = damaged[i];

                std::sort(citizens.begin(), citizens.end(),
                          NearestUnitSorter(building->mTileY, building->mTileX));
                at = citizens.begin();
#ifdef PORT
                if (building->GetClass()->mIndex != kDock && building->GetClass()->mIndex != kNavalYard
                    && !IsBuiltAtSpace(building->GetClass()->mIndex))
#else
                if (building->GetClass()->mIndex != kDock && building->GetClass()->mIndex != kNavalYard)
#endif
#ifdef PORT
                    for (; at != citizens.end()
                           && !DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(*at), DAT_00917bc8.FUN_0041e111(building), mPlayer);)
                        ++at;
#else
                    at = std::find_if(citizens.begin(), citizens.end(), IsOnContinentOf(building->FUN_00409823()));
#endif
                if (at != citizens.end()) {
                    EEComplexUnit *citizen = *at;

                    citizens.erase(at);

                    EEUCGate *gate = dynamic_cast<EEUCGate *>(building->GetClass());

                    if (gate != NULL && building->mUnknown1cc == NULL && building->mUnknown1d0 != NULL) {
                        float distance = citizen->FUN_00406d5e(gate->FUN_006030ea(building));

                        if (citizen->FUN_00406d5e(gate->FUN_0060310e(building)) > distance)
                            building = gate->FUN_006030ea(building);
                        else
                            building = gate->FUN_0060310e(building);
                    }
                    citizen->FUN_005f05bd(new EEUGBuildRepair(mPlayer, building, true), true, 0);
                    citizen->GetClass()->FUN_0061ad41(citizen);
                    at = std::find(mUnknown28.begin(), mUnknown28.end(), building);
                    if (at != mUnknown28.end())
                        mUnknown28.erase(at);
                }
            }
    }
}

S32 EECPCivilizationManager::FUN_0046db0e(U32 major, U32 minor)
{
    S32 result = mBuild->FUN_00468438(major, minor);

    if (result == keseOK)
        result = mUnits->FUN_0048ffa8(major, minor);
    if (result == keseOK)
        result = mResources->FUN_0048c977(major, minor);
    if (result == keseOK)
        result = mResearch->FUN_004865bc(major, minor);
    if (result == keseOK)
        result = mWalls->FUN_004998a7(major, minor);
    if (result == keseOK) {
        for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (!unit->FUN_0046efcf())
                FUN_0046c777(unit->GetClass()->mIndex, 1);
        if (mNextEpochAdvanceTime > 4000000000) {
            mIsAdvancing = false;
            mIsTimeNeeded = true;
        } else
            mNextEpochAdvanceTime += gPhysicsThread->mTime;

        U32 id = (U32)mSettlement;

        mSettlement = NULL;
        if (id != kNoUnit) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id));

            if (unit != NULL) {
                mSettlement = unit;
                unit->Reference();
            }
        }
        id = (U32)mTownCenter;
        mTownCenter = NULL;
        if (id != kNoUnit) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id));

            if (unit != NULL) {
                mTownCenter = unit;
                unit->Reference();
            }
        }
        mSettlementTime += gPhysicsThread->mTime;
        mHouseTime += gPhysicsThread->mTime;
        mTownCenterTime += gPhysicsThread->mTime;
    }
    return result;
}

S32 EECPCivilizationManager::FUN_0046dc72(U32 major, U32 minor, FSFile &file)
{
    S32 result = mResources->FUN_0048ca54(major, minor, file);

    U32 id;

    if (result == keseOK)
        result = mBuild->FUN_00468464(major, minor, file);
    if (result == keseOK)
        result = mResearch->FUN_00486808(major, minor, file);
    if (result == keseOK)
        result = mUnits->FUN_0048ffc1(major, minor, file);
    if (result == keseOK)
        result = file.Write(mHasStarted);
    if (result == keseOK)
        result = file.Write(mMeetsRequirements);
    if (result == keseOK)
        result = file.Write(mUnknown77);
    if (result == keseOK)
        result = file.Write(mIsAdvancing);
    if (result == keseOK) {
        U32 left = mNextEpochAdvanceTime - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    if (result == keseOK)
        result = file.Write(mIsTimeNeeded);
    if (result == keseOK)
        result = file.Write(mBuildingsTime);
    if (result == keseOK) {
        mUnknown74 = true;
        result = file.Write(mUnknown74);
    }
    if (result == keseOK)
        result = file.Write(mAdvances);
    if (result == keseOK)
        result = file.Write(mBuilds);
    if (result == keseOK) {
        id = mSettlement != NULL ? mSettlement->GetUnitID() : kNoUnit;

        result = file.Write(id);
    }
    if (result == keseOK) {
        U32 left = mSettlementTime - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    if (result == keseOK) {
        U32 left = mHouseTime - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    if (result == keseOK)
        result = mWalls->FUN_00499a82(major, minor, file);
    if (result == keseOK) {
        id = mTownCenter != NULL ? mTownCenter->GetUnitID() : kNoUnit;

        result = file.Write(id);
    }
    if (result == keseOK) {
        U32 left = mTownCenterTime - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    if (result == keseOK)
        result = file.Write(mBuildsHouses);
    return result;
}

void EECPCivilizationManager::SetNextEpochAdvanceTime(U32 time, bool isActual)
{
    float factor = DAT_008cfa80[94].c;              // 2: how much later it is for each that is ahead of the people
    S32 epoch = mPlayer->mTechTree->GetCurrentEpoch();

    if (isActual) {
        mNextEpochAdvanceTime = time;
        ESDebugOut("EECPCivilizationManager::SetNextEpochAdvanceTime  setting actual next epoch advance time to %d\n",
                   time);
    } else {
        S32 least = mPlayer->mEpochMinutesMin;
        S32 most = mPlayer->mEpochMinutesMax;
        float minutes = gPhysicsThread->FUN_005531a8(least, most);

        minutes = mPlayer->FUN_004310f9() * minutes;
        if (!mPlayer->mIgnoresHumansLevel) {
            S32 latest = FUN_0046d436();

            if (epoch > latest)
                minutes *= factor;
            else if (epoch < latest)
                minutes /= factor;
#ifdef PORT
            if (IsConquest() && latest - epoch > 2)
                minutes *= 0.25f;
#endif
        }
        mNextEpochAdvanceTime = time + URound(minutes * 60000.0f);
        ESDebugOut("EECPCivilizationManager::SetNextEpochAdvanceTime  setting next epoch advance time to %d (%f)\n",
                   mNextEpochAdvanceTime, minutes);
    }
}

void EECPCivilizationManager::FUN_0046df6b()
{
    std::vector<EEComplexUnit *> citizens;

    mUnits->FUN_0048f725(citizens);
    for (U32 i = 0, count = citizens.size(); i < count; i++) {
        EEComplexUnit *citizen = citizens[i];
        EEUGLoadGarrison *goal = dynamic_cast<EEUGLoadGarrison *>(citizen->GetUnknown1ec());

        if (goal != NULL && goal->mContainer == mSettlement) {
            citizen->FUN_005e9664(0);
            citizen->FUN_005efcf0(kStateIdle);
            citizen->GetClass()->FUN_0061ad41(citizen);
        }
    }
    mSettlement->FUN_004fcad3();
    mSettlement = NULL;
}

void EECPCivilizationManager::FUN_0046e012()
{
    std::vector<EEComplexUnit *> citizens;

    mUnits->FUN_0048f725(citizens);
    for (U32 i = 0, count = citizens.size(); i < count; i++) {
        EEComplexUnit *citizen = citizens[i];
        EEUGLoadGarrison *goal = dynamic_cast<EEUGLoadGarrison *>(citizen->GetUnknown1ec());

        if (goal != NULL && goal->mContainer == mTownCenter) {
            citizen->FUN_005e9664(0);
            citizen->FUN_005efcf0(kStateIdle);
            citizen->GetClass()->FUN_0061ad41(citizen);
        }
    }
    mTownCenter->FUN_004fcad3();
    mTownCenter = NULL;
}

void EECPCivilizationManager::FUN_0046e0b9(EEUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    EEComplexUnit *complex = unit->GetComplexUnit();

    if (unit->mHitPoints > 0)
        mUnits->FUN_004905df(unit, false);
    if (!unit->FUN_0046efcf())
        FUN_0046c777(unit->GetClass()->mIndex, 1);
    if (unit->GetClass()->mClassType == 6 && (mSettlement != NULL || mTownCenter != NULL)) {
        EEComplexUnit *building;

        if (mSettlement != NULL && mTownCenter != NULL)
            building = gPhysicsThread->mRandom.Generate() > 0.5f ? mTownCenter : mSettlement;
        else
            building = mSettlement != NULL ? mSettlement : mTownCenter;

        EEUGLoadGarrison *goal = dynamic_cast<EEUGLoadGarrison *>(building->GetUnknown1ec());

        if (goal == NULL) {
            units.push_back(complex);
            goal = new EEUGLoadGarrison(building, units, true);
            building->FUN_005f05bd(goal, false, 0);
            building->FUN_005efcf0(kStateWaitForGarrisonCost);
            building->GetClass()->FUN_0061ad41(building);
        } else
            goal->FUN_0061321d(complex);
        complex->FUN_005e9664(0);
        complex->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
        complex->FUN_005efcf0(kStatePrepareToMove);
        complex->GetClass()->FUN_0061ad41(complex);
    }
    if (unit->GetClass()->Slot54() || (unit->GetClass()->mIsInSet9 && !unit->GetClass()->mUnknown61e))
        mWalls->FUN_00499c34(unit);
}

void EECPCivilizationManager::FUN_0046e246(EEUnit *unit, bool a)
{
    mUnits->FUN_00490866(unit);
    if (unit->GetClass()->mIndex == kCitizen || unit->GetClass()->mIndex == kFemaleCitizen)
        mResources->FUN_0048b2d5(unit->GetComplexUnit());
    if (!unit->FUN_0046efcf())
        FUN_0046c777(unit->GetClass()->mIndex, -1);
    if (unit->GetClass()->Slot54() || (unit->GetClass()->mIsInSet9 && !unit->GetClass()->mUnknown61e))
        mWalls->FUN_00499c79(unit, a);
}

void EECPCivilizationManager::Update(U32 time)
{
    UWideString unused1;                // these three do nothing
    UWideString unused2;
    EEGameOptions unusedOptions;
    EETechTree *tree = mPlayer->mTechTree;

    if (!mHasStarted) {
        EETechTreeNode *technology = tree->FUN_004019a1(kTimeMachine);

        if (technology != NULL) {
            if (technology->mData->mMakesObject) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[technology->mData->mObject];

                if (unitClass != NULL) {
                    if (unitClass->Slot54())
                        mBuild->FUN_0046802d(technology->mData->mObject, false, false);
                    else
                        mUnits->FUN_0048fb70(technology->mData->mObject, 1, 0, 0);
                }
            } else
                mResearch->FUN_00485f32(kTimeMachine);
        }
        if (tree != NULL) {
            technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(kCitizen));
            mResources->FUN_0048b9e9(technology, mUnits->FUN_0048eddb());
        }
        mHasStarted = true;
    }
    if (mIsTimeNeeded) {
        SetNextEpochAdvanceTime(time, false);
        mIsTimeNeeded = false;
    }
    mUnits->FUN_00490ad6(time);
    mResources->FUN_0048d263(time);
    mBuild->FUN_00468540(time);
    mResearch->Update(time);
    mWalls->FUN_00499e20(time);
#ifdef PORT
    if (mPlayer->PlaysFair()) {
        if (!mIsAdvancing && FairMayAdvance(*this)) {
            mNextEpochAdvanceTime = time;
            AttemptEpochAdvance(time);
        }
    } else
#endif
    if (!mIsAdvancing
        && (mBuild->FUN_00467ff5() || mResearch->FUN_00485ef7() || mUnits->FUN_0048fa7d() || FUN_0046d485()))
        AttemptEpochAdvance(time);
    if (mUnknown74) {
        mUnknown74 = false;
        mBuildingsTime = time;
    } else if (mBuildingsTime == 0 || time - mBuildingsTime > 30000) {
        ESDebugOut("EECPCivilizationManager::Update:  checking building counts at time %d\n", time);
        FUN_0046cd18();
    }
    if (mPlayer->mBuildsAndRepairs && time >= mRepairTime) {
        FUN_0046d77d();
        mRepairTime = time + 31000;
    }
    if (mPlayer->mBuildsAndRepairs && time >= mSettlementTime) {
        if (mSettlementTime > 0)
            FUN_0046e51e();
        mSettlementTime = time + mPlayer->mTownCenterUpgradeSeconds * 60000;
    }
    if (mPlayer->mBuildsAndRepairs && time >= mTownCenterTime) {
        if (mTownCenterTime > 0)
            FUN_0046e817();
        mTownCenterTime = time + mPlayer->mCapitolUpgradeSeconds * 60000;
    }
    if (mBuildsHouses && time >= mHouseTime) {
        if (mHouseTime > 0)
            FUN_0046d06b();
        mHouseTime = time + 59000;
    }
}

void EECPCivilizationManager::FUN_0046e51e()
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEComplexUnit *> settlements;
    U2DPoint<S32> start;
    EEComplexUnit *building;
    EETechTree *tree = mPlayer->mTechTree;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    SPEND(32, citizens.size());
    mBuild->GetStart(start);
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY());
        EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(kCitizen));

        if (mSettlement != NULL && mSettlement->mHitPoints <= 0)
            FUN_0046df6b();
        if (mSettlement == NULL && !mUnits->FUN_0048e9d8(kCitizen) && !mUnits->FUN_0048e9d8(kFemaleCitizen)) {
            if (map != NULL && map->GetIsApart()) {
                for (U32 i = 0; i < mPlayer->FUN_0046bf56() && mSettlement == NULL; i++) {
                    EECPResourceCenter *area = mPlayer->FUN_0043142d(i);

                    building = area->mDropOff;

                    if (building != NULL && building->GetClass()->mIndex == kSettlement
                        && !building->FUN_005ec271(kEffectSettlement)) {
                        mUnits->FUN_0048f725(citizens);
                        for (std::vector<EEComplexUnit *>::iterator at = citizens.begin(); at != citizens.end();)
                            if (mUnits->FUN_0048f7cb(*at)
#ifdef PORT
                                && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(*at), DAT_00917bc8.FUN_0041e111(building),
                                                          mPlayer))
#else
                                && DAT_00917bc8.FUN_0042c49a(*at) == DAT_00917bc8.FUN_0042c49a(building))
#endif
                                ++at;
                            else
                                at = citizens.erase(at);
                        if (citizens.size() >= building->GetClass()->mField_338 - building->mUnknown284)
                            settlements.push_back(building);
                    }
                }
            } else {
                for (U32 i = 0; i < mPlayer->FUN_0046bf56() && mSettlement == NULL; i++) {
                    EECPResourceCenter *area = mPlayer->FUN_0043142d(i);

                    building = area->mDropOff;

                    if (building != NULL && building->GetClass()->mIndex == kSettlement
                        && !building->FUN_005ec271(kEffectSettlement)
#ifdef PORT
                        && (DAT_00917bc8.FUN_0042c49a(building) == continent
                            || (IsConquest() && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(building),
                                                                       DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY()), mPlayer))))
#else
                        && DAT_00917bc8.FUN_0042c49a(building) == continent)
#endif
                        settlements.push_back(building);
                }
            }
            if (settlements.size() > 0) {
                EEComplexUnit *building = settlements[gPhysicsThread->FUN_004605b6(settlements)];

                if (building != NULL) {
                    U32 room = building->GetClass()->mField_338 - building->mUnknown284;
                    U32 enough = URound(room * 2.5f);

                    if (mUnits->FUN_0048f819() >= enough || mPlayer->FUN_00557115(technology, kCapitol, room)) {
                        mSettlement = building;
                        building->Reference();
                        FUN_0046ca7e(mSettlement);
                    }
                }
            }
        }
    }
}

void EECPCivilizationManager::FUN_0046e817()
{
    std::vector<EEComplexUnit *> centers;
    EETechTree *tree = mPlayer->mTechTree;
    U2DPoint<S32> start = mBuild->mStart;

    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(kCitizen));

        if (mTownCenter != NULL && mTownCenter->mHitPoints <= 0)
            FUN_0046e012();
        if (mTownCenter == NULL && !mUnits->FUN_0048e9d8(kCitizen) && !mUnits->FUN_0048e9d8(kFemaleCitizen)) {
            for (U32 i = 0; i < mPlayer->FUN_0046bf56() && mTownCenter == NULL; i++) {
                EEComplexUnit *building = mPlayer->FUN_0043142d(i)->mDropOff;

                if (building != NULL && building->GetClass()->mIndex == kTownCenter)
                    centers.push_back(building);
            }
            if (centers.size() > 0) {
                EEComplexUnit *building = centers[gPhysicsThread->FUN_004605b6(centers)];

                if (building != NULL) {
                    U32 room = building->GetClass()->mField_338 - building->mUnknown284;
                    if (mUnits->FUN_0048f819() >= (U32)URound(room * 2.5f) || mPlayer->FUN_00557115(technology, kTownCenter, room)) {
                        mTownCenter = building;
                        building->Reference();
                        FUN_0046ca7e(mTownCenter);
                    }
                }
            }
        }
    }
}
