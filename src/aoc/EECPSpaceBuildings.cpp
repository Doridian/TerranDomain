// What a computer player builds at the edge of space in The Art of Conquest, and where its batteries and carriers wait
// (EECPBuildManager).
#include "SpacePlaces.h"

#include "../ee/EEAIContinent.h"
#include "../ee/EEAIContinentManager.h"
#include "../ee/EECPBuildManager.h"
#include "../ee/EECPCivilizationManager.h"
#include "../ee/EECPUnitManager.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEComputerPlayer.h"
#include "../ee/EEMap.h"
#include "../ee/EEShuffle.h"
#include "../ee/EETown.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitClassUpgrade.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSTile.h"
#include "../ee/TileTests.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"
#include "../ee/UnitsInArea.h"

#include <algorithm>

static const float kDocksApart = 75.0f;             // this and the next are squared
static const float kBatteriesApart = 16.0f;
static const float kCarriersApart = 25.0f;
static const S32 kTurretsGuard = 25;                // turrets are this near to another unit, squared, where there are no planets
static const S32 kBatteryDistance = 3;
static const S32 kCarrierDistance = 4;

typedef std::vector<U2DPoint<S32> > Tiles;

static bool IsSpaceAt(const U2DPoint<S32> &at)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(at);
    return tile != NULL && tile->mTerrainType == kTerrainSpace;
}

void EECPBuildManager::FindSpaceCoast()
{
    mSpaceCoast.clear();
    if (!DAT_00917bc8.HasSpace() || mStart.GetX() == kOffTheMap || mStart.GetY() == kOffTheMap)
        return;
    U16 space = DAT_00917bc8.FUN_00425db0(kContinentSpace);
    EEAIContinent *land = DAT_00917bc8.FUN_0041c537(mStart.GetX(), mStart.GetY());
    if (space == 0 || land == NULL || !DAT_00917bc8.IsConnected(space, land->GetNumber()))
        return;

    Tiles shore;
    Tiles around;
    DAT_00917bc8.GetContinent(space)->FUN_004218cb(land->GetNumber(), shore);
    mSpaceCoast = shore;
    for (U32 i = 0; i < shore.size(); i++) {
        FUN_00633338(shore[i].GetX(), shore[i].GetY(), 1, around);
        mSpaceCoast.insert(mSpaceCoast.end(), around.begin(), around.end());
    }
    std::sort(mSpaceCoast.begin(), mSpaceCoast.end());
    mSpaceCoast.erase(std::unique(mSpaceCoast.begin(), mSpaceCoast.end()), mSpaceCoast.end());
    Tiles::iterator last = mSpaceCoast.begin();
    for (Tiles::iterator i = mSpaceCoast.begin(); i != mSpaceCoast.end(); ++i)
        if (IsSpaceAt(*i))
            *last++ = *i;
    mSpaceCoast.erase(last, mSpaceCoast.end());
    std::sort(mSpaceCoast.begin(), mSpaceCoast.end(), TileSorter(mStart));
}

// The shores of the continents with its towns, the nearest first, or that of its own where there are no planets
void EECPBuildManager::FindShoresOfPlanets(Tiles &tiles)
{
    if (EEWorld::DAT_00918300.GetMap()->GetIsPlanets()) {
        std::vector<std::pair<S32, EETown *> > towns;
        for (U32 i = 0; i < mPlayer->FUN_0040dcce(); i++) {
            EETown *town = mPlayer->GetTown(i);
            if (town != NULL && town->mArea != 0) {
                U2DPoint<S32> middle = DAT_00917bc8.GetContinent(town->mArea)->mHull.GetCenter();
                towns.push_back(std::make_pair((S32)mStart.DistanceToSquared(middle), town));
            }
        }
        std::stable_sort(towns.begin(), towns.end(),
                         [](const std::pair<S32, EETown *> &a, const std::pair<S32, EETown *> &b) { return a.first < b.first; });
        for (U32 i = 0; i < towns.size(); i++) {
            Tiles shore = DAT_00917bc8.GetContinent(towns[i].second->mArea)->mShore;
            std::sort(shore.begin(), shore.end(), TileSorter(towns[i].second->mHull.GetCenter()));
            tiles.insert(tiles.end(), shore.begin(), shore.end());
        }
        return;
    }
    EEAIContinent *land = DAT_00917bc8.FUN_0041c537(mStart.GetX(), mStart.GetY());
    if (land == NULL)
        return;
    Tiles shore = land->mShore;
    std::sort(shore.begin(), shore.end(), TileSorter(mStart));
    for (U32 i = 0; i < shore.size(); i++) {
        bool isNear = false;
        for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL && !isNear; unit = (EEUnit *)unit->mNext)
            isNear = unit->mClass->mIndex != kSpaceTurret && shore[i].DistanceToSquared(unit->GetTilePoint()) < kTurretsGuard;
        if (isNear)
            tiles.push_back(shore[i]);
    }
}

