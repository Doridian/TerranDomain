#include "EERandomMap.h"

#include "../common/RandomMapTiles.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/PIMModule.h"
#include "../lle/TMTimer.h"
#include "../lle/U2DFractal.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "EECliffTerrainTable.h"
#include "EEComplexUnit.h"
#include "EEGameOptions.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETerrainTable.h"
#include "EETerrainTypeTable.h"
#include "EEUCLandCitizen.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "RandomMapFiles.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../../port/Planets.h"
#include "../common/Edition.h"
#endif

#include <algorithm>
#include <stdio.h>

#define EE_FILE "C:\\sssi development\\Empire Earth\\Random Map\\EERandomMap.cpp"
#define DIRECTORY_SCRIPTS "Data\\Random Map Scripts\\"

const U32 kMaxTries = 10;               // (these are our names)
const S32 kLargestSeed = 2000000;
const float kLeastDistance = 6.0f;      // of two players
#define SAME_HEIGHT 0.0001f             // as good as at sea level

// The resources' units, rows of dbobjects, and a wall that is being built (our names)
enum {
    kUnitStone = 0x26,
    kUnitGold = 0x32,
    kUnitBerry = 0x37,
    kUnitSteel = 0xe0,
    kUnitFish = 0x13b,
    kWallKind = 0x19
};

static UString sUseMapGenerator("UseMapGenerator");     // the keywords that this side reads (our names)
static UString sStringTableID("StringTableID");
FSFileSpec EERandomMap::DAT_00943538;
std::vector<EERandomMapGenerator> EERandomMap::sRandomMapGenerators;

EERandomMap::EERandomMap(PIMModule *module, const EEGameOptions &options, const std::vector<EEPlayer *> &players)
    : mPlayers(&players), mOptions(&options)
{
    mModule = module;
    mCreateFlatMap = (Step)module->GetEntry("EERMPIMCreateFlatMap");
    mCreateHeightMap = (Step)module->GetEntry("EERMPIMCreateHeightMap");
    mCreateNeutralLandWaterMap = (Step)module->GetEntry("EERMPIMCreateNeutralLandWaterMap");
    mCreatePlayerLandWaterMap = (Step)module->GetEntry("EERMPIMCreatePlayerLandWaterMap");
    mCreateTrees = (Step)module->GetEntry("EERMPIMCreateTrees");
    mFilterHeightMap = (Step)module->GetEntry("EERMPIMFilterHeightMap");
    mGenerateNeutralPositions = (Step)module->GetEntry("EERMPIMGenerateNeutralPositions");
    mGeneratePlayerPositions = (Step)module->GetEntry("EERMPIMGeneratePlayerPositions");
    mGenerateResources = (Step)module->GetEntry("EERMPIMGenerateResources");
    mGenerateShallows = (Step)module->GetEntry("EERMPIMGenerateShallows");
    mSetRandomMapValues = (SetValues)module->GetEntry("EERMPIMSetRandomMapValues");
    ESDebugOut("EERandomMap::EERandomMap SHAWN WAS HERE \n");
}

EERandomMap::~EERandomMap()
{
}

void EERandomMap::FUN_0066b369()
{
    GE2DPoint point;
    U32 size = mMap.size;

#ifdef PORT
    if (mMap.isSpaceMap)
        ShapePlanets();
#endif
    mMap.water.clear();
    for (U32 x = 0; x < size; x++) {
        for (U32 y = 0; y < size; y++) {
            if (mGameMap->GetTile(x, y) != NULL && RandomMapIsOnMap(mMap.valid, x, y)
                && RandomMapIsWater(mMap.land, x, y)
#ifdef PORT
                && !mMap.IsSpace(x, y)
#endif
                ) {
                point.SetXY((KEPT)x, (KEPT)y);
                mMap.water.push_back(point);
            }
        }
    }
}

#ifdef PORT
// Before the heights are made (aoc:00684149): the planet of an Earth or Mars map is round, and space has no holes of a
// tile in the others.
void EERandomMap::ShapePlanets()
{
    OwnerGrid &land = mMap.land;
    U32 size = mMap.size;
    U32 x;
    U32 y;

    if (!mMap.planets.empty()) {
        PlanetsAddRims(mMap);
        return;
    }
    if (mMap.IsOnePlanet()) {
        float radius = mMap.GetPlanetRadius();
        for (x = 0; x < size; x++)
            for (y = 0; y < size; y++)
                if (mMap.valid[x][y] && land[x][y] == 0
                    && GE2DPoint((float)x, (float)y).DistanceTo(mMap.moonRing.center) <= radius)
                    land[x][y] = kNeutralOwner;
        return;
    }
    for (x = 1; x < size; x++)
        for (y = 1; y < size; y++) {
            if (!mMap.valid[x][y] || land[x][y] != 0)
                continue;
            U32 count = 0;
            S32 owner = 0;
            for (U32 i = x - 1; i <= x + 1; i++)
                for (U32 j = y - 1; j <= y + 1; j++)
                    if (land[i][j] != 0) {
                        owner = land[i][j];
                        count++;
                    }
            if (count > 4)
                land[x][y] = owner;
        }
}
#endif

S32 EERandomMap::FUN_0066b434()
{
    S32 result;

#ifdef PORT
    // the last region's numbers say how many climates there are, a hundred numbers each (aoc:0068449e)
    mMap.climates = 0;
    if ((mMap.mapCharacteristics & kPlanetsMap) != 0 && !mMap.terrainRegions.empty()) {
        mMap.climates = (URound(mMap.terrainRegions.back().high * 100.0f) + 1) / 100;
        if (mMap.numPlanets != 0)
            mMap.climates = 3;          // grass, snow and sand have water, forests and animals
        mMap.firstClimate = mMap.randomIntegers.Generate(0, mMap.climates);
    }
#endif
    result = mGeneratePlayerPositions(mMap);
    gUserInterfaceThread->FUN_006620a1(0.1f);
    if (result == keseOK) {
        result = mGenerateNeutralPositions(mMap);
        gUserInterfaceThread->FUN_006620a1(0.14f);
    }
    if (result == keseOK) {
        result = mCreatePlayerLandWaterMap(mMap);
        gUserInterfaceThread->FUN_006620a1(0.18f);
    }
    if (result == keseOK) {
        result = mCreateNeutralLandWaterMap(mMap);
        gUserInterfaceThread->FUN_006620a1(0.22f);
    }
    if (result == keseOK) {
        FUN_0066b369();
        result = mCreateFlatMap(mMap);
        gUserInterfaceThread->FUN_006620a1(0.26f);
    }
    if (result == keseOK) {
        result = mCreateHeightMap(mMap);
        gUserInterfaceThread->FUN_006620a1(0.3f);
    }
    if (result == keseOK) {
        result = mGenerateShallows(mMap);
        gUserInterfaceThread->FUN_006620a1(0.34f);
    }
    if (result == keseOK) {
        result = FUN_0066cc8c();
        gUserInterfaceThread->FUN_006620a1(0.38f);
    }
    if (result == keseOK) {
        FUN_0066cca2();
        mGameMap->FUN_00513923(mMap.cliffTexture);
        FUN_0066f59d();
        if (FUN_0066b631(mMap, mGameMap)) {
            PaintTiles();
            mGameMap->FUN_00512fb0(0, mGameMap->GetSize(), 0, mGameMap->GetSize());
            FUN_0066e482();
            result = mGenerateResources(mMap);
            gUserInterfaceThread->FUN_006620a1(0.42000002f);
            if (result == keseOK) {
                result = mCreateTrees(mMap);
                gUserInterfaceThread->FUN_006620a1(0.46f);
            }
            if (result == keseOK) {
                FUN_0066b921();
                FUN_0066f0d5();
                mGameMap->mUnknown181730 = mMap.mapCharacteristics;
            }
        } else
            result = 9;
    }
    return result;
}

