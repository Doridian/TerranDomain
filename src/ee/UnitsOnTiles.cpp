#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Units and the tiles they are on (UnitFunctions.h): which those are, who is sent
// off them, and how far others are to go.
#include "UnitFunctions.h"
#include "../common/Fixes.h"
#include "../lle/GE3DLine.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEAIPathArea.h"
#include "EEAIPathGoalModifiers.h"
#include "EEAIPathSubSector.h"
#include "EEAutoPathRequest.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "Passable.h"
#include "UnitAIWords.h"

#define LESSER(first, second) ((first) < (second) ? (first) : (second))
#define GREATER(first, second) ((first) > (second) ? (first) : (second))

const S32 kFamily17 = 17;                               // these go away only if they can attack

void FUN_0063305a(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles, float more)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint oneEnd(0.0f, 0.0f, 0.0f);
    GE3DPoint otherEnd(0.0f, 0.0f, 0.0f);
    GEVector along(0.0f, 0.0f, 0.0f);
    GE3DLine line;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    EEComplexUnit *complexUnit = unit->mComplexUnit;

    if (unit->mTileX == kOffTheMap || unit->mTileY == kOffTheMap)
        return;
    if (unit->mClass->mField_194 > 1) {
        FUN_00635629(unit, tiles);
    } else if (complexUnit != NULL && (unit->mClass->mTerrain & kUnitOnWater)) {
        // a ship is a line
        complexUnit->mModel.GetLocation().Apply(ahead, along);
        along.Normalize();

        KEPT length = unit->mClass->GetInnerCollisionSphere() + more;
        along.SetX(length * along.GetX());
        along.SetY(length * along.GetY());
        along.SetZ(length * along.GetZ());
        unit->FUN_00616b0c(location);
        line.Define(location, along);
        line.GetPointAt(0.5f, oneEnd);
        line.GetPointAt(-0.5f, otherEnd);
        FUN_0063379d(UMFloor(oneEnd.GetX()), UMFloor(oneEnd.GetY()), UMFloor(otherEnd.GetX()), UMFloor(otherEnd.GetY()),
                     tiles, true, false);
    } else {
        unit->FUN_00616b0c(location);
        FUN_00635288(location, unit->mClass->GetInnerCollisionSphere() + more, tiles);
    }
}

// Those around it on which nobody stands that would be in the way, workers excepted
void FUN_00636734(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > around;
    std::vector<U2DPoint<S32> > corners;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (map == NULL)
        return;
    FUN_00630c3b(unit->mTileX - 1, unit->mTileY - 1, unit->mClass->mField_194 + 2, around);
    FUN_00631425(false, unit->mTileX - 1, unit->mTileY - 1, unit->mClass->mField_194 + 2, corners);
    around.insert(around.begin(), corners.begin(), corners.end());
    for (U32 i = 0; i < around.size(); i++) {
        RTSTile *tile = map->FUN_004039ac(around[i].GetX(), around[i].GetY());

        if (tile == NULL)
            continue;
        RTSTUnitList *at = tile->mFirstUnit;
        if (at == NULL) {
            tiles.push_back(around[i]);
        } else {
            bool isFree = true;

            for (; at != NULL && isFree; at = at->mNext) {
                EEUnit *other = (EEUnit *)at->mUnit;
                if (other != NULL && other->mClass->mClassType != kClassLandCitizen
                    && other->mClass->mClassType != kClassNavalCitizen
                    && (!other->FUN_006167c7(unit->mComplexUnit) || other->FUN_005f3487()))
                    isFree = false;
            }
            if (isFree)
                tiles.push_back(around[i]);
        }
    }
}

// Takes it from the lists of all its tiles, its own first
void FUN_0063797d(EEUnit *building)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = building->mClass->mField_194;
    S32 x = building->mTileX;
    S32 y = building->mTileY;
    S32 right = x + size;
    S32 top = size + y;
    RTSTile *tile = map->GetTile(x, y);

    if (tile != NULL)
        tile->FUN_00519fc1(building);
    for (S32 i = x; i < right; i++) {
        for (S32 j = y; j < top; j++) {
            if (i != x || j != y) {
                tile = map->GetTile(i, j);
                if (tile != NULL)
                    tile->FUN_00519fc1(building);
            }
        }
    }
}

void FUN_0063854f(const GETransformation &location, EEComplexUnit *unit, S32 &x, S32 &y)
{
    GE3DPoint point(0.0f, 0.0f, 0.0f);

    x = UMFloor(location.GetX());
    y = UMFloor(location.GetY());
    if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL) {
        unit->FUN_005f043b(location, true);
    } else {
        point.SetX(location.GetX());
        point.SetY(location.GetY());
        point.SetZ(location.GetZ());
        EEWorld::DAT_00918300.GetMap()->FUN_005185ca(point, x, y);
        const_cast<GETransformation &>(unit->mModel.GetLocation()) = location;
        unit->FUN_00616f9d(x, y, true);
    }
}