bool EECPBuildManager::IsOneNear(U32 unitClass, S32 x, S32 y, float distance)      // aoc:00466d50
{
    std::vector<EEUnit *> units;
    FUN_006363cd(unitClass, mPlayer->mPlayerNumber, units);
    return std::find_if(units.begin(), units.end(), IsWithinDistance(x, y, distance)) != units.end();
}

bool EECPBuildManager::FindPlaceAtSpace(U32 unitClass, S32 size, U2DPoint<S32> &place)     // aoc:00468c90
{
    if (mSpaceCoast.empty())
        return false;

    Tiles turrets;
    bool isDock = unitClass == kSpaceDock;
    float range = mPlayer->GetUpgrade(unitClass)->GetRange();
    float apart = isDock ? kDocksApart : range * range;
    if (unitClass == kSpaceTurret)
        FindShoresOfPlanets(turrets);
    const Tiles &tiles = unitClass == kSpaceTurret ? turrets : mSpaceCoast;

    std::vector<EEUnit *> others;
    FUN_006363cd(unitClass, mPlayer->mPlayerNumber, others);
    for (U32 i = 0; i < tiles.size(); i++) {
        const U2DPoint<S32> &tile = tiles[i];
        if (std::find_if(others.begin(), others.end(), IsWithinDistance(tile, apart)) != others.end())
            continue;
        // (the original asks for the land where the player started, where the towns of other planets aren't)
        bool isFree = isDock ? CanSpaceDockStand(tile.GetX(), tile.GetY(), mPlayer) && !FUN_004660b9(tile.GetX(), tile.GetY())
                             : FUN_004686e0(DAT_00917bc8.FUN_00425f9f(unitClass == kSpaceTurret ? tile : mStart, 2), unitClass,
                                            tile, size, false, true);
        if (isFree && mCivilization->mUnits->FUN_0048f41c(tile, unitClass) != NULL) {
            place = tile;
            if (isDock)                     // that's the upper one of the four
                place.SetXY(tile.GetX() - 1, tile.GetY() - 1);
            return true;
        }
    }
    return false;
}

// Where one can stand around a tile, at a distance
static bool FindFreeAround(EEComplexUnit *unit, const U2DPoint<S32> &at, S32 distance, U2DPoint<S32> &place)
{
    Tiles tiles;
    S32 size = unit->mClass->mField_194;

    FUN_00633338(at.GetX(), at.GetY(), distance, tiles);
    for (U32 i = 0; i < tiles.size(); i++) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tiles[i]);
        if (tile != NULL && unit->mClass->mCanEnter[tile->mTerrainType]
            && FUN_0062e940(unit->GetPlayer(), unit->mClass->mIndex, tiles[i].GetX(), tiles[i].GetY(), size, size, false)) {
            place = tiles[i];
            return true;
        }
    }
    return false;
}

// Around one of some buildings, by chance, that has none of its kind near it, farthest first
static bool FindPlaceBeside(EEComplexUnit *unit, std::vector<EEUnit *> &buildings, float apart, S32 farthest, S32 nearest,
                            U2DPoint<S32> &place)
{
    std::vector<EEUnit *> others;

    FUN_006363cd(unit->mClass->mIndex, unit->GetPlayer()->mPlayerNumber, others);
    others.erase(std::remove(others.begin(), others.end(), (EEUnit *)unit), others.end());
    ShuffleRandom random;
    std::random_shuffle(buildings.begin(), buildings.end(), random);
    for (U32 i = 0; i < buildings.size(); i++) {
        U2DPoint<S32> at = buildings[i]->GetTilePoint();
        if (std::find_if(others.begin(), others.end(), IsWithinDistance(at, apart)) != others.end())
            continue;
        for (S32 distance = farthest; distance >= nearest; distance--)
            if (FindFreeAround(unit, at, distance, place))
                return true;
    }
    return false;
}

bool EECPBuildManager::FindPlaceForBattery(EEComplexUnit *battery, U2DPoint<S32> &place)       // aoc:00469ee0
{
    std::vector<EEUnit *> towns;

    FUN_006363cd(kSettlement, mPlayer->mPlayerNumber, towns);
    FUN_006363cd(kTownCenter, mPlayer->mPlayerNumber, towns);
    FUN_006363cd(kCapitol, mPlayer->mPlayerNumber, towns);
    return FindPlaceBeside(battery, towns, kBatteriesApart, kBatteryDistance, 1, place);
}

bool EECPBuildManager::FindPlaceForCarrier(EEComplexUnit *carrier, U2DPoint<S32> &place)       // aoc:0046a473
{
    std::vector<EEUnit *> docks;

    FUN_006363cd(carrier->mClass->mClassType == kClassSpaceCarrier ? kSpaceDock : kDock, mPlayer->mPlayerNumber, docks);
    return FindPlaceBeside(carrier, docks, kCarriersApart, kCarrierDistance, kCarrierDistance, place);
}