bool FUN_0066b631(RandomMap &map, EEMap *gameMap)
{
    SPEND(1, map.areas.size());
    bool isValid = true;

    for (U32 i = 0; i < map.areas.size() && isValid; i++) {
        if (!map.areas[i].isNeutral) {
            U32 x = UMFloor(map.areas[i].position.GetX() + map.start.GetLeft());
            U32 y = UMFloor(map.areas[i].position.GetY() + map.start.GetBottom());
            U32 toX = UMFloor(map.areas[i].position.GetX() + map.start.GetRight()) + 1;
            U32 toY = UMFloor(map.areas[i].position.GetY() + map.start.GetTop()) + 1;
#ifdef PORT
            U32 top = y;
#endif
            for (; x < toX && isValid; x++)
#ifdef PORT
                for (y = top; y < toY && isValid; y++) {
#else
                for (; y < toY && isValid; y++) {       // y never goes back: only the first column is looked at
#endif
                    RTSTile *tile = gameMap->GetTile(x, y);
                    isValid = tile != NULL && tile->mHeight >= 0.0f;
#ifdef PORT
                    if (isValid && tile->mTerrainType == kTerrainSpace)
                        isValid = false;
#endif
                }
        }
    }
    for (U32 k = 0; k < map.areas.size() - 1 && isValid; k++)
        if (!map.areas[k].isNeutral)
            for (U32 j = k + 1; j < map.areas.size() && isValid; j++)
                if (!map.areas[j].isNeutral) {
                    KEPT distance = map.areas[k].position.DistanceToSquared(map.areas[j].position);
                    isValid = distance >= kLeastDistance * kLeastDistance;
                }
    return isValid;
}

void EERandomMap::FUN_0066b921()
{
    GE2DPoint from;
    GE2DPoint to;
    RandomMapUnitName name;
    U32 areaCount = mMap.areas.size();
    U32 unitCount = mMap.startUnits.size();
    U32 wallCount = mMap.walls.size();
    EEUnitClass *unitClass;
    float x;
    float y;
    U32 i;
    U32 j;

    for (i = 0; i < areaCount; i++) {
        if (mMap.areas[i].isNeutral)
            continue;
        RandomMapLandArea &area = mMap.areas[i];        // never used

        float areaX = mMap.areas[i].position.GetX();
        float areaY = mMap.areas[i].position.GetY();
        U32 player = mMap.areas[i].number;
        U32 mostCitizens = mPlayers->begin()[player]->mUnknowna6c;
        U32 citizens = 0;
        for (j = 0; j < unitCount; j++) {
            RandomMapUnit start = mMap.startUnits[j];
            name = mMap.units[start.unit];
            if (start.isAbsolute || (U32)name.id >= kUnitClassCount)
                continue;
            unitClass = EEUnitClass::DAT_009418a0[name.id];
            if (dynamic_cast<EEUCLandCitizen *>(unitClass) != NULL) {
                citizens++;
                if (citizens > mostCitizens)
                    unitClass = NULL;
            }
            if (unitClass == NULL)
                continue;
            if (!mMap.startUnits[j].isInRing) {
                x = start.x + areaX;
                y = start.y + areaY;
            } else {
                U32 tries = 0;
                x = 0.0f;
                y = 0.0f;
                for (; tries < mMap.maxLoopCount; tries++) {
                    float angle = mMap.random.Generate() * kUMTwoPi - 3.1415927f;
                    float distance = mMap.random.Generate() * (float)(start.y - start.x) + start.x;
                    x = UMCos(angle) * distance + areaX;
                    y = UMSin(angle) * distance + areaY;
                    S32 tileX = UMFloor(x);
                    S32 tileY = UMFloor(y);
                    RTSTile *tile = mGameMap->FUN_004039ac(tileX, tileY);
                    if (tile != NULL && !mGameMap->IsOnEdge(tileX, tileY) && unitClass->mCanEnter[tile->mTerrainType]
                        && RandomMapIsFree(mMap.valid, mMap.occupied, tileX, tileY, unitClass->GetField_194())
                        && !RandomMapIsNearEdge(mMap.valid, tileX, tileY, 1)) {
                        RandomMapOccupy(mMap.occupied, tileX, tileY, unitClass->mField_194);
                        x = tileX + 0.5f;
                        y = tileY + 0.5f;
                        break;
                    }
                }
                if (tries == mMap.maxLoopCount) {
                    x = -1.0f;
                    y = -1.0f;
                }
            }
            if (mGameMap->FUN_004039ac(UMFloor(x), UMFloor(y)) == NULL || mGameMap->IsOnEdge(UMFloor(x), UMFloor(y)))
                continue;
            EEUnit *unit = unitClass->FUN_0061e99b(mMap.startUnits[j].isWorlds ? mPlayers->begin()[0] : (*mPlayers)[player],
                                                   x, y, mGameMap, start.angle);
            if (unit == NULL)
                continue;
            if (unit->GetComplexUnit() != NULL) {
                unit->GetComplexUnit()->FUN_005eff65(true, false, false);
                if (unit->GetComplexUnit()->mUnknown338 != true)
                    unit->GetComplexUnit()->mUnknown338 = true;
            } else if (unit->GetResource() >= 2 && unit->GetResource() < 7 && unit->GetResourceAmount() > 0) {
                S32 texture;
                switch (unit->GetResource()) {
                case 2: texture = mMap.resourceTerrainTexture[kResourceBerry]; break;
                case 3: texture = mMap.resourceTerrainTexture[kResourceTree]; break;
                case 4: texture = mMap.resourceTerrainTexture[kResourceStone]; break;
                case 5: texture = mMap.resourceTerrainTexture[kResourceGold]; break;
                case 6: texture = mMap.resourceTerrainTexture[kResourceSteel]; break;
                default: continue;
                }
                if (texture != -1)
                    mGameMap->FUN_00512d13(UMFloor(x), UMFloor(y), texture);
            }
        }
        for (U32 k = 0; k < wallCount; k++) {
            name = mMap.units[mMap.walls[k].unit];
            if ((U32)name.id < kUnitClassCount) {
                unitClass = EEUnitClass::DAT_009418a0[name.id];
                if (unitClass != NULL && unitClass->mIsInSet9) {
                    from.SetX(UMFloor(areaX) + mMap.walls[k].fromX + 0.5f);
                    from.SetY(UMFloor(areaY) + mMap.walls[k].fromY + 0.5f);
                    to.SetX(UMFloor(areaX) + mMap.walls[k].toX + 0.5f);
                    to.SetY(UMFloor(areaY) + mMap.walls[k].toY + 0.5f);
                    FUN_0066c8ea(unitClass, from, to, (*mPlayers)[player]);
                }
            }
        }
    }
    for (j = 0; j < unitCount; j++) {
        RandomMapUnit start = mMap.startUnits[j];
        name = mMap.units[start.unit];
        if (start.isAbsolute != true || (U32)name.id >= kUnitClassCount)
            continue;
        unitClass = EEUnitClass::DAT_009418a0[name.id];
        if (unitClass == NULL)
            continue;
        x = start.x;
        y = start.y;
        if (mGameMap->GetTile(UMFloor(x), UMFloor(y)) == NULL || mGameMap->IsOnEdge(UMFloor(x), UMFloor(y)))
            continue;
        EEUnit *unit = unitClass->FUN_0061e99b(mPlayers->front(), x, y, mGameMap, start.angle);
        if (unit == NULL)
            continue;
        if (unit->GetComplexUnit() != NULL) {
            unit->GetComplexUnit()->FUN_005eff65(true, false, false);
            if (unit->GetComplexUnit()->mUnknown338 != true)
                unit->GetComplexUnit()->mUnknown338 = true;
        } else if (unit->GetResource() >= 2 && unit->GetResource() < 7 && unit->GetResourceAmount() > 0) {
            S32 texture;
            switch (unit->GetResource()) {
            case 2: texture = mMap.resourceTerrainTexture[kResourceBerry]; break;
            case 3: texture = mMap.resourceTerrainTexture[kResourceTree]; break;
            case 4: texture = mMap.resourceTerrainTexture[kResourceStone]; break;
            case 5: texture = mMap.resourceTerrainTexture[kResourceGold]; break;
            case 6: texture = mMap.resourceTerrainTexture[kResourceSteel]; break;
            default: continue;
            }
            if (texture != -1)
                mGameMap->FUN_00512d13(UMFloor(x), UMFloor(y), texture);
        }
    }
}

void EERandomMap::CreateRandomMap(U32 ownPlace, U32 generator, U32 seed, EEMap *map, GE3DPoint &location)
{
    U32 start = TMGetTime();

    SPEND(2, mMap.areas.size());
    FUN_0066f4a6(generator, map, seed);
    FUN_0066b434();
    if (ownPlace > 0) {
        location.SetX(mMap.areas[ownPlace - 1].position.GetX() + 0.5f);
        location.SetY(mMap.areas[ownPlace - 1].position.GetY() + 0.5f);
        location.SetZ(mGameMap->GetTile(UMFloorUnsigned(location.GetX()), UMFloorUnsigned(location.GetY()))->mHeight);
    } else {
        location.SetX((map->GetSize() + 1.0f) * 0.5f);
        location.SetY((map->GetSize() + 1.0f) * 0.5f);
        location.SetZ(mGameMap->GetTile(map->GetSize() / 2, map->GetSize() / 2)->mHeight);
    }
    ESDebugOut("EERandomMap::CreateRandomMap processing completed in %6.2f s\n", (TMGetTime() - start) * 0.001f);
}

void EERandomMap::FUN_0066c616()
{
    std::vector<bool> isInTeam;
    std::vector<RandomMapTeam> &teams = mMap.teams;
    RandomMapTeam team;

    mMap.teams.resize(0);
    isInTeam.resize(mPlayers->size());
    std::fill(isInTeam.begin(), isInTeam.end(), false);
    for (U32 i = 1; i < mPlayers->size(); i++) {
        if (!isInTeam.begin()[i]) {
            team.Clear();
            team.players.push_back(i);
            team.positions.push_back(GE2DPoint(0.0f, 0.0f));
            isInTeam[i] = true;
            for (U32 j = i + 1; j < mPlayers->size(); j++) {
                if (!isInTeam[j] && (*mPlayers)[i]->GetIsEnemy((*mPlayers)[j]->GetPlayerNumber()) == 0) {
                    team.Add(j);
                    isInTeam[j] = true;
                }
            }
            teams.push_back(team);
        }
    }
}

void EERandomMap::CreateValidMap()
{
    GETerrainMesh &mesh = mGameMap->GetTerrainMesh();
    U32 count = 0;

    for (U32 x = 0; x < mMap.size + 1; x++)
        for (U32 y = 0; y < mMap.size + 1; y++) {
            mMap.valid[x][y] = mesh.GetIsValidPoint(x, y);
            if (mMap.valid[x][y])
                count++;
        }
    ESDebugOut("EERandomMap::CreateValidMap %d valid tiles found\n", count);
}

void EERandomMap::FUN_0066c8ea(EEUnitClass *unitClass, const GE2DPoint &from, const GE2DPoint &to, EEPlayer *player)
{
    SPEND(3, mMap.areas.size());
    std::vector<GE2DPoint> points;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<S32> pieces;
    std::vector<EEComplexUnit *> walls;
    std::vector<U2DPoint<S32> > newTiles;
    U2DPoint<S32> at;
    EEComplexUnit *wall;
    U32 i;

    if (from != to) {
        from.InterpolateTo(to, 1.0f, points);
        for (i = 0; i < points.size(); i++)
            tiles.push_back(U2DPoint<S32>(points[i]));
        FUN_0062f9e9(tiles);
    } else
        tiles.push_back(U2DPoint<S32>(from));
    FUN_00637a43(tiles);
    for (i = 0; i < tiles.size(); i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();
        EEMap *map = mGameMap;
        RTSTile *ground = map->FUN_004039ac(x, y);
        if (ground == NULL || ground->mTerrainType == kTerrainCliff || mGameMap->IsOnEdge(x, y)) {
            tiles.erase(tiles.begin() + i);
            i--;
        }
    }
    FUN_00636cdc(tiles, pieces, mGameMap);
    for (i = 0; i < tiles.size(); i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();
        RTSTile *ground = mGameMap->FUN_004039ac(x, y);
        if (ground == NULL)
            continue;
        if (ground->mFirstUnit == NULL && !ground->GetIsFlat()) {
            wall = unitClass->FUN_0061e7ba(player, x, y, mGameMap, 3.1415927f)->GetComplexUnit();
            wall->FUN_005eff65(true, false, false);
            mGameMap->FUN_004039ac(x, y);
            U2DPoint<S32> at;
            at.SetXY(x, y);
            newTiles.push_back(at);
            S32 steepness = mGameMap->FUN_00517c10(x, y);
            FUN_00638628(wall, pieces[i], steepness);
        } else if (ground->mFirstUnit != NULL) {
            EEUnit *unit = (EEUnit *)ground->mFirstUnit->mUnit;
            wall = unit->GetComplexUnit();
            if (unit->GetPlayer() == player && unit->GetClass()->GetField_224() == kWallKind && wall != NULL
                && wall->mAnimation != 11)
                walls.push_back(wall);
        }
    }
    FUN_0062e73b(walls, newTiles, player, mGameMap);
}

S32 EERandomMap::FUN_0066cc8c()
{
    S32 result = keseOK;
    if (mMap.filterHeightMap)
        result = mFilterHeightMap(mMap);
    return result;
}

void EERandomMap::FUN_0066cca2()
{
    float range = (KEPT)(mMap.maxIntElevation - mMap.minIntElevation);
    float lowest = (KEPT)mMap.minIntElevation;
    float slope = mGameMap->GetMaximumSlope();
    float seaLevel = -(lowest / range);

    for (S32 x = 0; x < (S32)mMap.size; x++) {
        for (S32 y = 0; y < (S32)mMap.size; y++) {
            if (mMap.valid[x][y]) {
                float height = mMap.heights[x][y];
                float mean = 0.0f;
                S32 count = 0;
                float least;
                float greatest;
                FUN_0066f521(x - 1, y - 1, mean, count, least, greatest);
                FUN_0066f521(x - 1, y, mean, count, least, greatest);
                FUN_0066f521(x - 1, y + 1, mean, count, least, greatest);
                FUN_0066f521(x, y - 1, mean, count, least, greatest);
                FUN_0066f521(x, y + 1, mean, count, least, greatest);
                FUN_0066f521(x + 1, y - 1, mean, count, least, greatest);
                FUN_0066f521(x + 1, y, mean, count, least, greatest);
                FUN_0066f521(x + 1, y + 1, mean, count, least, greatest);
                mean = mean / count;
                if (UMAbs((height * range + lowest) * slope - (mean * range + lowest) * slope)
                    >= slope * mMap.heightMapSmoothness)
                    mMap.heights[x][y] = mean;
#ifdef PORT
                if (mMap.isSpaceMap) {
                    if (height * range + lowest < 0.0f && mMap.IsSpace(x, y))
                        mMap.heights[x][y] = seaLevel;
                    continue;
                }
#endif
                // the map's edges stay above water
                if (mGameMap->FUN_004039ac(x, y) == NULL || mGameMap->FUN_004039ac(x - 1, y) == NULL
                    || mGameMap->GetTile(x - 1, y - 1) == NULL || mGameMap->GetTile(x, y - 1) == NULL)
                    if (mMap.heights[x][y] < seaLevel)
                        mMap.heights[x][y] = seaLevel;
            }
        }
    }
    // a tile's corners are in the water or above it, not both
    for (S32 i = 0; i < (S32)mMap.size; i++) {
        for (S32 j = 0; j < (S32)mMap.size; j++) {
            if (mMap.valid[i][j] && mGameMap->FUN_004039ac(i, j) != NULL) {
                bool isLow = false;
                bool isHigh = false;
                float height;
                height = mMap.heights[i][j];
                if (height > seaLevel)
                    isHigh = true;
                else if (height < seaLevel + SAME_HEIGHT)
                    isLow = true;
                height = mMap.heights[i][j + 1];
                if (height > seaLevel)
                    isHigh = true;
                else if (height < seaLevel + SAME_HEIGHT)
                    isLow = true;
                height = mMap.heights[i + 1][j];
                if (height > seaLevel)
                    isHigh = true;
                else if (height < seaLevel + SAME_HEIGHT)
                    isLow = true;
                height = mMap.heights[i + 1][j + 1];
                if (height > seaLevel)
                    isHigh = true;
                else if (height < seaLevel + SAME_HEIGHT)
                    isLow = true;
                if (isHigh && isLow) {
                    if (mMap.heights[i][j] < seaLevel)
                        mMap.heights[i][j] = seaLevel;
                    if (mMap.heights[i][j + 1] < seaLevel)
                        mMap.heights[i][j + 1] = seaLevel;
                    if (mMap.heights[i + 1][j] < seaLevel)
                        mMap.heights[i + 1][j] = seaLevel;
                    if (mMap.heights[i + 1][j + 1] < seaLevel)
                        mMap.heights[i + 1][j + 1] = seaLevel;
                }
            }
        }
    }
}

S32 FUN_0066d402(const EEGameOptions &options, const std::vector<EEPlayer *> &players, U32 ownPlace,
                 const UWideString &script, U32 seed, EEMap *map, GE3DPoint &location)
{
    PIMModule *module;
    U32 tries = 0;
    U32 theGeneratorIndex;
    S32 width;
    S32 height;
    S32 result;

    options.FUN_00524e1f(width, height);
    U32 i = 0;
    for (; theGeneratorIndex = i, i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (EERandomMap::sRandomMapGenerators[i].mFile.EqualsIgnoreCase(script))
            break;
    if (!(theGeneratorIndex < EERandomMap::sRandomMapGenerators.size()))
        ESVerify(EE_FILE, 0x4d3, "theGeneratorIndex < EERandomMap::sRandomMapGenerators.size()");
    result = PIMModule::GetFirstModule(EERandomMap::DAT_00943538, kPluginRandomMap, module);
    while (result == keseOK) {
        EERandomMapGenerator &generator = EERandomMap::sRandomMapGenerators[i];
        if (generator.mPlugin.EqualsIgnoreCase(module->GetName())) {
            bool isValid;
            do {
                EERandomMap *randomMap = new EERandomMap(module, options, players);
                randomMap->CreateRandomMap(ownPlace, theGeneratorIndex, seed, map, location);
                isValid = FUN_0066b631(randomMap->mMap, map);
                seed = randomMap->mMap.randomIntegers.Generate(0, kLargestSeed);
                tries++;
                delete randomMap;
#ifdef PORT
            } while (!isValid && tries <= kMaxTries * 10);
#else
            } while (!isValid && tries <= kMaxTries);
#endif
            ESDebugOut("!Playable random map created after %d attempts.\n", tries);
            module->Unload();
            break;
        }
        result = PIMModule::GetNextModule(module);
    }
    return result;
}

U32 FUN_0066d5bc()
{
    return EERandomMap::sRandomMapGenerators.size();
}

const UWideString &FUN_0066d5d7(U32 index)
{
    return EERandomMap::sRandomMapGenerators[index].mName;
}

const UWideString &FUN_0066d5e9(const UWideString &file)
{
    U32 i = 0;
    for (; i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (file == EERandomMap::sRandomMapGenerators[i].mFile)
            break;
    if (i < EERandomMap::sRandomMapGenerators.size())
        return EERandomMap::sRandomMapGenerators[i].mName;
    return file;
}

const UWideString &FUN_0066d650(U32 index)
{
    return EERandomMap::sRandomMapGenerators[index].mFile;
}

S32 FUN_0066d65e(const UWideString &name, U32 &index)
{
    S32 result = kErrorNotFound;
    for (U32 i = 0; i < EERandomMap::sRandomMapGenerators.size(); i++)
        if (name == EERandomMap::sRandomMapGenerators[i].mFile) {
            result = keseOK;
            index = i;
            break;
        }
    return result;
}

// for the sort by what the player reads
struct EERandomMapGeneratorSorter {         // (our name)
    bool operator()(const EERandomMapGenerator &left, const EERandomMapGenerator &right) const
    {
        return left.mName < right.mName;
    }
};

S32 EERandomMap::Initialize(const FSFileSpec &directory)
{
    std::vector<UString> theValidPlugIns;
    FSFileSpec scripts;
    FSFileSpec file;
    std::vector<UString> tokens;
    UString quote("\"");
    UString separators(" \t\n,");
    UString brackets("()");
    UString line(0x400);
    UString name;
    EERandomMapGenerator generator;
    PIMModule *module;
    char text[0x400];
    S32 result;

    sRandomMapGenerators.clear();
    DAT_00943538 = directory;
    result = PIMModule::GetFirstModule(directory, kPluginRandomMap, module);
    while (result == keseOK) {
        theValidPlugIns.push_back(module->GetName());
        ESDebugOut("EERandomMap::Initialize: %s random map generator detected.\n", (const char *)module->GetName());
        module->Unload();
        result = PIMModule::GetNextModule(module);
    }
    if (!(theValidPlugIns.size() > 0))
        ESVerify(EE_FILE, 0x5ba, "theValidPlugIns.size() > 0");
    scripts.SetVolume(gStartupVolume);
    scripts.SetDirectory(gStartupDirectory + DIRECTORY_SCRIPTS);
    result = scripts.GetFirstFile("*.rmv", file);
    while (result == keseOK) {
        if (file.FOpen("r") == keseOK) {
            FILE *stream = file;
            bool hasName = false;
            bool hasGenerator = false;
            bool isAtEnd;
            S32 string = 0;
            do {
                isAtEnd = fgets(text, sizeof(text), stream) == NULL;
                if (!isAtEnd) {
                    line = text;
                    line.Tokenize(quote, tokens);
                    if (tokens.size() >= 2
                        && tokens[0].GetSubstring(0, sUseMapGenerator.GetLength()) == sUseMapGenerator) {
                        name = file.GetFile();
                        name.ToLower();
                        generator.mFile = file.GetFile().GetSubstring(0, name.FindBackwards(".rmv", (U32)-1));
                        generator.mPlugin = tokens[1];
                        hasGenerator = true;
                    }
                    line.NestedTokenize(separators, brackets, tokens);
                    if (tokens.size() >= 2
                        && tokens[0].GetSubstring(0, sStringTableID.GetLength()) == sStringTableID) {
                        sscanf(tokens[1], "%d", &string);
                        hasName = true;
                    }
                }
            } while (!isAtEnd);
            file.Close();
            if (hasGenerator
                && std::find(theValidPlugIns.begin(), theValidPlugIns.end(), generator.mPlugin) != theValidPlugIns.end()) {
                if (!hasName || gResource->GetString(string, generator.mName) != keseOK)
                    generator.mName = generator.mFile;
                sRandomMapGenerators.push_back(generator);
            }
        }
        result = scripts.GetNextFile(file);
    }
#ifdef PORT
    if (IsConquest())
        for (U32 i = 0; i < kPlanetsScriptCount; i++) {
            generator.mFile = kPlanetsScripts[i].mName;
            generator.mName = kPlanetsScripts[i].mName;
            generator.mPlugin = "Default";
            sRandomMapGenerators.push_back(generator);
        }
#endif
    if (!(EERandomMap::sRandomMapGenerators.size() > 0))
        ESVerify(EE_FILE, 0x60b, "EERandomMap::sRandomMapGenerators.size() > 0");
    std::sort(sRandomMapGenerators.begin(), sRandomMapGenerators.end(), EERandomMapGeneratorSorter());
    return keseOK;
}

void EERandomMap::FUN_0066dc35(U32 seed)
{
    std::vector<UString> tokens;
    UString separators(" ");
    UString unitText;
    UString text;
    RandomMapTerrainName cliffs;
    RandomMapTextureName terrain;
    RandomMapUnitName unit;
    U32 i;
    U32 j;

    mMap.seed = seed;
    mMap.random.SetSeed(seed);
    mMap.randomIntegers.SetSeed(seed);
    mMap.width = mGameMap->mPlayableHeight * 2;
    mMap.height = mGameMap->mPlayableWidth * 2;
    mMap.scripts.SetVolume(gStartupVolume);
    mMap.scripts.SetDirectory(gStartupDirectory + DIRECTORY_SCRIPTS);
    mMap.validTiles = mGameMap->FUN_00513ae5();
    mMap.flatClumps.resize(0);
    mMap.playerCount = mPlayers->size() - 1;
    mMap.startEpoch = mOptions->mStartingEpoch;
    U32 size = mGameMap->mPlayableHeight;
    if (size <= 42)
        mMap.mapSize = 0;
    else if (size <= 58)
        mMap.mapSize = 1;
    else if (size <= 75)
        mMap.mapSize = 2;
    else if (size <= 105)
        mMap.mapSize = 3;
    else if (size <= 160)
        mMap.mapSize = 4;
    else if (size <= 220)
        mMap.mapSize = 5;
#ifdef PORT
    else                            // the scripts only know these
        mMap.mapSize = 5;
#else
    else
        ESVerify(EE_FILE, 0x65e, "false");
#endif

    // the names, without their spaces
    for (i = 0; i < kUnitClassCount; i++) {
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];
        if (unitClass != NULL && unitClass->mInGame) {
            unitClass->mName.Tokenize(separators, tokens);
            if (tokens.size() > 0) {
                unitText = tokens[0];
                for (j = 1; j < tokens.size(); j++)
                    unitText += tokens[j];
                unit.name = unitText;
                unit.id = i;
                unit.size = unitClass->mField_194 <= 1 ? 1 : unitClass->mField_194;
                mMap.units.push_back(unit);
            }
        }
    }
    mMap.startUnits.clear();
    mMap.textureNames.clear();
    for (i = 0; i < EETerrainTable::GetCount(); i++) {
        EETerrainTable *table = EETerrainTable::FUN_004d5d21(i);
        if (table != NULL) {
            table->mName.Tokenize(separators, tokens);
            if (tokens.size() > 0) {
                text = tokens[0];
                for (j = 1; j < tokens.size(); j++)
                    text += tokens[j];
                terrain.name = text;
                terrain.id = i;
                mMap.textureNames.push_back(terrain);
            }
        }
    }
    mMap.terrainNames.clear();
    for (i = 0; i < EECliffTerrainTable::FUN_00513b94(); i++) {
        EECliffTerrainTable *table = EECliffTerrainTable::GetRow(i);
        if (table != NULL) {
            table->mName.Tokenize(separators, tokens);
            if (tokens.size() > 0) {
                text = tokens[0];
                for (j = 1; j < tokens.size(); j++)
                    text += tokens[j];
                cliffs.name = text;
                cliffs.id = i;
                mMap.terrainNames.push_back(cliffs);
            }
        }
    }
}

void EERandomMap::FUN_0066e07e()
{
    U32 size = mGameMap->mPlayableHeight * 2;
    U32 i;
    U32 j;

    SPEND(1, mMap.areas.size());
    if ((U32)(mGameMap->mPlayableWidth * 2) > size)
        size = mGameMap->mPlayableWidth * 2;
    if (size < 64)
        mMap.size = 64;
    else if (size < 128)
        mMap.size = 128;
    else if (size < 256)
        mMap.size = 256;
    else if (size < 512)
        mMap.size = 512;
    else if (size < 1024)
        mMap.size = 1024;
#ifdef PORT
    else
        mMap.size = 2048;
#endif
    mMap.occupied.resize(mMap.size + 1);
    mMap.land.resize(mMap.size + 1);
    mMap.heights.resize(mMap.size + 1);
    mMap.flat.resize(mMap.size + 1);
    mMap.valid.resize(mMap.size + 1);
    for (i = 0; i < mMap.size + 1; i++) {
        mMap.occupied[i].resize(mMap.size + 1);
        mMap.land[i].resize(mMap.size + 1);
        mMap.heights[i].resize(mMap.size + 1);
        mMap.flat[i].resize(mMap.size + 1);
        mMap.valid[i].resize(mMap.size + 1);
    }
    for (i = 0; i < mMap.size + 1; i++)
        for (j = 0; j < mMap.size + 1; j++) {
            mMap.occupied[i][j] = false;
            mMap.land[i][j] = 0;
            mMap.heights[i][j] = mMap.initialElevation;
            mMap.flat[i][j] = false;
            mMap.valid[i][j] = false;
        }

    KEPT greatest = UMAbs(mMap.start.GetLeft());
    float side = UMAbs(mMap.start.GetRight());
    if (side > greatest)
        greatest = side;
    side = UMAbs(mMap.start.GetBottom());
    if (side > greatest)
        greatest = side;
    side = UMAbs(mMap.start.GetTop());
    if (side > greatest)
        greatest = side;
    float mapSize = (KEPT)mGameMap->GetSize();
    KEPT radius = (mapSize - greatest) * 0.35355338f;
    mMap.playerRing.center = GE2DPoint(mapSize * 0.5f, mapSize * 0.5f);
    mMap.playerRing.inner = radius * mMap.playerInnerRadius;
    mMap.playerRing.outer = radius * mMap.playerOuterRadius;
    mMap.neutralRing.center = GE2DPoint(mGameMap->GetSize() * 0.5f, mGameMap->GetSize() * 0.5f);
    mMap.neutralRing.inner = radius * mMap.neutralInnerRadius;
    mMap.neutralRing.outer = radius * mMap.neutralOuterRadius;
#ifdef PORT
    mMap.mapRadius = mapSize * 0.5f;
    mMap.moonRing.center = mMap.playerRing.center;
    mMap.moonRing.inner = (mMap.mapRadius - mMap.playerRing.outer) * 0.5f + mMap.playerRing.outer;
    mMap.moonRing.outer = mMap.mapRadius;
#endif
}

void EERandomMap::FUN_0066e482()
{
    GE2DPoint first;
    GE2DPoint second;
    RandomMapUnitName name;
    U32 areaCount = mMap.areas.size();
    U32 unitCount = mMap.startUnits.size();
    U32 wallCount = mMap.walls.size();
    float x;
    float y;

    for (U32 i = 0; i < areaCount; i++) {
        if (mMap.areas[i].isNeutral)
            continue;
        x = mMap.areas[i].position.GetX();
        y = mMap.areas[i].position.GetY();
        for (U32 j = 0; j < unitCount; j++) {
            RandomMapUnit start = mMap.startUnits[j];
            name = mMap.units[start.unit];
            RandomMapOccupy(mMap.occupied, UMFloor(start.x + x), UMFloor(start.y + y), name.size);
        }
        for (U32 k = 0; k < wallCount; k++) {
            first.SetX(mMap.walls[k].fromX + x + 0.5f);
            first.SetY(mMap.walls[k].fromY + y + 0.5f);
            second.SetX(mMap.walls.begin()[k].toX + x + 0.5f);
            second.SetY(mMap.walls[k].toY + y + 0.5f);
            FUN_0066e88b(first, second);
        }
    }
    for (x = 0.0f; x < (KEPT)mMap.size; x += 1.0f)
        for (y = 0.0f; y < (KEPT)mMap.size; y += 1.0f) {
            RTSTile *tile = mGameMap->GetTile(UMFloor(x), UMFloor(y));
            if (tile != NULL && tile->mTerrainType == kTerrainCliff)
                mMap.occupied[UMFloor(x)][UMFloor(y)] = true;
        }
}

void EERandomMap::FUN_0066e88b(const GE2DPoint &from, const GE2DPoint &to)
{
    SPEND(2, mMap.areas.size());
    std::vector<GE2DPoint> points;
    std::vector<U2DPoint<S32> > tiles;
    U32 i;

    if (from != to) {
        from.InterpolateTo(to, 1.0f, points);
        for (i = 0; i < points.size(); i++)
            tiles.push_back(U2DPoint<S32>(points[i]));
        FUN_0062f9e9(tiles);
    } else
        tiles.push_back(U2DPoint<S32>(from));
    FUN_00637a43(tiles);
    for (i = 0; i < tiles.size(); i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();
        if (mGameMap->FUN_004039ac(x, y) != NULL) {
            mMap.land.begin()[x][y] = kNeutralOwner;
            mMap.occupied[x][y] = true;
        }
    }
}

void EERandomMap::FUN_0066ea64(U32 x, U32 y, EETerrainTable *terrain)
{
    SPEND(2, mMap.areas.size());
#ifdef PORT
    if (mMap.isSpaceMap && RandomMapIsNearEdge(mMap.valid, x, y, 3))
        return;
#endif
    if (terrain->GetObjectCount() > 0 && !mMap.occupied[x][y]) {
        S32 chance = terrain->mField_a4;
        if (mMap.random.Generate() <= chance * 0.01f && !RandomMapIsNearEdge(mMap.valid, x, y, 1)) {
            U32 index = mMap.randomIntegers.Generate(0, terrain->GetObjectCount() - 1);
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[terrain->GetObjectAt(index)];
            if (unitClass != NULL) {
                unitClass->FUN_0061e7ba((*mPlayers)[0], x, y, mGameMap, 0.0f);
                mMap.occupied[x][y] = true;
            }
        }
    }
}

#ifdef PORT
// The terrain region's number of a tile where there are several climates: Mars has the second of its script, a moon one
// of its own four from the eleventh on, a planet one by its owner (aoc:00687d37).
float EERandomMap::GetRegion(U32 x, U32 y, float value)
{
    S32 owner = mMap.land[x][y];
    U32 climate;

    if ((owner & kMoonOwner) != 0)
        climate = ((owner + 1) & 3) + 10;
    else if ((mMap.mapCharacteristics & kMarsMap) != 0)
        climate = 1;
    else if (mMap.climates != 0)
        climate = mMap.GetClimate(x, y);
    else
        return value;
    S32 number = URound(value * 100.0f);
    if (number < 0)
        number = 0;
    else if (number > 99)
        number = 99;
    return (number + climate * 100) * 0.01f;
}
#endif

void EERandomMap::PaintTiles()
{
    U2DFractal fractal(mMap.size, 0.0f, mMap.terrainChaos, mMap.seed);
    GETerrainMesh &mesh = mGameMap->GetTerrainMesh();
    U32 start = TMGetTime();
    U32 x;
    U32 y;
    float value;

    ESDebugOut("EERandomMap::PaintTiles begin of function\n");
    for (x = 0; x < mMap.size; x++) {
        for (y = 0; y < mMap.size; y++) {
            RTSTile *tile = mGameMap->FUN_004039ac(x, y);
            if (tile != NULL && tile->mHeight >= 0.0f) {
                U32 terrain = mMap.terrains.size();
                value = URound(fractal.GetValue(x, y) * 100.0f) * 0.01f;
#ifdef PORT
                if (tile->mTerrainType == kTerrainSpace)
                    continue;
                value = GetRegion(x, y, value);
#endif
                for (U32 i = 0; i < mMap.terrainRegions.size(); i++)
                    if (value >= mMap.terrainRegions[i].low && value <= mMap.terrainRegions[i].high) {
                        terrain = mMap.terrainRegions[i].terrain;
                        break;
                    }
                if (terrain == mMap.terrains.size() && mMap.terrainRegions.size() != 0)
                    terrain = mMap.terrainRegions[0].terrain;
                if (terrain < mMap.terrains.size()) {
                    float height = tile->mHeight;
                    float slope = mGameMap->GetMaximumSlope();
                    S32 texture = mMap.terrains[terrain].textures[RandomMapGetTexture(height / slope)];
                    if (EETerrainTable::FUN_004d5d21(texture) != NULL) {
                        mGameMap->FUN_00512d13(x, y, texture);
                        FUN_0066ea64(x, y, EETerrainTable::FUN_004d5d21(texture));
                    }
                }
            }
        }
    }
    for (x = 0; x < mMap.size; x++) {
        for (y = 0; y < mMap.size; y++) {
            RTSTile *tile = mGameMap->FUN_004039ac(x, y);
            if (tile != NULL && tile->mHeight < 0.0f) {
                U32 terrain = mMap.terrains.size();
                value = URound(fractal.GetValue(x, y) * 100.0f) * 0.01f;
                for (U32 i = 0; i < mMap.terrainRegions.size(); i++)
                    if (value >= mMap.terrainRegions[i].low && value <= mMap.terrainRegions[i].high) {
                        terrain = mMap.terrainRegions[i].terrain;
                        break;
                    }
                if (terrain == mMap.terrains.size() && mMap.terrainRegions.size() != 0)
                    terrain = mMap.terrainRegions[0].terrain;
                if (terrain < mMap.terrains.size()) {
                    float height = mesh.GetZ(x, y);
                    if (mesh.GetZ(x + 1, y) > height)
                        height = mesh.GetZ(x + 1, y);
                    if (mesh.GetZ(x, y + 1) > height)
                        height = mesh.GetZ(x, y + 1);
                    if (mesh.GetZ(x + 1, y + 1) > height)
                        height = mesh.GetZ(x + 1, y + 1);
                    if (height >= 0.0f)
                        height = -mGameMap->GetMaximumSlope();
                    float slope = mGameMap->GetMaximumSlope();
                    S32 texture = mMap.terrains[terrain].textures[RandomMapGetTexture(height / slope)];
                    if (EETerrainTable::FUN_004d5d21(texture) != NULL) {
                        mGameMap->FUN_00512d13(x, y, texture);
                        FUN_0066ea64(x, y, EETerrainTable::FUN_004d5d21(texture));
                    }
                }
            }
        }
    }
    ESDebugOut("EERandomMap::PaintTiles Processing completed in %6.2f s\n", (TMGetTime() - start) * 0.001f);
}

void EERandomMap::FUN_0066f0d5()
{
    SPEND(5, mMap.areas.size());
    TMGetTime();                                // for a measurement that isn't there any more
    for (std::vector<RandomMapResource>::iterator resource = mMap.resources.begin(); resource < mMap.resources.end();
         ++resource) {
        S32 texture = mMap.resourceTerrainTexture[resource->type];
        bool isAnimal = false;
        U32 unit;
        switch (resource->type) {
        case kResourceStone:
            unit = kUnitStone;
            break;
        case kResourceGold:
            unit = kUnitGold;
            break;
        case kResourceTree: {
            S32 tree = mMap.randomIntegers.Generate(0, mMap.forests[resource->kind].trees.size() - 1);
            unit = mMap.units[mMap.forests[resource->kind].trees[tree]].id;
            texture = mMap.forests[resource->kind].texture;
            break;
        }
        case kResourceBerry:
            unit = kUnitBerry;
            break;
        case kResourceAnimal:
            if (mMap.availableAnimals.size() > 0) {
                unit = mMap.units[mMap.availableAnimals[mMap.randomIntegers.Generate(
                                      0, mMap.availableAnimals.size() - 1)]].id;
                isAnimal = true;
            } else
                unit = 0;
            texture = -1;
            break;
        case kResourceFish:
            unit = kUnitFish;
            texture = -1;
            break;
        case kResourceSteel:
            unit = kUnitSteel;
            break;
        default:
            continue;
        }
        if (unit == 0 || unit >= kUnitClassCount)
            continue;
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[unit];
        RTSTile *tile = mGameMap->FUN_004039ac(UMFloor(resource->position.GetX()), UMFloor(resource->position.GetY()));
        if (unitClass != NULL && tile != NULL && tile->mTerrainType != kTerrainCliff) {
            if (!isAnimal)
                unitClass->FUN_0061e7ba((*mPlayers)[0], UMFloor(resource->position.GetX()),
                                        UMFloor(resource->position.GetY()), mGameMap, 3.1415927f);
            else {
                float yaw = mMap.random.Generate() * kUMTwoPi - 3.1415927f;
                unitClass->FUN_0061e7ba((*mPlayers)[0], UMFloor(resource->position.GetX()),
                                        UMFloor(resource->position.GetY()), mGameMap, yaw);
            }
#ifdef PORT
            if (tile->mTerrainType == kTerrainSpace
                || (mMap.land[UMFloor(resource->position.GetX())][UMFloor(resource->position.GetY())] & kMoonOwner) != 0)
                texture = -1;
#endif
            if (texture != -1)
                mGameMap->FUN_00512d13(UMFloor(resource->position.GetX()), UMFloor(resource->position.GetY()), texture);
        }
    }
    TMGetTime();
}

S32 EERandomMap::FUN_0066f4a6(U32 generator, EEMap *map, U32 seed)
{
    UString script;
    S32 result;

    mGameMap = map;
    FUN_0066dc35(seed);
    script = sRandomMapGenerators[generator].mFile;
    result = mSetRandomMapValues(mMap, script);
    if (result == keseOK) {
        FUN_0066e07e();
        CreateValidMap();
        FUN_0066c616();
    }
    return result;
}

void EERandomMap::FUN_0066f521(U32 x, U32 y, float &sum, S32 &count, float &least, float &greatest)
{
    if (x < mMap.size && y < mMap.size && mMap.valid[x][y]) {
        KEPT height = mMap.heights[x][y];
        sum += height;
        count++;
        if (count == 1) {
            least = height;
            greatest = height;
        } else {
            if (height < least)
                least = height;
            if (height > greatest)
                greatest = height;
        }
    }
}

void EERandomMap::FUN_0066f59d()
{
    GETerrainMesh &mesh = mGameMap->GetTerrainMesh();
    float range = (KEPT)(mMap.maxIntElevation - mMap.minIntElevation);
    float lowestLevel = (KEPT)mMap.minIntElevation;
    float slope = mGameMap->GetMaximumSlope();
    U32 size = mMap.width + 1;

#ifdef PORT
    S32 space = -1;                     // the row of dbterrain that is space
    if (mMap.isSpaceMap)
        for (U32 row = 0; row < EETerrainTable::GetCount() && space == -1; row++) {
            const EETerrainTable *table = EETerrainTable::FUN_004d5d21(row);
            if (table != NULL && table->mField_78 == kTerrainSpace)
                space = row;
        }
#endif
    EETerrainTypeTable::FUN_00513be7(EETerrainTable::FUN_004d5d21(mesh.GetGlobalWaterSetID())->mField_88);
    for (U32 x = 0; x < size; x++) {
        for (U32 y = 0; y < size; y++) {
            if (mesh.GetIsValidPoint(x, y)) {
                KEPT z = mMap.heights[x][y] * range + lowestLevel;
                if (z > (KEPT)mMap.maxIntElevation)
                    z = (KEPT)mMap.maxIntElevation;
                else if (z < (KEPT)mMap.minIntElevation)
                    z = (KEPT)mMap.minIntElevation;
                if (z > -0.25f && z < 0.0f)
                    z = 0.0f;
#ifdef PORT
                if (mMap.isSpaceMap && mMap.planets.empty() && z < 0.0f)
                    z = 0.0f;
#endif
                z = z * slope;
#ifdef PORT
                if (mMap.IsSpace(x, y)) {
                    mGameMap->GetTerrainMesh().SetZ(x, y, 0.0f);
                    if (space != -1 && mGameMap->FUN_004039ac(x, y) != NULL)
                        mGameMap->FUN_00512d13(x, y, space);
                    continue;
                }
#endif
                mGameMap->GetTerrainMesh().SetZ(x, y, z);
                if (z < 0.0f)
                    mesh.SetWaterColorSet(x, y);
            }
        }
    }
    for (U32 i = 0; i < size; i++) {
        for (U32 j = 0; j < size; j++) {
            if (mesh.GetIsValidPoint(i, j)) {
                mesh.ComputeVertexNormal(i, j);
                if (mesh.GetIsValidTile(i, j)) {
                    KEPT lowest = mesh.GetZ(i, j) < mesh.GetZ(i + 1, j) ? mesh.GetZ(i, j) : mesh.GetZ(i + 1, j);
                    lowest = lowest < mesh.GetZ(i, j + 1) ? lowest : mesh.GetZ(i, j + 1);
                    lowest = lowest < mesh.GetZ(i + 1, j + 1) ? lowest : mesh.GetZ(i + 1, j + 1);
                    mesh.SetIsWater(i, j, lowest < 0.0f);
                    mGameMap->GetTile(i, j)->mHeight = lowest;
                }
            }
        }
    }
    for (U32 m = 0; m < size; m++)
        for (U32 n = 0; n < size; n++)
            if (mesh.GetIsValidTile(m, n))
                mesh.ComputeShorelines(m, n);
}

S32 EERandomMap::FUN_0066f8c3()
{
    sRandomMapGenerators.clear();
    return keseOK;
}