// Those of the player and his allies that have nothing to do, or wait while they
// gather, and with isAll everyone; what flies stays
void FUN_0063892e(EEUnit *building, EEUnitClass *unitClass, RTSPlayer *player, const U2DPoint<S32> &tile, bool isAll)
{
    std::vector<U2DPoint<S32> > tiles;
    U32 i;

    if (building != NULL) {
        FUN_00635629(building, tiles);
    } else {
        S32 field_194 = unitClass->mField_194;
        S32 size = field_194;
        S32 left = tile.GetX() - UMFloorUnsigned(size * 0.5f);
        S32 bottom = tile.GetY() - UMFloorUnsigned(size * 0.5f);

        for (S32 x = left; x < left + size; x++)
            for (S32 y = bottom; y < bottom + size; y++)
                tiles.push_back(U2DPoint<S32>(x, y));
    }

    for (i = 0; i < tiles.size(); ++i) {
#ifdef PORT
        if (IsFixed(kFixBuildingsEndAtTheMapsEdge)
            && EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles[i].GetX(), tiles[i].GetY()) == NULL)
            continue;
#endif

        for (RTSTUnitList *at = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles[i].GetX(), tiles[i].GetY())->mFirstUnit;
             at != NULL; at = at->mNext) {
            EEUnit *other = (EEUnit *)at->mUnit;
            if (other == NULL)
                continue;
            EEComplexUnit *unit = other->GetComplexUnit();
            if (unit == NULL || unit->FUN_005f3487())
                continue;
            if ((unit->GetClass()->mFamily != kFamily17 || unit->mUpgrade->GetAttack() != 0.0f) && !isAll
                && ((other->GetPlayer() != player && ((EEPlayer *)player)->IsEnemy(other->GetPlayer()))
                    || (unit->GetState() != kStateIdle && unit->GetState() != kStateWaitForOpenPosition
                        && unit->GetState() != kStateGatherResource)))
                continue;
            if (!unit->mClass->mField_a8 || unit->mModel.GetLocation().GetZ() <= unit->mTile->GetHeight())
                unit->FUN_005ed8c3((EEPlayer *)player, unitClass, tiles[i].GetX(), tiles[i].GetY(), isAll);
        }
    }
}

// The search stays in a rectangle around both ends, by half of its longer side
// larger. What comes out is not the way's length but how far the ends are apart.
KEPT FUN_00635924(EEComplexUnit *unit, const U2DPoint<S32> &tile, S32 most, bool isPastWalls)
{
    U2DPoint<S32> &goal = const_cast<U2DPoint<S32> &>(tile);    // it's set to -1, -1 without a way
    std::vector<U2DPoint<S32> > way;
    U2DPoint<S32> from(unit->mTileX, unit->mTileY);
    U2DPoint<S32> to(goal);
    U2DRectangle<S32> bounds;
    float result = 10000.0f;
    EEAIBoundedPathGoalModifierBase *modifier = isPastWalls ? new EEAIBPGModifierWallsDoNotBlock : NULL;

    bounds.SetTopLeft(from);
    bounds.SetBottomRight(from);
    bounds.Extend(to);

    S32 margin = GREATER(GREATER(bounds.GetWidth(), bounds.GetHeight()) / 2, 1);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bounds.SetTop(GREATER(bounds.GetTop() - margin, 0));
    bounds.SetLeft(GREATER(bounds.GetLeft() - margin, 0));
    bounds.SetBottom(LESSER(bounds.GetBottom() + margin, map->GetSize() - 1));
    bounds.SetRight(LESSER(bounds.GetRight() + margin, map->GetSize() - 1));
    DAT_00917d00.FUN_004a189c(unit, map, from, to, bounds, way, 11, (U32)most > 50 ? 50 : most, modifier, NULL);
    if (way.size() > 0 && way[0] == to) {
        goal = way[0];
        result = (KEPT)goal.FUN_00489d4c(from);
    } else {
        goal.SetX(-1);
        goal.SetY(-1);
    }
    if (modifier != NULL)
        modifier->Dereference();
    return result;
}

