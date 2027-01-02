#define U2DPOINT_INLINE     // its constructor is inline here
#include "EECPBuildManager.h"

#include "../aoc/SpacePlaces.h"
#include "../common/Edition.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UShutdown.h"
#include "../lle/UString.h"
#include "EECPResourceCenter.h"
#include "EEAEManager.h"
#include "EEAIChokePoint.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EECPCivilizationManager.h"
#include "EECPResourceManager.h"
#include "EECPUnitManager.h"
#include "EECPWallManager.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUCBuilding.h"
#include "EEUCGate.h"
#include "EEUGBuildRepair.h"
#include "EEUGLocation.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "TileTests.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"

#include <algorithm>

// never used
const UString EECPBuildManager::DAT_008cf620("EECPBuildManager-Data");

const U32 kSetSettlements = 0x2b;       // sets of units, for FUN_006363cd
const U32 kSetTownCenters = 0x23;
const U32 kSetCapitols = 0x29;
const U32 kSetDocks = 0x24;
const U32 kSetNavalYards = 0x41;
const S32 kRunway = 240;                 // (our name) a piece of an airport's runway: EEComplexUnit::mUnknown1d0 of it
const S32 kArmedTime = 60000;           // (our name) the most of EEComplexUnit::mUnknown2ac, till it looks for enemies again

// The kinds of area effect that these buildings have (our names)
enum { kEffectHospital = 1, kEffectTemple = 3, kEffectUniversity = 4 };

// These two were compiled without optimisation.
#pragma optimize("", off)

typedef std::pair<EEAIContinent *, EETown *> TownContinent;     // (our name)

// (our name) the towns' continents nearest to a tile first
struct TownContinentSorter {
    TownContinentSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(const TownContinent &a, const TownContinent &b)     // ee:00465008
    {
        S32 distance;
        S32 thatDistance;
        bool result;
        U2DPoint<S32> first = a.first->mHull.GetCenter();
        U2DPoint<S32> second = b.first->mHull.GetCenter();

        distance = mFrom.DistanceToSquared(first);
        thatDistance = mFrom.DistanceToSquared(second);
        result = distance < thatDistance;
        return result;
    }

    U2DPoint<S32> mFrom;
};

// (our name) the choke points nearest to a tile first
struct ChokePointSorter {
    ChokePointSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(EEAIArea *a, EEAIArea *b)       // ee:00465082
    {
        S32 distance;
        S32 thatDistance;
        bool result;
        U2DPoint<S32> center = a->mHull.GetCenter();
        U2DPoint<S32> otherCenter = b->mHull.GetCenter();

        distance = mFrom.DistanceToSquared(center);
        thatDistance = mFrom.DistanceToSquared(otherCenter);
        result = distance < thatDistance;
        return result;
    }

    U2DPoint<S32> mFrom;
};

// (our name) the gates nearest to a tile first
struct NearestGateSorter {
    NearestGateSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(EEUnit *a, EEUnit *b);

    U2DPoint<S32> mFrom;
};

// The linker kept one copy of this and UnitSorter's (ee:0042f51a)
bool NearestGateSorter::operator()(EEUnit *a, EEUnit *b)
{
    U2DPoint<S32> first(a->mTileX, a->mTileY);
    S32 distance = mFrom.DistanceToSquared(first);
    U2DPoint<S32> second(b->mTileX, b->mTileY);
    S32 thatDistance = mFrom.DistanceToSquared(second);

    return distance < thatDistance;
}

#pragma optimize("", on)

// (our name) buildings that one antiaircraft gun could protect
typedef std::pair<U2DRectangle<S32>, U32> BuildingCluster;

// (our name) most buildings first
struct ClusterSorter {
    bool operator()(const BuildingCluster &a, const BuildingCluster &b) const { return a.second > b.second; }
};

// (our name) the first that a unit is in
struct IsClusterOf {
    IsClusterOf(EEUnit *unit) : mUnit(unit) {}
    bool operator()(const BuildingCluster &cluster) const
    {
        return cluster.first.FUN_0040ddc6(mUnit->GetTilePoint());
    }

    EEUnit *mUnit;
};

// (our name) the areas where an effect of the player's reaches the fewest resources first
struct LeastServedSorter {
    LeastServedSorter(S32 effect, U32 player) : mEffect(effect), mPlayer(player) {}
    bool operator()(EECPResourceCenter *a, EECPResourceCenter *b) const         // ee:0046aa9f
    {
        std::vector<EEUnit *> resources;
        U32 i;
        U32 count;
        U32 served = 0;
        U32 otherServed = 0;

        resources = a->mResources;
        count = resources.size();
        for (i = 0; i < count; i++) {
            S32 x = resources[i]->GetTileX();
            S32 y = resources[i]->GetTileY();

            if (DAT_00917548.FUN_00663ca0(mEffect, x, y, mPlayer))
                served++;
        }
        resources.clear();
        resources = b->mResources;
        count = resources.size();
        for (i = 0; i < count; i++) {
            S32 x = resources[i]->GetTileX();
            S32 y = resources[i]->GetTileY();

            if (DAT_00917548.FUN_00663ca0(mEffect, x, y, mPlayer))
                otherServed++;
        }
        return served < otherServed;
    }

    S32 mEffect;
    U32 mPlayer;
};

// (our name) the tiles on a continent
struct IsOnContinent {
    IsOnContinent(U16 continent) : mContinent(continent) {}
    bool operator()(const U2DPoint<S32> &tile) const
    {
        return DAT_00917bc8.FUN_00425f9f(tile, 2) == mContinent;
    }

    U16 mContinent;
};

// (our name) the citizens who are building or repairing a unit now
struct IsWorkingOn {
    IsWorkingOn(EEUnit *target) : mTarget(target) {}
    bool operator()(EEComplexUnit *unit) const      // ee:004692b1
    {
        EEUGBuildRepair *goal = dynamic_cast<EEUGBuildRepair *>(unit->GetUnknown1ec());

        return goal != NULL && goal->mTargetUnit == mTarget;
    }

    EEUnit *mTarget;
};

// (our name) those who are to build it later
struct IsToBuild {
    IsToBuild(EEUnit *target) : mTarget(target) {}
    bool operator()(EEComplexUnit *unit) const      // ee:00469312
    {
        bool result = false;

        for (U32 i = 0; i < unit->mCitizenBuildQueue.size() && !result; i++)
            result = unit->mCitizenBuildQueue[i] == mTarget;
        return result;
    }

    EEUnit *mTarget;
};

EECPBuildManager::EECPBuildManager(EECPCivilizationManager *civilization) : mCivilization(civilization)
{
    mPlayer = civilization->mPlayer;
    mStart.SetXY(kOffTheMap, kOffTheMap);
    mNextArea = 0;
    mUnfinishedTime = 0;
    mBuildTime = 0;
    mHasCoast = false;
}

bool EECPBuildManager::FUN_00465185(S32 x, S32 y)
{
    std::vector<EEUnit *> guns;
    S32 unitClass = mPlayer->mCivilization->FUN_0046d1dd();
    KEPT squared = mPlayer->GetUpgrade(unitClass)->GetRange() * mPlayer->GetUpgrade(unitClass)->GetRange();

    FUN_006363cd(unitClass, mPlayer->mPlayerNumber, guns);
    KEPT distance = squared;
    std::vector<EEUnit *>::iterator found = std::find_if(guns.begin(), guns.end(), IsWithinDistance(x, y, distance));

    return found != guns.end();
}

