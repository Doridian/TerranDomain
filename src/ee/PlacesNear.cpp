#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Places near a square of tiles or away from enemies (UnitFunctions.h).
#include "UnitFunctions.h"
#include "../lle/GE3DLine.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "../common/Fixes.h"

#include <algorithm>
#include <math.h>

// Drops the tiles that aren't on the map or are on its edge
void FUN_00635aed(std::vector<U2DPoint<S32> > &tiles)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    for (U32 i = 0; i < tiles.size(); i++) {
        if (map->FUN_0040dd00(tiles[i]) == NULL || map->FUN_0063a412(tiles[i])) {
            tiles.erase(tiles.begin() + i);
            i--;
        }
    }
}

// The tiles so far around a square of size tiles whose lower corner is x, y, or that
// itself for 0. Those around a square of 1 and of 2 at 1 have an order that looks
// random: all others go around, the sides first and then the corners.
void FUN_00635b6e(S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > sides;
    std::vector<U2DPoint<S32> > corners;
    std::vector<U2DPoint<S32> > all;

    tiles.clear();
    if (distance > 0) {
        S32 width = size + distance * 2 - 2;

        FUN_00630c3b(x - distance + 1, y - distance + 1, width, sides);
        FUN_00631425(isPastWalls, x - distance + 1, y - distance + 1, width, corners);
        all.insert(all.end(), sides.begin(), sides.end());
        all.insert(all.end(), corners.begin(), corners.end());
        if (all.size() == 12) {
            tiles.push_back(all[4]);
            tiles.push_back(all[6]);
            tiles.push_back(all[10]);
            tiles.push_back(all[1]);
            tiles.push_back(all[3]);
            tiles.push_back(all[11]);
            tiles.push_back(all[7]);
            tiles.push_back(all[5]);
            tiles.push_back(all[9]);
            tiles.push_back(all[2]);
            tiles.push_back(all[0]);
            tiles.push_back(all[8]);
        } else if (all.size() == 8) {
            all.push_back(U2DPoint<S32>(x, y));
            tiles.push_back(all[8]);
            tiles.push_back(all[2]);
            tiles.push_back(all[6]);
            tiles.push_back(all[1]);
            tiles.push_back(all[7]);
            tiles.push_back(all[3]);
            tiles.push_back(all[5]);
            tiles.push_back(all[0]);
            tiles.push_back(all[4]);
        } else {
            tiles = all;
        }
    } else {
        tiles.push_back(U2DPoint<S32>(x, y));
    }
    FUN_00635aed(tiles);
}

bool FUN_0062e1cf(const GE3DPoint &from, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls,
                  bool isNearest, bool overWater, GETransformation &location, EEUnit *other)
{
    return FUN_0062e201(from, NULL, unitClass, x, y, size, distance, isPastWalls, false, isNearest, overWater, location,
                        other);
}

// The first place in the order of the tiles, further and further away. With
// isInside it can be on the square itself.
bool FUN_0062e201(const GE3DPoint &from, EEUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 most,
                  bool isPastWalls, bool isInside, bool isNearest, bool overWater, GETransformation &location,
                  EEUnit *other)
{
    std::vector<U2DPoint<S32> > unused;
    std::vector<U2DPoint<S32> > unusedToo;
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float yaw = 3.1415927f;
    float pitch = 0.0f;
    float roll = 0.0f;
    S32 nearestX = 0;
    S32 nearestY = 0;
    bool isSearching = true;

    if (unitClass == NULL)
        unitClass = unit->mClass;

    EEAIContinent *home = DAT_00917bc8.GetContinentAt(x, y);

    for (S32 distance = isInside ? 0 : 1; distance <= most; distance++) {
        tiles.clear();
        if (isNearest)
            FUN_0062c443(from, x, y, size, distance, isPastWalls, tiles);
        else
            FUN_00635b6e(x, y, size, distance, isPastWalls, tiles);

        U32 count = tiles.size();
        for (U32 i = 0; isSearching && i < count; i++) {
            S32 tileX = tiles[i].GetX();
            S32 tileY = tiles[i].GetY();
            RTSTile *tile = map->FUN_004039ac(tileX, tileY);
            EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tiles[i].GetX(), tiles[i].GetY());

            if (tile == NULL || !unitClass->mCanEnter[tile->mTerrainType] || map->IsOnEdge(tileX, tileY) || home == NULL
                || continent == NULL)
                continue;
            if (home != continent
                && (!((unitClass->mTerrain & kUnitOnWater) || overWater) || !DAT_00917bc8.IsConnected(home, continent)))
                continue;
            if (!isPastWalls && most > 1) {
                EEUnit *between;
                S32 wallX;
                S32 wallY;

                if (other != NULL) {
                    FUN_006310b7(other, tileX, tileY, &nearestX, &nearestY);
                } else {
                    nearestX = x;
                    nearestY = y;
                }
                if (FUN_00637d65(tileX, tileY, nearestX, nearestY, &between, &wallX, &wallY))
                    continue;
            }
            if (FUN_0062bfca((EEComplexUnit *)unit, unitClass, isInside ? tileX : x, isInside ? tileY : y, size, tileX, tileY, isInside,
                             &place))
                isSearching = false;
        }
        if (!isSearching)
            break;
    }

    if (!isSearching) {
        if (isNearest)
            yaw = FUN_0062d528(place, from);
        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(place, ground);
        location.SetX(ground.GetX());
        location.SetY(ground.GetY());
        location.SetZ(ground.GetZ());
        if (unitClass->mField_1c8)
            pitch = map->FUN_0051216a(location);
        if (unitClass->mField_1c9)
            roll = map->FUN_00512257(location);
        location.SetOrientationYPR(yaw, pitch, roll);
    }
    return !isSearching;
}