// Whether a way leads from one to the other, by the graph of the path finding; or
// so near that it's in the unit's range. from gets the place to go on from: the
// target's subsector's middle, or the tile of the last subsector on the way that's
// nearest to the target.
bool FUN_0062a522(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &from, bool isInReachEnough, S32 limit)
{
    Passable_0061e60c passable;
    U2DPoint<S32> start(unit->mTileX, unit->mTileY);
    U2DPoint<S32> end(target->mTileX, target->mTileY);
    EEAIPathSubSector *here = DAT_00917bc8.FUN_0042c52f(unit->mTileX, unit->mTileY);
    EEAIPathSubSector *there = DAT_00917bc8.FUN_0042c52f(target->mTileX, target->mTileY);
    EEUnitClass *unitClass = unit->mClass;
    bool result = false;

    from.SetXY(0, 0);
    if (unitClass->mSpeed == 0.0f || !(unitClass->mTerrain & (kUnitOnLand | kUnitOnWater)) || here == there || here == NULL
        || there == NULL)
        return true;
    if (unit->mUnknown1d8 != NULL || target->mUnknown1d8 != NULL)
        return false;

    S32 most;
    if (limit > 0 && limit <= 25)
        most = limit;
    else
        most = unit->FUN_00406d5e(target) > 64.0f ? 25 : 10;
    unitClass->FUN_0061e60c(unit, passable);

    EEAutoPathRequest *request = DAT_00917d00.FUN_004a15e7(unit->GetPlayer()->GetPlayerNumber(), start, end, passable, 1,
                                                           most, NULL, true);
    if (request == NULL)
        return false;
    if (request->mIsDone && request->mWay.size() > 0) {
        const U2DPoint<S32> &last = request->mWay.back();
        EEAIPathSubSector *reached = DAT_00917bc8.FUN_0042c52f(last.GetX(), last.GetY());

        if (reached != NULL) {
            result = reached == there;
            from = there->mCenter;
            if (!result) {
                if (there->mKind == kPathAreaWall || there->mKind == kPathAreaGate || there->mKind == kPathAreaBuilding) {
                    result = reached->FUN_0041e7c3(there);
                    if (result)
                        result = there->FUN_0042eae8(reached, passable);
                }
                if (!result && !unit->mClass->mField_3b0) {
                    float range = unit->mUpgrade->mRange * unit->mUpgrade->mRange;

                    result = end.DistanceToSquared(reached->mCenter) <= range;
                    if (isInReachEnough) {
                        from = reached->mTiles.GetClosestPoint(end);
                        result = end.DistanceToSquared(from) <= range;
                    }
                }
            }
        }
    }
    request->Dereference();
    return result;
}

// The highest ground under a unit and around it by a tile. Where the mesh ends,
// what was found so far is forgotten.
KEPT FUN_0062a199(EEUnit *unit, const GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    float highest = mesh.GetMeshZ(location.GetX(), location.GetY());
    U32 i;

    FUN_0063305a(unit, tiles, 1.0f);
    for (i = 0; i < tiles.size(); i++) {
        if (mesh.GetIsValidTile(tiles[i].GetX(), tiles[i].GetY())) {
            float z = mesh.GetZ(tiles[i].GetX(), tiles[i].GetY());
            if (!(highest > z))
                highest = z;
            z = mesh.GetZ(tiles[i].GetX(), tiles[i].GetY() + 1);
            if (!(highest > z))
                highest = z;
        }
#ifndef PORT                            // off the map there is nothing, which isn't a height of 0
        else {
            highest = 0.0f;
        }
#endif
    }
    // of the last one the other two corners, too
    i--;
    if (mesh.GetIsValidTile(tiles[i].GetX() + 1, tiles[i].GetY())) {
        float z = mesh.GetZ(tiles[i].GetX() + 1, tiles[i].GetY());
        if (!(highest > z))
            highest = z;
        z = mesh.GetZ(tiles[i].GetX() + 1, tiles[i].GetY() + 1);
        if (!(highest > z))
            highest = z;
    }
#ifndef PORT
    else {
        highest = 0.0f;
    }
#endif
    return highest;
}

// under water, and up to it (our names)
static const float kShallowest = -0.4f;
static const float kRise = 0.005f;
static const float kSink = -0.005f;

void FUN_0062a476(EEUnit *unit, GE3DPoint &location)
{
    KEPT ground = FUN_0062a199(unit, location);
    float depth = unit->mClass->GetField_1d4();

    if (ground >= location.GetZ())
        location.SetZ(kShallowest);
    else
        location.SetZ(-depth);
}

void FUN_0062a4b8(EEComplexUnit *unit, GE3DPoint &location)
{
    KEPT ground = FUN_0062a199(unit, location);
    float deepest = -unit->mClass->GetField_1d4();
    KEPT z;

    if (ground >= location.GetZ()) {
        z = location.GetZ() + kRise;
        if (z >= kShallowest)
            z = kShallowest;
    } else {
        z = location.GetZ() + kSink;
        if (deepest > z)
            z = deepest;
    }
    location.SetZ(z);
}