bool EECPBuildManager::FUN_0046528a(S32 x, S32 y, PASSED distance)
{
    std::vector<EEUnit *> settlements;
    std::vector<EEUnit *> townCenters;
    std::vector<EEUnit *> capitols;
    std::vector<EEUnit *> buildings;

    FUN_006363cd(kSetSettlements, mPlayer->mPlayerNumber, settlements);
    FUN_006363cd(kSetTownCenters, mPlayer->mPlayerNumber, townCenters);
    FUN_006363cd(kSetCapitols, mPlayer->mPlayerNumber, capitols);
    buildings.insert(buildings.end(), settlements.begin(), settlements.end());
    buildings.insert(buildings.end(), townCenters.begin(), townCenters.end());
    buildings.insert(buildings.end(), capitols.begin(), capitols.end());
    distance *= distance;
    std::vector<EEUnit *>::iterator found =
        std::find_if(buildings.begin(), buildings.end(), IsWithinDistance(x, y, distance));

    return found != buildings.end();
}

bool EECPBuildManager::FUN_00465468(S32 x, S32 y, PASSED distance)
{
    std::vector<EEUnit *> gates;
    U32 number = mPlayer->mPlayerNumber;

    FUN_006363cd(mCivilization->FUN_0046d23b(), number, gates);
    distance *= distance;
    std::vector<EEUnit *>::iterator found = std::find_if(gates.begin(), gates.end(), IsWithinDistance(x, y, distance));

    return found != gates.end();
}

bool EECPBuildManager::FUN_00465508(S32 x, S32 y, float distance)
{
    std::vector<EEUnit *> towers;
    S32 unitClass = mCivilization->FUN_0046d2b1();

    FUN_006363cd(unitClass, mPlayer->mPlayerNumber, towers);
    std::vector<EEUnit *>::iterator found = std::find_if(towers.begin(), towers.end(), IsWithinDistance(x, y, distance));

    return found != towers.end();
}

bool EECPBuildManager::FUN_004655a4(S32 x, S32 y, float distance)
{
    std::vector<EEUnit *> walls;
    S32 unitClass = mCivilization->FUN_0046d3c7();

    FUN_006363cd(unitClass, mPlayer->mPlayerNumber, walls);
    std::vector<EEUnit *>::iterator found = std::find_if(walls.begin(), walls.end(), IsWithinDistance(x, y, distance));

    return found != walls.end();
}

bool EECPBuildManager::FUN_00465640(U32 unitClass)
{
    bool result = false;

    for (U32 epoch = 0; epoch < kEpochCount && !result; epoch++) {
        if (mToBuild[epoch].size() > 0)
            for (std::deque<QueuedBuilding>::iterator i = mToBuild[epoch].begin(); i != mToBuild[epoch].end() && !result;
                 ++i)
                result = (*i).first == unitClass;
    }
    return result;
}

void EECPBuildManager::FUN_0046569c(EEComplexUnit *builder)
{
    EEUGBuildRepair *goal = dynamic_cast<EEUGBuildRepair *>(builder->GetUnknown1ec());

    if (!UShutdownInProgress() && goal != NULL) {
        EEUnit *target = goal->mTargetUnit;
        EEComplexUnit *building = dynamic_cast<EEComplexUnit *>(target);

        if (building != NULL && building->FUN_005f3487()) {
            U32 index = building->mClass->mIndex;
            EEComplexUnit *citizen = mCivilization->mUnits->FUN_0048f41c(building->GetTilePoint(), index);

            if (citizen != NULL) {
                goal = new EEUGBuildRepair(citizen->GetPlayer(), building, false);
                if (citizen->mUnknown1ec != NULL && citizen->mUnknown1ec->mKind == kGoalGather
                    && building->mClass->mIndex != kFarm) {
                    citizen->FUN_005f05bd(goal, true, 0);
                } else {
                    citizen->FUN_005e9664(0);
                    citizen->FUN_005f05bd(goal, false, 0);
                }
                citizen->EnterState(kStateMoveToRepairSite);
            } else {
                S32 epoch = TechEpoch(EEUnitClass::GetTechOf(goal->mTargetType));

                mToBuild[epoch].push_front(
                    QueuedBuilding(goal->mTargetType, building->GetTilePoint()));
            }
        }
    }
}

bool EECPBuildManager::FUN_0046580a(QueuedBuilding building)
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEUnit *> unused1;
    std::vector<EEUnit *> unused2;
    U2DPoint<S32> place;
    std::vector<EEUnit *> unused3;
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[building.first];
    EECPUnitManager *units = mCivilization->mUnits;
    U32 index = building.first;
    S32 epoch = TechEpoch(EEUnitClass::GetTechOf(index));
    bool result = false;

    place = building.second;
    bool isPlaced = place.GetX() != 0 && place.GetY() != 0;

    if (unitClass != NULL && unitClass->mIsInSet9 && !unitClass->mUnknown61e) {
        if (isPlaced)
            mCivilization->mWalls->FUN_00497c3f(building.second, building.second, building.first, false);
        result = true;
    } else {
        mCivilization->mUnits->FUN_0048f3a6(citizens);
        if (citizens.size() > 0) {
            if (isPlaced || FUN_00467b1e(index, place)) {
                EECPUnitManager *manager = mCivilization->mUnits;
                EEComplexUnit *citizen = manager->FUN_0048f41c(place, index);

                if (citizen != NULL) {
                    EEUnit *target;

#ifdef PORT
                    if (index == kFarm || index == kRoboticFarm) {
#else
                    if (index == kFarm) {
#endif
                        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(place);

                        target = NULL;
                        for (RTSTUnitList *i = tile->mFirstUnit; i != NULL; i = i->mNext)
#ifdef PORT
                            if (i->mUnit != NULL && ((EEUnit *)i->mUnit)->mClass->mIndex == index)
#else
                            if (i->mUnit != NULL && ((EEUnit *)i->mUnit)->mClass->mIndex == kFarm)
#endif
                                target = (EEUnit *)i->mUnit;
                        if (target == NULL) {
                            building.second.SetXY(0, 0);
                            mToBuild[epoch].push_front(building);
                        }
                    } else {
                        target = FUN_0062ef8a(mPlayer, index, place.GetX(), place.GetY());
                    }
#ifdef PORT
                    // the farm is queued again
                    if ((index == kFarm || index == kRoboticFarm) && target == NULL)
                        return true;
#endif
                    EEUGBuildRepair *goal = new EEUGBuildRepair(citizen->GetPlayer(), target, false);

                    citizen->FUN_005e9664(0);
                    citizen->FUN_005f05bd(goal, false, 0);
                    citizen->EnterState(kStateMoveToRepairSite);
                    result = true;
                }
            }
            if (!result)
                result = index == kTemple || index == kUniversity || index == kHospital || index == kHouse || index == kFarm
                         || index == kGranary || (index == kDock && units->FUN_0048f885(index) > 0)
                         || (index == kNavalYard && units->FUN_0048f885(index) > 0);
#ifdef PORT
            if (!result && IsConquest())
                result = index == kRoboticFarm || index == kPriestTower
                         || ((index == kDock || index == kNavalYard) && EEWorld::DAT_00918300.GetMap()->GetIsWithoutSea())
                         || ((index == kAirport || index == kSpaceDock) && units->FUN_0048f885(index) > 0);
#endif
        }
    }
    return result;
}