// by which way they are from a unit (our name). The first is put aside in memory: of two with the same yaw, one can be
// "less" than the other, and even than itself
struct YawFrom {
    YawFrom(EEComplexUnit *unit) : mUnit(unit) {}
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const { return (float)FUN_0062d5a4(mUnit, a) < FUN_0062d5a4(mUnit, b); }

    EEComplexUnit *mUnit;
};

// Where to flee to: between those two enemies in sight that leave the widest gap, so
// far out that the unit is out of their sight. The gap between the last and the
// first isn't looked at (docs/BUGS.md). If that isn't on the map, the other way from
// the first enemy. False without an enemy, or if it isn't on the map either.
bool FUN_00630466(EEComplexUnit *unit, GE2DPoint &location)
{
    GEVector apart(0.0f, 0.0f, 0.0f);
    GE3DPoint start(0.0f, 0.0f, 0.0f);
    GE3DPoint middle(0.0f, 0.0f, 0.0f);
    GE3DLine between;
    U32 widest = 0;
    std::vector<EEComplexUnit *> enemies;
    S32 sight = URound(unit->mUpgrade->mLineOfSight);
    bool isOnMap = false;

    FUN_0063133a(unit, enemies);
    if (enemies.size() > 0) {
        float yaw;

        if (enemies.size() > 1) {
            std::sort(enemies.begin(), enemies.end(), YawFrom(unit));

            float from = FUN_0062d5a4(unit, enemies[0]);
            float gap = FUN_0062d5a4(unit, enemies[1]) - from;
            for (U32 i = 1; i < enemies.size() - 1; i++) {
                float at = FUN_0062d5a4(unit, enemies[i]);
                KEPT next = FUN_0062d5a4(unit, enemies[i + 1]) - at;
                if (next > gap) {
                    gap = next;
                    widest = i;
                    from = at;
                }
            }
#ifdef PORT
            if (IsFixed(kFixUnitsFleeThroughTheWidestGap)) {        // the one from the last to the first, too
                float at = FUN_0062d5a4(unit, enemies.back());
                float next = FUN_0062d5a4(unit, enemies[0]) + 6.2831853f - at;

                if (next > gap) {
                    gap = next;
                    widest = enemies.size() - 1;
                    from = at;
                }
            }
#endif
            yaw = gap * 0.5f + from;
        } else {
            yaw = -FUN_0062d5a4(unit, enemies[0]);
        }

        GE2DPoint out;
        out.SetX(-UMSin(yaw));
        out.SetY(UMCos(yaw));
        EEComplexUnit *first = enemies[widest];
        EEComplexUnit *second = enemies[(widest + 1) % enemies.size()];

        if (first != second) {
            apart.SetX(second->mModel.GetLocation().GetX() - first->mModel.GetLocation().GetX());
            apart.SetY(second->mModel.GetLocation().GetY() - first->mModel.GetLocation().GetY());
            apart.SetZ(0.0f);
            if (apart.GetX() != 0.0f || apart.GetY() != 0.0f) {
                start.SetX(first->mModel.GetLocation().GetX());
                start.SetY(first->mModel.GetLocation().GetY());
                start.SetZ(first->mModel.GetLocation().GetZ());
                between.Define(start, apart);
                between.GetPointAt(0.5f, middle);

                KEPT wide = apart.GetMagnitudeSquared();
                KEPT away = (KEPT)((sight + 1) * (sight + 1));
                if (wide < away) {
                    KEPT distance = (KEPT)sqrt(away - wide);

                    out.SetX(out.GetX() * distance);
#ifdef PORT
                    // VC6 doesn't store this one
                    location.SetY(middle.GetY() + out.GetY() * distance);
                    location.SetX(middle.GetX() + out.GetX());
#else
                    out.SetY(out.GetY() * distance);
                    location.SetX(middle.GetX() + out.GetX());
                    location.SetY(middle.GetY() + out.GetY());
#endif
                } else {
                    location.SetX(middle.GetX());
                    location.SetY(middle.GetY());
                }
                isOnMap = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(location.GetX()), UMFloor(location.GetY()))
                    != NULL;
            }
        }
        if (!isOnMap) {
            S32 direction = FUN_00637ab9(FUN_0045049e(unit, enemies[0]), 4, true);
            float distance = unit->mUpgrade->mLineOfSight > 0.0f ? unit->mUpgrade->mLineOfSight * 0.5f : 1.0f;

            FUN_00632f73(GE2DPoint((KEPT)unit->mTileX, (KEPT)unit->mTileY), location, direction, URound(distance));
            isOnMap = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(location.GetX()), UMFloor(location.GetY())) != NULL;
        }
    }
    return isOnMap;
}