void EECPBuildManager::FUN_00465a8e()
{
    std::vector<EEUnit *> buildings;
    std::vector<EEComplexUnit *> citizens;
    EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;
    EECPUnitManager *units = mCivilization->mUnits;

    for (; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->Slot54()
            && (unit->mComplexUnit->FUN_005f3487() || (unit->mComplexUnit->FUN_005edc82() && !unit->mComplexUnit->mUnknown340)))
            buildings.push_back(unit);
    mCivilization->mUnits->FUN_0048f725(citizens);
    for (std::vector<EEUnit *>::iterator i = buildings.begin(); i != buildings.end(); ++i) {
        std::vector<EEComplexUnit *>::iterator found = std::find_if(citizens.begin(), citizens.end(), IsWorkingOn(*i));

        if (found == citizens.end()) {
            found = std::find_if(citizens.begin(), citizens.end(), IsToBuild(*i));
            if (found != citizens.end()) {
                if (dynamic_cast<EEUGBuildRepair *>((*found)->GetUnknown1ec()) == NULL) {
                    (*found)->FUN_005e9664(0);
                    (*found)->FUN_005efcf0(kStateIdle);
                    (*found)->GetClass()->FUN_0061ad41(*found);
                }
            } else {
                EEComplexUnit *citizen = units->FUN_0048f43f(*i, (*i)->mClass->mIndex);

                if (citizen != NULL) {
                    EEUGBuildRepair *goal = new EEUGBuildRepair(mPlayer, *i, false);

                    citizen->FUN_005e9664(0);
                    citizen->FUN_005f05bd(goal, false, 0);
                    citizen->EnterState(goal->FUN_004c2099());
                }
            }
        }
    }
}

void EECPBuildManager::FUN_00465c9f()
{
    EEComplexUnit *builder = mCivilization->mUnits->FUN_0048f09f();

    SPEND(20, mCoast.size());
    while (builder != NULL) {
        EEUGBuildRepair *goal = dynamic_cast<EEUGBuildRepair *>(builder->GetUnknown1ec());

        S32 epoch = TechEpoch(EEUnitClass::GetTechOf(goal->mTargetType));

        mToBuild[epoch].push_front(
            QueuedBuilding(goal->mTargetType, goal->mTargetUnit->GetTilePoint()));
        goal->mTargetUnit->FUN_00616c31(false, false, false);
        for (U32 resource = 2; resource < 7; resource++) {
            S32 cost = mPlayer->FUN_004a0229(goal->mTargetTechTreeNode->FUN_005be8b4(resource, 32, 1.0f));

            mPlayer->FUN_0042f783(resource, cost);
        }
        if (mStart.GetX() != kOffTheMap && mStart.GetY() != kOffTheMap) {
            builder->FUN_005e9664(0);
            builder->FUN_005f05bd(new EEUGLocation((KEPT)mStart.GetX(), (KEPT)mStart.GetY(), 0.0f, false, true, false, 0.0f, false, 0),
                                  false, 0);
            builder->FUN_005efcf0(kStatePrepareToMove);
        } else {
            builder->FUN_005efcf0(kStateIdle);
        }
        builder->GetClass()->FUN_0061ad41(builder);
        builder = mCivilization->mUnits->FUN_0048f09f();
    }
}

void EECPBuildManager::FUN_00465e4f()
{
    std::vector<U2DPoint<S32> > coast;
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U2DPoint<S32> start;

    mCivilization->mBuild->GetStart(start);
    if (map != NULL && start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        U16 sea = DAT_00917bc8.FUN_00425db0(2);
        EEAIContinent *water = DAT_00917bc8.GetContinent(sea);
        EEAIContinent *land = DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY());
#ifdef PORT
        // every planet can have a sea of its own, and the largest be another's (docs/RANDOMMAP.md)
        if (map->GetIsPlanets() && land != NULL && !DAT_00917bc8.IsConnected(sea, land->GetNumber())) {
            for (U32 i = 1; i < DAT_00917bc8.FUN_00586bc9(); i++) {
                EEAIContinent *other = DAT_00917bc8.GetContinent((U16)i);
                if (other != NULL && other->mKind == kContinentWater && DAT_00917bc8.IsConnected((U16)i, land->GetNumber())
                    && (!DAT_00917bc8.IsConnected(sea, land->GetNumber()) || other->mTiles.Size() > water->mTiles.Size())) {
                    sea = (U16)i;
                    water = other;
                }
            }
        }
#endif

        if (land != NULL) {
            if (DAT_00917bc8.IsConnected(sea, land->GetNumber())) {
                water->FUN_004218cb(land->GetNumber(), mCoast);
                coast = mCoast;
                std::vector<U2DPoint<S32> >::iterator i = coast.begin();

                for (; i != coast.end(); ++i) {
                    FUN_00633338((*i).GetX(), (*i).GetY(), 1, tiles);
                    mCoast.insert(mCoast.end(), tiles.begin(), tiles.end());
                }
                std::sort(mCoast.begin(), mCoast.end());
                mCoast.erase(std::unique(mCoast.begin(), mCoast.end()), mCoast.end());
                for (i = mCoast.begin(); i != mCoast.end();) {
                    RTSTile *tile = map->FUN_0040dd00(*i);

                    if (tile != NULL && tile->GetIsFlat())
                        ++i;
                    else
                        i = mCoast.erase(i);
                }
                std::sort(mCoast.begin(), mCoast.end(), TileSorter(start));
            }
            mHasCoast = true;
        }
    }
}

bool EECPBuildManager::FUN_004660b9(S32 x, S32 y)
{
    std::vector<EEComplexUnit *> units;
    EEInfluenceTable *influence = EEWorld::DAT_00918300.mInfluence;
    U2DRectangle<S32> area;
    S32 count = 0;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 number = mPlayer->mPlayerNumber;

    if (influence != NULL) {
        if (map != NULL && map->GetIsApart() && (U32)map->mPlayableHeight <= 42) {
            area.SetLeft(x - 1);
            area.SetRight(x + 1);
            area.SetTop(y - 1);
            area.SetBottom(y + 1);
        } else {
            S32 size = influence->mTilesPerRegion;

            area.SetLeft(x - size);
            area.SetRight(x + size);
            area.SetTop(y - size);
            area.SetBottom(y + size);
        }
        count = influence->FUN_004a0651(number, influence->FUN_00411b87(area), true);
        if (count > 0) {
            EEWorld::DAT_00918300.GetMap()->mUnitRegions->FUN_00469440(area, units, UnitIDLess());
            std::vector<EEComplexUnit *>::iterator i = units.begin();

            for (; i != units.end();) {
#ifdef PORT
                if ((*i)->mPlayer == mPlayer || !mPlayer->Knows(*i))
#else
                if ((*i)->mPlayer == mPlayer)
#endif
                    i = units.erase(i);
                else
                    ++i;
            }
            for (i = units.begin(); i != units.end();) {
                if ((*i)->mUpgrade->mAttack != 0.0f && (*i)->mUnknown2ac <= kArmedTime)
                    ++i;
                else
                    i = units.erase(i);
            }
            count = units.size();
        }
    }
    return count > 0;
}

bool EECPBuildManager::FUN_00466235(U2DPoint<S32> &place)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> start = mCivilization->mBuild->GetStart();
    EEUCBuilding *airport = (EEUCBuilding *)EEUnitClass::DAT_009418a0[kAirport];
    bool result = false;

    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        S32 size = airport->mField_194;
        S32 runwaySize = EEUnitClass::DAT_009418a0[kRunway]->mField_194;

        for (S32 pieces = 4; pieces >= 3 && !result; pieces--) {
            S32 back = -2 - size;
            S32 length = size + runwaySize * pieces + 2;

            for (S32 distance = 5; distance < 100 && !result; distance++) {
                FUN_00633338(start.GetX(), start.GetY(), distance, tiles);
                for (std::vector<U2DPoint<S32> >::iterator i = tiles.begin(); i != tiles.end() && !result; ++i) {
                    S32 x = (*i).GetX();
                    S32 y = (*i).GetY();

                    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(*i) != NULL) {
                        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY());

#ifdef PORT
                        if (continent == DAT_00917bc8.FUN_0042c4c2(*i)
                            || (IsConquest() && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY()),
                                                                       DAT_00917bc8.FUN_00412f4c((*i).GetX(), (*i).GetY()), mPlayer))) {
#else
                        if (continent == DAT_00917bc8.FUN_0042c4c2(*i)) {
#endif
                            // the runway goes to that side
                            switch (airport->FUN_00600e64(x, y)) {
                            case 0:
                                result = FUN_0062e940(mPlayer, kAirport, x - 1, y - 1, size + 2, length, false);
                                break;
                            case 1:
                                result = FUN_0062e940(mPlayer, kAirport, x - 1, y - back - length - 1, size + 2, length,
                                                      false);
                                break;
                            case 2:
                                result = FUN_0062e940(mPlayer, kAirport, x - 1, y - 1, length, size + 2, false);
                                break;
                            case 3:
                                result = FUN_0062e940(mPlayer, kAirport, x - back - length - 1, y - 1, length, size + 2,
                                                      false);
                                break;
                            }
                            if (result) {
                                result = !FUN_004660b9(x, y);
                                if (result)
                                    place = *i;
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_0046643b(EEUnit *unit, U2DPoint<S32> &place)
{
    return FUN_0046646b(unit->GetTilePoint(), unit->GetClass()->GetField_194(), place);
}

bool EECPBuildManager::FUN_0046646b(const U2DPoint<S32> &tile, S32 size, U2DPoint<S32> &place)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > unused;
    U16 area = DAT_00917bc8.FUN_00425f9f(tile, 2);
    U32 index = mCivilization->FUN_0046d1dd();
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[index];
    bool result = false;
    S32 range = URound(mPlayer->GetUpgrade(index)->GetRange());
    S32 gunSize = unitClass->mField_194 + 1;
    S32 x = tile.GetX();
    S32 y = tile.GetY();
    S32 width = size;

    for (S32 i = 0; i < range && !result; i++) {
        FUN_00630de5(true, x, y, width, tiles, false);
        x--;
        y--;
        width += 2;
        for (std::vector<U2DPoint<S32> >::iterator j = tiles.begin(); j != tiles.end() && !result; ++j) {
#ifdef PORT
            result = FUN_004686e0(area, index, *j, gunSize, false, true, &tile);
#else
            result = FUN_004686e0(area, index, *j, gunSize, false, true);
#endif
            if (result)
                place = *j;
        }
    }
    return result;
}

bool EECPBuildManager::FUN_004665a0(U2DPoint<S32> &place)
{
    std::vector<BuildingCluster> clusters;
    U2DRectangle<S32> area;
    std::vector<EEUnit *> units;
    U2DPoint<S32> tile;
    EETechTree *techTree = mPlayer->mTechTree;
    U32 index = mCivilization->FUN_0046d1dd();
    bool result = false;

    FUN_006363cd(kSetCapitols, mPlayer->mPlayerNumber, units);
    std::vector<EEUnit *>::iterator i = units.begin();

    for (; i != units.end() && !result; ++i) {
        result = !FUN_00465185((*i)->GetTileX(), (*i)->GetTileY());
        if (result)
            result = FUN_0046643b(*i, place);
    }
    if (!result) {
        units.clear();
        for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            EETechTreeNode *technology = techTree->FUN_004019a1(unit->mClass->mTech);

            if (technology != NULL && technology->mData->mKind == kTechWonder)
                units.push_back(unit);
        }
        for (i = units.begin(); i != units.end() && !result; ++i) {
            result = !FUN_00465185((*i)->GetTileX(), (*i)->GetTileY());
            if (result)
                result = FUN_0046643b(*i, place);
        }
        if (!result) {
            float half = mPlayer->GetUpgrade(index)->GetRange() * 0.5f;
            S32 reach = URound(half);

            for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                if (unit->mClass->Slot54() && unit->mClass->mIndex != kAntiAirGun && unit->mClass->mIndex != kAntiAirMissile
                    && !unit->mClass->mIsInSet9) {
                    std::vector<BuildingCluster>::iterator found =
                        std::find_if(clusters.begin(), clusters.end(), IsClusterOf(unit));

                    if (found != clusters.end()) {
                        (*found).second++;
                    } else {
                        area.SetLeft(unit->GetTileX());
                        area.SetBottom(unit->GetTileY());
                        area.SetRight(unit->GetTileX());
                        area.SetTop(unit->GetTileY());
                        area.FUN_0041da0d(reach, true);
                        clusters.push_back(std::make_pair(area, 1));
                    }
                }
            }
            std::sort(clusters.begin(), clusters.end(), ClusterSorter());
            for (std::vector<BuildingCluster>::iterator j = clusters.begin(); j != clusters.end() && !result; ++j) {
                area = (*j).first;
                tile.SetXY(area.GetLeft() + reach, area.GetTop() + reach);
                result = !FUN_00465185(tile.GetX(), tile.GetY());
                if (result)
                    result = FUN_0046646b(tile, 1, place);
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_004668cf(U32 unitClass, U2DPoint<S32> &place)
{
    std::vector<EECPResourceCenter *> areas;
    U2DPoint<S32> tile;
    S32 effect = 0;
    bool result = false;
    EECPResourceCenter *area;
    U32 i;
    U32 count;

    if (unitClass == kSettlement) {
        for (i = 0; i < mPlayer->FUN_0046bf56(); i++) {
            area = mPlayer->FUN_0043142d(i);
#ifdef PORT
            if (area != NULL && !area->mResources.empty() && !mPlayer->Knows(area->mResources[0]))
                continue;
#endif
            if (area != NULL && area->mDropOff == NULL)
                areas.push_back(area);
        }
        for (i = 0, count = areas.size(); i < count && !result; i++) {
            area = areas[i];
            result = area->FUN_004874f6(kSettlement, tile);
            if (result)
                place = tile;
        }
    } else {
        switch (unitClass) {
        case kTemple:
            effect = kEffectTemple;
            break;
        case kUniversity:
            effect = kEffectUniversity;
            break;
        case kHospital:
            effect = kEffectHospital;
            break;
        }
        for (i = 0; i < mPlayer->FUN_0046bf56(); i++) {
            area = mPlayer->FUN_0043142d(i);
            if (area != NULL && area->mDropOff != NULL)
                areas.push_back(area);
        }
        count = areas.size();
        if (count > 0) {
            std::sort(areas.begin(), areas.end(), LeastServedSorter(effect, mPlayer->mPlayerNumber));
            for (i = 0; i < count && !result; i++) {
                area = areas[i];
                result = area->FUN_004874f6(unitClass, tile);
                if (result)
                    place = tile;
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_00466abe(U2DPoint<S32> &place)
{
    std::vector<U2DPoint<S32> > tiles;
    bool result = false;
    U2DPoint<S32> center;
    U2DPoint<S32> tile;
    S32 least = mPlayer->mDropOffDistance;
    S32 size = EEUnitClass::DAT_009418a0[kGranary]->mField_194;

    for (U32 i = 0; i < mPlayer->FUN_0046bf56() && !result; i++) {
        EECPResourceCenter *there = mPlayer->FUN_0043142d(i);

        there->FUN_0048844c(center);
        U16 area = DAT_00917bc8.FUN_00425f9f(center, 2);

        for (S32 distance = least + 1; distance < least + 30 && !result; distance++) {
            FUN_00633338(center.GetX(), center.GetY(), distance, tiles);
            for (std::vector<U2DPoint<S32> >::iterator j = tiles.begin(); j != tiles.end() && !result; ++j) {
                // with a farm on each side
#ifdef PORT
                result = FUN_004686e0(area, kFarm, *j, size * 3, false, true, &center);
#else
                result = FUN_004686e0(area, kFarm, *j, size * 3, false, true);
#endif
                if (result) {
                    tile.SetXY((*j).GetX(), (*j).GetY());
                    tile.SetXY(tile.GetX() + size, tile.GetY() + size);
#ifdef PORT
                    result = FUN_004686e0(area, kGranary, tile, size, false, true, &center);
#else
                    result = FUN_004686e0(area, kGranary, tile, size, false, true);
#endif
                    if (result)
                        place = tile;
                }
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_00466c20(U32 unitClass, U2DPoint<S32> &place)
{
    U32 index = mNextArea;
    U32 count = mPlayer->FUN_0046bf56();
    bool result = false;

    for (U32 i = 0; i < count; i++) {
        EECPResourceCenter *area = mPlayer->FUN_0043142d(index);

        result = area != NULL && area->mIsOwn && area->FUN_004874f6(unitClass, place);
        index++;
        if (index == count)
            index = 0;
        if (result) {
            mNextArea = index;
            break;
        }
    }
    return result;
}

bool EECPBuildManager::FUN_00466c95(U32 unitClass, S32 size, U2DPoint<S32> &place)
{
    std::vector<EEUnit *> docks;
    std::vector<EEUnit *> yards;
    std::vector<EEUnit *> buildings;
    U16 area = DAT_00917bc8.FUN_00425f9f(mStart, 2);
    bool result = false;
    EECPUnitManager *units = mCivilization->mUnits;
    U32 number = mPlayer->mPlayerNumber;

    if (mCoast.size() > 0) {
        FUN_006363cd(kSetDocks, number, docks);
        FUN_006363cd(kSetNavalYards, number, yards);
        buildings.insert(buildings.end(), docks.begin(), docks.end());
        buildings.insert(buildings.end(), yards.begin(), yards.end());
        for (U32 i = 0, count = mCoast.size(); i < count && !result; i++) {
            std::vector<EEUnit *>::iterator found =
                std::find_if(buildings.begin(), buildings.end(), IsWithinDistance(mCoast[i], 75.0f));

            if (found == buildings.end()) {
#ifdef PORT
                result = FUN_004686e0(area, unitClass, mCoast[i], size, false, true, &mStart);
#else
                result = FUN_004686e0(area, unitClass, mCoast[i], size, false, true);
#endif
                if (result && units->FUN_0048f41c(mCoast[i], unitClass) != NULL)
                    place = mCoast[i];
#ifdef PORT
                else
                    result = false;
#endif
            }
        }
    }
    return result;
}

// Where a tower goes: on islands to the shore near the towns, then into the
// areas with resources, then beside the gates, and last anywhere in the choke
// points of the continent near the towns that have none yet
bool EECPBuildManager::FUN_00466ed4(U32 unitClass, S32 size, U2DPoint<S32> &place)
{
    std::vector<EEUnit *> gates;
    std::vector<EEAIChokePoint *> chokePoints;
    std::vector<EEComplexUnit *> units;
    std::vector<TownContinent> towns;
    U2DPoint<S32> tile;
    std::vector<U2DPoint<S32> > shore;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > unused;
    U2DRectangle<S32> rectangle;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClass *tower = EEUnitClass::DAT_009418a0[unitClass];
    U32 gate = mCivilization->FUN_0046d23b();
    U32 number = mPlayer->mPlayerNumber;
    bool result = false;
    U32 i;
    U32 j;
    U32 count;
    U32 tileCount;
    EETown *town;

    if (mStart.GetX() != kOffTheMap && mStart.GetY() != kOffTheMap) {
        float range = (mPlayer->GetUpgrade(unitClass)->GetRange() * 1.5f) * (mPlayer->GetUpgrade(unitClass)->GetRange() * 1.5f);

        if (map != NULL && map->GetIsIslands()) {
            for (i = 0; i < mPlayer->FUN_0040dcce(); i++) {
                town = mPlayer->GetTown(i);

                if (town != NULL && town->mArea != 0) {
                    EEAIContinent *continent = DAT_00917bc8.GetContinent(town->mArea);

                    towns.push_back(std::make_pair(continent, town));
                }
            }
            std::sort(towns.begin(), towns.end(), TownContinentSorter(mStart));
            for (std::vector<TownContinent>::iterator k = towns.begin(); k != towns.end() && !result; ++k) {
                shore = (*k).first->mShore;
                town = (*k).second;

                tile = town->mHull.GetCenter();
                std::sort(shore.begin(), shore.end(), TileSorter(tile));
                for (i = 0, count = shore.size(); i < count && !result; i++) {
                    tile = shore[i];
#ifdef PORT
                    if (!(unitClass == kPriestTower ? IsOneNear(unitClass, tile.GetX(), tile.GetY(), range)
                                                    : FUN_00465508(tile.GetX(), tile.GetY(), range)))
#else
                    if (!FUN_00465508(tile.GetX(), tile.GetY(), range))
#endif
                        for (U32 distance = 1; distance <= 2 && !result; distance++) {
                            FUN_00633338(tile.GetX(), tile.GetY(), distance, tiles);
                            for (j = 0, tileCount = tiles.size(); j < tileCount && !result; j++) {
                                RTSTile *there = map->FUN_004039ac(tiles[j]);

                                result = tower != NULL && there != NULL && tower->mCanEnter[there->mTerrainType]
                                         && FUN_0062e940(mPlayer, unitClass, tiles[j].GetX(), tiles[j].GetY(), size, size,
                                                         false);
                                if (result)
                                    place = tiles[j];
                            }
                        }
                }
            }
        }
        if (!result) {
            for (i = 0; i < mPlayer->GetAreaCount() && !result; i++) {
                EECPResourceCenter *area = mPlayer->FUN_0043142d(i);

                if (area != NULL) {
                    result = area->FUN_004874f6(unitClass, tile);
                    if (result)
                        place = tile;
                }
            }
        }
        if (!result) {
            EEUCGate *gateClass = dynamic_cast<EEUCGate *>(EEUnitClass::DAT_009418a0[gate]);

            FUN_006363cd(gate, number, gates);
            // only the first part of a gate
            std::vector<EEUnit *>::iterator k = gates.begin();

            for (; k != gates.end();) {
                EEComplexUnit *part = (*k)->mComplexUnit;

                bool isFirst = part->mUnknown1cc == NULL && part->mUnknown1d0 != NULL;

                if (!isFirst)
                    k = gates.erase(k);
                else
                    ++k;
            }
            std::sort(gates.begin(), gates.end(), NearestGateSorter(mStart));
            for (k = gates.begin(); k != gates.end() && !result; ++k) {
#ifdef PORT
                if (!(unitClass == kPriestTower ? IsOneNear(unitClass, (*k)->GetTileX(), (*k)->GetTileY(), range)
                                                : FUN_00465508((*k)->GetTileX(), (*k)->GetTileY(), range))) {
#else
                if (!FUN_00465508((*k)->GetTileX(), (*k)->GetTileY(), range)) {
#endif
                    FUN_006355cc((*k)->GetTileX(), (*k)->GetTileY(), 5, true, tiles);
                    std::vector<U2DPoint<S32> >::iterator at = tiles.begin();

                    for (; at != tiles.end();) {
                        if (FUN_00465468((*at).GetX(), (*at).GetY(), 2.0f) || FUN_004655a4((*at).GetX(), (*at).GetY(), 2.0f)
#ifdef PORT
                            || (unitClass == kPriestTower ? IsOneNear(unitClass, (*at).GetX(), (*at).GetY(), range)
                                                          : FUN_00465508((*at).GetX(), (*at).GetY(), range)))
#else
                            || FUN_00465508((*at).GetX(), (*at).GetY(), range))
#endif
                            at = tiles.erase(at);
                        else
                            ++at;
                    }
                    std::vector<U2DPoint<S32> >::iterator first = tiles.begin();
                    std::vector<U2DPoint<S32> >::iterator last = tiles.end();

                    FUN_0042f21c(first, last);
                    for (at = tiles.begin(); at != tiles.end() && !result; ++at) {
                        result = FUN_0062e940(mPlayer, unitClass, (*at).GetX(), (*at).GetY(), size, size, false);
                        if (result)
                            place = *at;
                    }
                }
            }
        }
        if (!result) {
            DAT_00917bc8.FUN_00425834(chokePoints, DAT_00917bc8.FUN_0041c537(mStart.GetX(), mStart.GetY())->GetNumber(), true);
            if (chokePoints.size() > 0) {
                std::sort(chokePoints.begin(), chokePoints.end(), ChokePointSorter(mStart));
                for (i = 0, count = chokePoints.size(); i < count && !result; i++) {
                    bool isNear;

                    for (j = 0, isNear = false; j < mPlayer->FUN_0040dcce() && !isNear; j++) {
                        town = mPlayer->GetTown(j);

                        isNear = town->mHull.GetCenter().DistanceToSquared(chokePoints[i]->mHull.GetCenter()) < 50;
                    }
                    if (isNear) {
                        rectangle.SetTop(chokePoints[i]->mHull.GetBounds().GetTop());
                        rectangle.SetLeft(chokePoints[i]->mHull.GetBounds().GetLeft());
                        rectangle.SetBottom(chokePoints[i]->mHull.GetBounds().GetBottom());
                        rectangle.SetRight(chokePoints[i]->mHull.GetBounds().GetRight());
                        float reach = mPlayer->GetUpgrade(unitClass)->GetRange() * 2.0f;

                        rectangle.FUN_0041da0d(URound(reach), true);
                        FUN_00488b73(rectangle, units, IsAnyUnit(), true);

                        bool isGuarded = false;
                        U32 unitCount = units.size();

                        for (j = 0; j < unitCount && !isGuarded; j++)
                            isGuarded = units[j]->mHitPoints > 0 && units[j]->mClass->mIndex == unitClass;
                        if (!isGuarded) {
                            chokePoints[i]->mTiles.BuildPointList(tiles, 1);
                            std::sort(tiles.begin(), tiles.end(), TileSorter(mStart));
                            for (j = 0, tileCount = tiles.size(); j < tileCount && !result; j++)
                                result = FUN_0062e940(mPlayer, unitClass, tiles[j].GetX(), tiles[j].GetY(), size, size, false);
                            if (result)
                                place = tiles[j - 1];
                        }
                    }
                }
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_004679b2(U32 unitClass, S32 margin, U2DPoint<S32> &place)
{
    EEUnitClass *wonder = EEUnitClass::DAT_009418a0[unitClass];
    std::vector<U2DPoint<S32> > tiles;
    bool result = false;
    U2DPoint<S32> start;
    S32 size = wonder->mField_194;

    start = mCivilization->mBuild->GetStart();
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        U16 area = DAT_00917bc8.FUN_00425f9f(start, 2);

        if (mCivilization->mWalls->mGate.GetX() != 0 && mCivilization->mWalls->mGate.GetY() != 0) {
            for (U32 distance = 1; distance < 200; distance++) {
                FUN_00633338(start.GetX(), start.GetY(), distance, tiles);
                U32 count = tiles.size();

                if (count == 0)
                    break;
                for (U32 i = 0; i < count && !result; i++) {
#ifdef PORT
                    result = FUN_004686e0(area, unitClass, tiles[i], size + margin, false, true, &start);
#else
                    result = FUN_004686e0(area, unitClass, tiles[i], size + margin, false, true);
#endif
                    if (result)
                        place.SetXY(tiles.begin()[i].GetX() + (U32)margin / 2, tiles[i].GetY() + (U32)margin / 2);
                }
            }
        }
    }
    return result;
}

bool EECPBuildManager::FUN_00467b1e(U32 unitClass, U2DPoint<S32> &place)
{
    EETechTree *techTree = mPlayer->mTechTree;
    EETechTreeNode *technology = techTree->FUN_004019a1(EEUnitClass::GetTechOf(unitClass));
    EEUnitClass *building = EEUnitClass::DAT_009418a0[unitClass];
    bool result = false;

    if (building != NULL) {
        if (technology != NULL && technology->mData->mKind == kTechWonder) {
            for (S32 margin = 10; margin != 0 && !result; margin -= 2)
                result = FUN_004679b2(unitClass, margin, place);
        } else {
            switch (unitClass) {
#ifdef PORT
            case kSpaceDock:
            case kSpaceTurret:
            case kSpaceStation:
                result = FindPlaceAtSpace(unitClass, building->GetField_194(), place);
                break;
            case kRoboticFarm:
#endif
            case kFarm: {
                for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL && !result; unit = (EEUnit *)unit->mNext)
#ifdef PORT
                    if (unit->mClass->mIndex == (S32)unitClass && !unit->mComplexUnit->mUnknown340
#else
                    if (unit->mClass->mIndex == kFarm && !unit->mComplexUnit->mUnknown340
#endif
                        && unit->mComplexUnit->mHitPoints == 1) {
                        EEComplexUnit *farm = unit->mComplexUnit;

                        place = farm->GetTilePoint();
                        result = true;
                    }
                break;
            }
            case kGranary:
                result = FUN_00466abe(place);
                break;
            case kTemple:
            case kSettlement:
            case kUniversity:
            case kHospital:
                result = FUN_004668cf(unitClass, place);
                break;
            case kAirport:
                result = FUN_00466235(place);
                break;
            case kDock:
            case kNavalYard:
                result = FUN_00466c95(unitClass, building->GetField_194(), place);
                break;
            case kBarracks:
            case kArcheryRange:
            case kSiegeFactory:
            case kStable:
            case kMissileBase:
            case kTankFactory:
            case kCyberFactory:
            case kCyberLaboratory:
#ifdef PORT
            case kMissileBaseOfPower:
#endif
                result = FUN_00466c20(unitClass, place);
                break;
#ifdef PORT
            case kSpaceTower:
            case kPriestTower:
#endif
            case kGuardTower:
            case 328:
            case 461:
            case 462:
            case 463:
            case 464:
            case 465:
            case 466:
                result = FUN_00466ed4(unitClass, building->GetField_194(), place);
                break;
            case kAntiAirGun:
            case kAntiAirMissile:
#ifdef PORT
            case kMissileTower:
#endif
                result = FUN_004665a0(place);
                break;
            }
        }
    }
    return result;
}

S32 EECPBuildManager::FUN_00467d18(U32 major, U32 minor, FSFile &file)
{
#ifdef PORT
    U32 epochs = GetSavedEpochs(major, minor);
#else
    const U32 epochs = kEpochCount;
#endif
    S32 result = keseOK;
    U2DPoint<S32> place;
    U32 count;
    U32 unitClass;
    U32 epoch;
    U32 i;

    if (major == 0 && minor < 220) {
        for (epoch = 0; epoch < epochs && result == keseOK; epoch++) {
            mToBuild[epoch].clear();
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(unitClass);
                    if (result == keseOK)
                        result = place.Load(file);
                    if (result == keseOK)
                        mToBuild[epoch].push_back(QueuedBuilding(unitClass, place));
                }
        }
        if (result == keseOK)
            result = place.Load(file);
    } else {
        for (epoch = 0; epoch < epochs && result == keseOK; epoch++) {
            mToBuild[epoch].clear();
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(unitClass);
                    if (result == keseOK)
                        result = place.Load(file);
                    if (result == keseOK)
                        mToBuild[epoch].push_back(QueuedBuilding(unitClass, place));
                }
        }
        if (result == keseOK)
            result = place.Load(file);
        if (result == keseOK)
            result = file.Read(mBuildTime);
    }
#ifdef PORT
    if (IsFixed(kFixStartsAreLoaded) && result == keseOK)
        mStart = place;             // the original forgets it
#endif
    return result;
}

bool EECPBuildManager::FUN_00467e9f(S32 x, S32 y, S32 size, float distance)
{
    std::vector<EEUnit *> airports;
    U2DPoint<S32> center(x + size / 2, y + size / 2);
    U2DPoint<S32> gate;
    bool result = false;
    S32 runwaySize = EEUnitClass::DAT_009418a0[kRunway]->mField_194;
    S32 half = URound(runwaySize * 0.5f);
    float squared = (half + distance) * (half + distance);

    FUN_006363cd(kAirport, mPlayer->mPlayerNumber, airports);
    for (U32 i = 0, count = airports.size(); i < count && !result; i++) {
        EEComplexUnit *airport = airports[i]->mComplexUnit;
        EEComplexUnit *last = airport->mUnknown1d0;

        while (last->mUnknown1d0 != NULL)
            last = last->mUnknown1d0;
        S32 endX = last->GetTileX();
        S32 endY = last->GetTileY();

        switch (airport->mUnknown26c) {
        case 0:
            gate.SetXY(endX + half, endY + runwaySize);
            break;
        case 1:
            gate.SetXY(endX + half, endY);
            break;
        case 2:
            gate.SetXY(endX + runwaySize, endY + half);
            break;
        case 3:
            gate.SetXY(endX, endY + half);
            break;
        }
        result = center.DistanceToSquared(gate) <= squared;
    }
    return result;
}

bool EECPBuildManager::FUN_00467ff5()
{
    bool result = false;

    for (S32 epoch = mPlayer->mTechTree->GetCurrentEpoch() + 1; epoch < kEpochCount && !result; epoch++)
        if (mToBuild[epoch].size() > 0)
            result = true;
    return result;
}

void EECPBuildManager::FUN_0046802d(U32 unitClass, bool isAgain, bool isFirst)
{
    U2DPoint<S32> anywhere;
    std::deque<QueuedBuilding>::iterator i;
    QueuedBuilding queued;
    EETechTree *techTree = mPlayer->mTechTree;
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    S32 epoch = TechEpoch(technology);

    if (isAgain) {
        mToBuild[epoch].push_back(QueuedBuilding(unitClass, anywhere));
    } else {
        for (i = mToBuild[epoch].begin(); i != mToBuild[epoch].end(); ++i) {
            queued = *i;
            if (queued.first == unitClass)
                break;
        }
#ifdef PORT
        if (i != mToBuild[epoch].end()
            || (unitClass != kFarm && unitClass != kRoboticFarm && mCivilization->mUnits->FUN_0048eb1f(unitClass)))
#else
        if (i != mToBuild[epoch].end() || (unitClass != kFarm && mCivilization->mUnits->FUN_0048eb1f(unitClass)))
#endif
            return;
        if (isFirst)
            mToBuild[epoch].push_front(QueuedBuilding(unitClass, anywhere));
        else
            mToBuild[epoch].push_back(QueuedBuilding(unitClass, anywhere));
    }
    EECPResourceManager *resources = mCivilization->mResources;

    resources->FUN_0048b9e9(techTree->FUN_004019a1(technology), 1);
}

void EECPBuildManager::FUN_00468189(U32 unitClass, S32 x, S32 y)
{
    EETechTree *techTree = mPlayer->mTechTree;
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    S32 epoch = TechEpoch(technology);

    mToBuild[epoch].push_back(QueuedBuilding(unitClass, U2DPoint<S32>(x, y)));
    EECPResourceManager *resources = mCivilization->mResources;

    resources->FUN_0048b9e9(techTree->FUN_004019a1(technology), 1);
}

void EECPBuildManager::FUN_00468218(EEComplexUnit *building)
{
    U32 unitClass = building->mClass->mIndex;

    if (building->mHitPoints > 0 && building->mUnknown274 == 0) {
        U2DPoint<S32> place = building->GetTilePoint();
        EECPUnitManager *units = mCivilization->mUnits;
        EEComplexUnit *citizen = units->FUN_0048f41c(place, unitClass);

        if (citizen != NULL) {
            citizen->FUN_005e8a3b(building);
        } else if (unitClass != kSettlement && unitClass != kTownCenter && unitClass != kCapitol) {
            EETechTreeNode *technology = mPlayer->mTechTree->FUN_004019a1(EEUnitClass::GetTechOf(unitClass));

            building->FUN_00616c31(false, false, false);
            for (U32 resource = kFood; resource < kCostCount; resource++) {
                S32 cost = mPlayer->FUN_004a0229(technology->FUN_005be8b4(resource, kCitizen, 1.0f));

                mPlayer->FUN_0042f783(resource, cost);
            }
            FUN_0046802d(unitClass, true, false);
        }
    }
}

void EECPBuildManager::FUN_0046831b()
{
    for (U32 epoch = 0; epoch < kEpochCount; epoch++)
        for (std::deque<QueuedBuilding>::iterator i = mToBuild[epoch].begin(); i != mToBuild[epoch].end(); ++i)
            (*i).second.SetXY(0, 0);
    mStart.SetXY(kOffTheMap, kOffTheMap);
    mBuildTime = 0;
}

void EECPBuildManager::FUN_00468386(S32 epoch)
{
    std::deque<QueuedBuilding>::iterator j;
    EETechTree *techTree = mPlayer->mTechTree;

    for (S32 i = 0; i < epoch; i++) {
        for (j = mToBuild[i].begin(); j != mToBuild[i].end();) {
            EETechTreeNode *technology = techTree->FUN_004019a1(EEUnitClass::GetTechOf((*j).first));

            if (technology->mToEpoch < epoch)
                j = mToBuild[i].erase(j);
            else
                ++j;
        }
    }
}

S32 EECPBuildManager::FUN_00468438(U32 major, U32 minor)
{
    mCoast.clear();
    FUN_00465e4f();
#ifdef PORT
    FindSpaceCoast();
#endif
    mBuildTime += gPhysicsThread->mTime;
    return keseOK;
}

S32 EECPBuildManager::FUN_00468464(U32 major, U32 minor, FSFile &file)
{
    std::deque<QueuedBuilding>::iterator i;
    S32 result = keseOK;
    U32 count;

    for (U32 epoch = 0; epoch < kEpochCount && result == keseOK; epoch++) {
        count = mToBuild[epoch].size();
        result = file.Write(count);
        if (result == keseOK)
            for (i = mToBuild[epoch].begin(); i != mToBuild[epoch].end() && result == keseOK; ++i) {
                result = file.Write((*i).first);
                if (result == keseOK)
                    result = (*i).second.Save(file);
            }
    }
    if (result == keseOK)
        result = mStart.Save(file);
    if (result == keseOK) {
        U32 left = mBuildTime - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    return result;
}

void EECPBuildManager::FUN_00468540(U32 time)
{
    QueuedBuilding building;
    EETechTree *techTree = mPlayer->mTechTree;
    S32 current = techTree->GetCurrentEpoch();

    if (mPlayer->mBuildsAndRepairs && time > mBuildTime) {
#ifdef PORT
        if (!mHasCoast)
            FindSpaceCoast();
#endif
        if (!mHasCoast)
            FUN_00465e4f();
        FUN_00465c9f();
        for (S32 epoch = 0; epoch <= current; epoch++) {
            if (mToBuild[epoch].size() > 0) {
                building = mToBuild[epoch].front();
#ifdef PORT
                // the next of its kind has taken its place
                EETechTreeNode *node = techTree->FUN_004019a1(EEUnitClass::GetTechOf(building.first));
                if (IsConquest() && node != NULL && node->FUN_005be74a()) {
                    mToBuild[epoch].pop_front();
                    continue;
                }
#endif
                if (mPlayer->FUN_00555710(building.first, kCitizen, NULL)) {
                    mToBuild[epoch].pop_front();
                    if (FUN_0046580a(building)) {
                        EETechTreeNode *technology = techTree->FUN_004019a1(EEUnitClass::GetTechOf(building.first));

                        mCivilization->mResources->FUN_0048d050(technology, 1);
                    } else {
                        mToBuild[epoch].push_back(building);
#ifdef PORT
                        // what has no place doesn't keep back what the later epochs build. In the original it does.
                        if (IsConquest())
                            continue;
#endif
                    }
                    break;
                }
                mToBuild[epoch].pop_front();
                mToBuild[epoch].push_back(building);
            }
        }
        if (time > mUnfinishedTime) {
            if (mUnfinishedTime > 0)
                FUN_00465a8e();
            mUnfinishedTime = time + 120000;
        }
        mBuildTime = time + 3000;
    }
}

// whether units of a class can't enter a tile
static bool FUN_004686ad(const U2DPoint<S32> &tile, EEUnitClass *unitClass)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *there = map != NULL ? map->FUN_0040dd00(tile) : NULL;

    return there == NULL || !unitClass->mCanEnter[there->mTerrainType];
}

// (our names) What's built at the water or at space, and what isn't
#ifdef PORT
#define IS_AT_SHORE(unitClass) ((unitClass) == kDock || (unitClass) == kNavalYard || IsBuiltAtSpace(unitClass))
#define IS_ANTI_AIR(unitClass) ((unitClass) == kAntiAirGun || (unitClass) == kAntiAirMissile || (unitClass) == kMissileTower)
#else
#define IS_AT_SHORE(unitClass) ((unitClass) == kDock || (unitClass) == kNavalYard)
#define IS_ANTI_AIR(unitClass) ((unitClass) == kAntiAirGun || (unitClass) == kAntiAirMissile)
#endif

bool EECPBuildManager::FUN_004686e0(U16 continent, U32 unitClass, const U2DPoint<S32> &tile, S32 size, bool isApart,
#ifdef PORT
                                    bool isCareful, const U2DPoint<S32> *from)
#else
                                    bool isCareful)
#endif
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> at;
    S32 free = 0;
    S32 x = tile.GetX();
    S32 y = tile.GetY();
    bool result = FUN_0062e940(mPlayer, unitClass, isApart ? x - 1 : x, isApart ? y - 1 : y, isApart ? size + 2 : size,
                               isApart ? size + 2 : size, false);

    if (result && !IS_AT_SHORE(unitClass) && !IS_ANTI_AIR(unitClass))
#ifdef PORT
        result = DAT_00917bc8.FUN_00425f9f(tile, 2) == continent
                 || (from != NULL
                     && DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY()) != NULL
                     && DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY())->mKind == kContinentLand
                     && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_00412f4c(from->GetX(), from->GetY()),
                                               DAT_00917bc8.FUN_00412f4c(x, y), mPlayer)
                     && DAT_00917bc8.FUN_00412f4c(from->GetX(), from->GetY()) != DAT_00917bc8.FUN_00412f4c(x, y));
#else
        result = DAT_00917bc8.FUN_00425f9f(tile, 2) == continent;
#endif
    if (result && (IS_AT_SHORE(unitClass))) {
        FUN_00630c3b(x, y, size, tiles);
        std::vector<U2DPoint<S32> >::iterator found =
            std::find_if(tiles.begin(), tiles.end(), IsOnContinent(continent));

        result = found != tiles.end();
        if (!result) {
            FUN_00631425(true, x, y, size, tiles);
            found = std::find_if(tiles.begin(), tiles.end(), IsOnContinent(continent));
            result = found != tiles.end();
        }
    }
    if (result)
        result = !FUN_004660b9(x, y);
    if (result && isCareful) {
        EEMap *map = EEWorld::DAT_00918300.GetMap();
        bool isIslands;

        if (map != NULL && map->GetIsApart())
            isIslands = true;
        else
            isIslands = false;

        if (result && !isIslands)
            result = DAT_00917bc8.FUN_004257c2(tile) == NULL;
        if (result)
            result = DAT_00917bc8.FUN_00425d38(tile) == NULL;
        if (result && IS_FARM(unitClass))
            result = FUN_0063634a(tile, kForage) == NULL;
        if (result && mCivilization->mUnits->FUN_0048f885(kAirport) > 0)
            result = !FUN_00467e9f(x, y, size, 2.0f);
        if (result && !IS_AT_SHORE(unitClass))
            result = !FUN_0046528a(x, y, 3.0f);
        if (result && !isIslands)
            result = !FUN_00465468(x, y, 4.0f);
        if (result && unitClass != kGranary && !IS_FARM(unitClass) && !IS_ANTI_AIR(unitClass)) {
            S32 i;

            // the tiles around it, one after the other
            tiles.clear();
            at.SetXY(tile.GetX() - 1, tile.GetY() - 1);
            tiles.push_back(at);
            for (i = 0; i < size + 1; i++) {
                at.SetY(at.GetY() + 1);
                tiles.push_back(at);
            }
            for (i = 0; i < size + 1; i++) {
                at.SetX(at.GetX() + 1);
                tiles.push_back(at);
            }
            for (i = 0; i < size + 1; i++) {
                at.SetY(at.GetY() - 1);
                tiles.push_back(at);
            }
            for (i = 0; i < size; i++) {
                at.SetX(at.GetX() - 1);
                tiles.push_back(at);
            }
#ifdef PORT
            EEUnitClass *walker = EEUnitClass::DAT_009418a0[IsBuiltAtSpace(unitClass) ? (U32)kSpaceTransport
                                                            : IS_AT_SHORE(unitClass)  ? (U32)kFishingBoatStone
                                                                                      : (U32)kCitizen];
#else
            EEUnitClass *walker =
                EEUnitClass::DAT_009418a0[unitClass == kDock || unitClass == kNavalYard ? kFishingBoatStone : kCitizen];
#endif
            U32 turned;

            // begins with one that can't be entered, after one that can
            for (turned = 0; FUN_004686ad(tiles.front(), walker) && turned < tiles.size(); turned++) {
                at = tiles.front();
                tiles.erase(tiles.begin());
                tiles.push_back(at);
            }
            for (turned = 0; !FUN_004686ad(tiles.front(), walker) && turned < tiles.size(); turned++) {
                at = tiles.front();
                tiles.erase(tiles.begin());
                tiles.push_back(at);
            }
            std::vector<U2DPoint<S32> >::iterator j;

            for (j = tiles.begin(); j != tiles.end() && FUN_004686ad(*j, walker);) {
                j = tiles.erase(j);
                if (IS_AT_SHORE(unitClass))
                    free++;
            }
            if (IS_AT_SHORE(unitClass))
                result = (U32)free >= 3;
            for (j = tiles.begin(); j != tiles.end() && result; ++j)
                result = !FUN_004686ad(*j, walker);
        }
    }
    return result;
}

U32 EEComputerPlayer::FUN_0046bf56() const
{
    return mAreas.size();
}

EECPBuildManager::~EECPBuildManager()
{
}
