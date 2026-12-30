#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Where a unit goes to be near another, or to fire at it (UnitFunctions.h): the
// tiles around, in order, and the first of them on which it can stand.
#include "UnitFunctions.h"
#include "../lle/GE3DPlane.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEUCGate.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "TargetSearch.h"
#include "UnitClassRows.h"

#include <algorithm>
#include <vector>

#define SQUARE(value) ((value) * (value))

const S32 kRunway = 240;            // a piece of an airport's runway (our name)
const float kTiny = 1.5f;           // the size of a unit that others stand close to (our name)
const float kApart = 0.1f;          // of its size, that a unit leaves to others: added to the square (our name)

// Orders of tiles (our names)
struct TileNearUnit {
    TileNearUnit(EEComplexUnit *unit) : mUnit(unit) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const;

    EEComplexUnit *mUnit;
};

struct PlaceNearUnit {
    PlaceNearUnit(EEComplexUnit *unit) : mUnit(unit) {}
    bool operator()(const GE2DPoint &a, const GE2DPoint &b) const;

    EEComplexUnit *mUnit;
};

struct TileInArea {                 // those in a path area before the others
    TileInArea(U16 area) : mArea(area) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const;

    U16 mArea;
};

struct TileNearTile {
    TileNearTile(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const;

    U2DPoint<S32> mTile;
};

#pragma optimize("", off)
bool TileNearUnit::operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
{
    float thatDistance;
    float distance;
    bool result;

    distance = mUnit->FUN_0060a845(a);
    thatDistance = mUnit->FUN_0060a845(b);
    result = distance < thatDistance;
    return result;
}

bool PlaceNearUnit::operator()(const GE2DPoint &a, const GE2DPoint &b) const
{
    float thatDistance;
    float distance;
    bool result;

    distance = mUnit->FUN_005ffec0(a);
    thatDistance = mUnit->FUN_005ffec0(b);
    result = distance < thatDistance;
    return result;
}
#pragma optimize("", on)

// of a tile, 0 without one (our name)
static inline U16 PathAreaID(EEAIContinentManager &manager, const U2DPoint<S32> &tile)
{
    EEAIPathArea *area = manager.FUN_00425f16(tile);

    return area != NULL ? area->mID : (U16)0;
}

bool TileInArea::operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
{
    U16 area = PathAreaID(DAT_00917bc8, a);
    U16 thatArea = PathAreaID(DAT_00917bc8, b);

    if (area == mArea && thatArea != mArea)
        return true;
    return false;
}

#pragma optimize("", off)
bool TileNearTile::operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
{
    S32 thatDistance;
    S32 distance;
    bool result;

    distance = mTile.DistanceToSquared(a);
    thatDistance = mTile.DistanceToSquared(b);
    result = distance < thatDistance;
    return result;
}
#pragma optimize("", on)

void FUN_0062c315(EEComplexUnit *unit, EEUnit *other, S32 distance, bool isPastWalls, bool asClass,
                  std::vector<U2DPoint<S32> > &tiles)
{
    FUN_0062c344(unit, other, other->mTileX, other->mTileY, other->mClass->mField_194, distance, isPastWalls, asClass, tiles);
}

// distance only counts without another unit
void FUN_0062c344(EEComplexUnit *unit, EEUnit *other, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, bool asClass,
                  std::vector<U2DPoint<S32> > &tiles)
{
    tiles.clear();
    if (other != NULL) {
        if (asClass)
            other->mClass->FUN_00620a1c(other, &tiles, true, false);
        else
            other->mClass->EEUnitClass::FUN_00620a1c(other, &tiles, true, false);
    } else {
        FUN_00630de5(isPastWalls, x - distance + 1, y - distance + 1, size + distance * 2 - 2, tiles, false);
    }
    std::sort(tiles.begin(), tiles.end(), TileNearUnit(unit->mComplexUnit));
    if (other == NULL
        || ((!other->mClass->mField_208 || other->mClass->mInnerCollisionSphere < 0.6f) && !other->mClass->mUnknown619
            && other->mClass->mIndex != kFarm))
        tiles.insert(tiles.begin(), U2DPoint<S32>(x, y));
}

void FUN_0062c443(const GE3DPoint &from, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > sides;
    std::vector<U2DPoint<S32> > corners;

    tiles.clear();
    if (distance > 0) {
        S32 width = size + distance * 2 - 2;
        S32 top = y - distance;
        S32 left = x - distance;

        top++;
        left++;

        FUN_00630c3b(left, top, width, sides);
        FUN_00631425(isPastWalls, left, top, width, corners);
        tiles.insert(tiles.end(), sides.begin(), sides.end());
        tiles.insert(tiles.end(), corners.begin(), corners.end());
        std::sort(tiles.begin(), tiles.end(), TileNearTile(U2DPoint<S32>(from.Get2DPoint())));
    } else {
        tiles.push_back(U2DPoint<S32>(x, y));
    }
}

bool FUN_0062c697(std::vector<U2DPoint<S32> > &tiles, EEComplexUnit *unit, EEUnit *other, bool isBlockedOk, GE3DPoint &location)
{
    EEAIContinent *land = NULL;
    bool result = false;
    EEUnit *between;
    S32 x;
    S32 y;

    if (other->mLink != NULL)
        land = other->GetClass()->FUN_00620b3a(other->GetComplexUnit(), unit->GetComplexUnit());
    for (std::vector<U2DPoint<S32> >::iterator tile = tiles.begin(); tile != tiles.end() && !result; ++tile) {
        if (unit->mComplexUnit == NULL || FUN_0062c7c8(*tile, unit->mComplexUnit))
            result = true;
        EEAIContinent *continent = DAT_00917bc8.GetContinentOf(*tile);

        // on the same land, or for ships on water that is joined to it
        result = result
            && (continent == NULL || land == NULL || land == continent
                || ((unit->mClass->mTerrain & kUnitOnWater) && DAT_00917bc8.IsConnected(continent->mNumber, land->mNumber)))
            && FUN_0062bfca(unit->GetComplexUnit(), NULL, other->GetTileX(), other->mTileY, other->GetClass()->GetField_194(), (*tile).GetX(),
                            (*tile).GetY(), false, &location)
            && (isBlockedOk
                || !FUN_00637d65((*tile).GetX(), (*tile).GetY(), other->GetTileX(), other->GetTileY(), &between, &x, &y));
    }
    return result;
}

bool FUN_0062c7c8(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile);
    bool result = true;

    if (!(unit->mClass->mTerrain & kUnitInAir) || unit->mClass->FUN_006264ed()) {
        if (there != NULL && !EEWorld::DAT_00918300.GetMap()->FUN_00492878(tile.GetX(), tile.GetY())
            && unit->mClass->mCanEnter[there->mTerrainType]) {
            result = true;
            if (!unit->mClass->FUN_006264ed()) {
                if (unit->mClass->mTerrain & kUnitOnWater) {
                    S32 depth = DAT_00917bc8.FUN_00425632(tile.GetX(), tile.GetY());

                    if (depth != 0) {
                        if (depth < 0)
                            result = unit->mUnknown2e0 == 0;
                        else
                            result = unit->mUnknown2e0 != 3;
                    }
                }
                for (RTSTUnitList *at = there->mFirstUnit; at != NULL && result; at = at->mNext)
                    result = ((EEUnit *)at->mUnit)->FUN_006167c7(unit);
            }
        } else {
            result = false;
        }
    }
    return result;
}

void FUN_0062cf6a(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > closer;
    std::vector<U2DPoint<S32> > unused;
    EEComplexUnit *complexUnit = target->mComplexUnit;

    if (!unit->mClass->mField_3b0) {
        EEUnitClass *projectile = unit->mClass->mField_dc;
        bool isNear = false;

        if (projectile != NULL && (projectile->mClassType == kClassProjectile || projectile->mClassType == kClassBomb)) {
            if ((float)SQUARE(unit->mUpgrade->mRange + unit->mClass->mInnerCollisionSphere) >= FUN_00633541(unit, target))
                isNear = FUN_0063189c(unit, target);
        } else {
            isNear = FUN_00631444(unit, target);
        }
        if (isNear) {
            location = unit->mModel.GetLocation().GetPosition();
        } else {
            S32 distance = (S32)unit->mUpgrade->mRange - target->mClass->mField_194;

            if (distance < 0)
                distance = 0;
            distance /= 2;
            FUN_0062c443(unit->mModel.GetLocation().GetPosition(), target->mTileX, target->mTileY, target->mClass->mField_194,
                         distance, false, closer);
            FUN_0062c443(unit->mModel.GetLocation().GetPosition(), target->mTileX, target->mTileY, target->mClass->mField_194,
                         distance + 1, false, tiles);
            tiles.insert(tiles.end(), closer.begin(), closer.end());
            std::sort(tiles.begin(), tiles.end(), TileNearUnit(unit));
            if (!FUN_0062c697(tiles, unit, target, false, location)) {
                if (complexUnit != NULL) {
                    complexUnit->FUN_00616b0c(location);
                } else {
                    location.SetX(target->mTileX + 0.5f);
                    location.SetY(target->mTileY + 0.5f);
                }
            }
        }
    } else if (FUN_00631935(unit, target, -1.0f)) {
        location = unit->mModel.GetLocation().GetPosition();
    } else if (!FUN_00632cf4(unit, target, location)) {
        FUN_0062cd76(unit, complexUnit);
    }
}

// Beside a target that moves: at one of eight points that far from its middle
bool FUN_0063234d(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    std::vector<GE2DPoint> places;
    GE3DPoint place;
    GE3DPoint middle;
    GE3DPoint other;
    std::vector<U2DPoint<S32> > unused;
    std::vector<U2DPoint<S32> > unusedToo;
    std::vector<EEComplexUnit *> units;
    float targetSize = target->mClass->mInnerCollisionSphere;
    float size = unit->mClass->mInnerCollisionSphere;
    bool result;
    U32 i = 0;

    if (target->mHitPoints <= 0 && target->mComplexUnit != NULL && target->FUN_006178fb()->mModel != NULL) {
        other = target->FUN_006178fb()->mLastAttackPoint;
        other.SetX(other.GetX() * target->mComplexUnit->mModel.GetScale());
        other.SetY(other.GetY() * target->mComplexUnit->mModel.GetScale());
        target->mComplexUnit->mModel.GetLocation().Apply(other, middle);
    } else {
        target->FUN_00616b0c(middle);
    }
    float x = middle.GetX();
    float y = middle.GetY();
    float half = size * 0.5f;
    float halfTarget = targetSize * 0.5f;
    float distance = halfTarget + half;

    places.push_back(GE2DPoint(x, halfTarget + half + y));      // not rounded to a float before y
    places.push_back(GE2DPoint(distance + x, y));
    places.push_back(GE2DPoint(x, y - halfTarget - half));
    places.push_back(GE2DPoint(x - halfTarget - half, y));
    places.push_back(GE2DPoint(distance + x, distance + y));
    places.push_back(GE2DPoint(distance + x, y - distance));
    places.push_back(GE2DPoint(x - distance, y - distance));
    places.push_back(GE2DPoint(x - distance, distance + y));
    std::sort(places.begin(), places.end(), PlaceNearUnit(unit));
    FUN_0063603b(middle, distance + 2.0f, units);
    do {
        place.SetX(places[i].GetX());
        place.SetY(places[i].GetY());
        if (unit->mActiveGroup != NULL)
            unit->mActiveGroup->FUN_005df185(place);
        result = FUN_0062c7c8(U2DPoint<S32>(places[i]), unit);
        for (std::vector<EEComplexUnit *>::iterator at = units.begin(); at != units.end() && result; ++at) {
            EEUnit *that = *at;

            if (that->mClass->mUnknown619 && that->mTileX == UMFloor(places[i].GetX()) && that->mTileY == UMFloor(places[i].GetY())) {
                result = false;
            } else if (that->mHitPoints > 0 && (that->mClass->mField_37c || that->mClass->mField_208)) {
                that->FUN_00616b0c(other);
                KEPT apart = places[i].DistanceToSquared(other.Get2DPoint());
                KEPT sizes = (that->mClass->mInnerCollisionSphere + size) * 0.5f;

                result = SQUARE(sizes) <= kApart * size + apart;
            }
        }
        if (!result)
            i++;
    } while (i < places.size() && !result);
    if (result) {
        location.SetX(places[i].GetX());
        location.SetY(places[i].GetY());
    } else {
        location = middle;
    }
    return result;
}

// Beside one that can move an aircraft needs a place between the units; beside others a tile
bool FUN_00632cf4(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    bool result;

    if (target->mUpgrade->mSpeed <= 0.0f) {
        FUN_0062c315(unit, target, 1, false, false, tiles);
        FUN_00632a8b(unit, target->mComplexUnit, tiles);
        result = FUN_0062c697(tiles, unit, target, false, location);
    } else {
        result = FUN_0063234d(unit, target, location);
    }
    return result;
}

bool FUN_0063286b(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    EEAIContinentManager &manager = DAT_00917bc8;
    bool result = false;

    if (target->mUpgrade != NULL && target->mUpgrade->mSpeed > 0.0f) {
        result = FUN_0063234d(unit, target, location);
    } else {
        FUN_0062c315(unit, target, 1, false, true, tiles);
        std::stable_sort(tiles.begin(), tiles.end(), TileInArea(PathAreaID(manager, U2DPoint<S32>(unit->mTileX, unit->mTileY))));
        if (unit != NULL && unit->mClass->mClassType != kClassNavalCitizen) {
            U16 area = manager.FUN_00425f9f(U2DPoint<S32>(unit->mTileX, unit->mTileY),
                                                 (unit->mClass->mTerrain & kUnitOnWater) ? 1 : 2);

            for (S32 i = tiles.size() - 1; i >= 0; i--)
                if (area != manager.FUN_00425f9f(tiles[i], (unit->mClass->mTerrain & kUnitOnWater) ? 1 : 2))
                    tiles.erase(tiles.begin() + i);
        }
        if (tiles.size() != 0)
            result = FUN_0062c697(tiles, unit, target, false, location);
    }
    return result;
}

bool FUN_00632a11(EEComplexUnit *unit, EEComplexUnit *target, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    EEComplexUnit *part = target;
    bool isFirst = true;

    if (part->mUnknown1d0 != NULL) {
        part = FUN_006311a8(unit, part);
        isFirst = part->mUnknown1cc == NULL;
    }
    FUN_0062c315(unit, part, 1, false, isFirst, tiles);
    return FUN_0062c697(tiles, unit, part, false, location);
}

// Only of a gate, and of a wall with more than three parts around: it's a plane
// from end to end, and those on the unit's side of it stay
void FUN_00632a8b(EEComplexUnit *unit, EEComplexUnit *wall, std::vector<U2DPoint<S32> > &tiles)
{
    GE3DPlane plane;
    GE3DPoint own;
    GE3DPoint place;
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint above;
    bool isFound = false;

    if (wall->mClass->mClassType != kClassGate && !wall->mClass->mIsInSet9)
        return;
    if (wall->mClass->mClassType == kClassGate) {
        EEUCGate *gate = dynamic_cast<EEUCGate *>(wall->mClass);

        gate->FUN_006030ea(wall->GetFirstPart())->FUN_00616b0c(start);
        gate->FUN_0060310e(wall->GetFirstPart())->FUN_00616b0c(end);
        above.SetX(end.GetX());
        above.SetY(end.GetY());
        above.SetZ(end.GetZ() + 10.0f);
    } else {
        std::vector<U2DPoint<S32> > from;
        std::vector<U2DPoint<S32> > walls;

        from.push_back(U2DPoint<S32>(wall->mTileX, wall->mTileY));
        FUN_00631d51(from, wall->mPlayer, wall->mClass, walls);
        if (walls.size() > 3) {
            start.SetX((*walls.begin()).GetX());
            start.SetY((*walls.begin()).GetY());
            end.SetX(walls.back().GetX());
            end.SetY(walls.back().GetY());
            isFound = true;
            above.SetX(end.GetX());
            above.SetY(end.GetY());
            above.SetZ(end.GetZ() + 10.0f);
        }
        if (!isFound)
            return;
    }
    plane.Define(start, end, above);
    unit->FUN_00616b0c(own);
    bool isAbove = plane.IsPointOnOrAbovePlane(own);
    for (std::vector<U2DPoint<S32> >::iterator tile = tiles.begin(); tile != tiles.end();) {
        place.SetX((*tile).GetX());
        place.SetY((*tile).GetY());
        if (plane.IsPointOnOrAbovePlane(place) == isAbove)
            ++tile;
        else
            tile = tiles.erase(tile);
    }
}

bool FUN_0062bfca(EEComplexUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 toX, S32 toY, bool isMiddle,
                  GE3DPoint *location)
{
    GE3DPoint middle;
    std::vector<EEUnit *> units;
    float firstX = 0.0f;
    float firstY = 0.0f;
    float stepX = 0.0f;
    float stepY = 0.0f;
    S32 count = 0;
    bool result = false;

    if (unitClass == NULL)
        unitClass = unit->mClass;
    float own = unitClass->mInnerCollisionSphere;
    S32 unitCount = FUN_00636417(toX, toY, units);
    FUN_0062a886(own <= 1.0f ? own : 1.0f, size, toX - x, toY - y, isMiddle, firstX, firstY, stepX, stepY, count);
    float atX = firstX;
    float atY = firstY;

    for (S32 i = 0; i < count && !result; i++) {
        location->SetX((U32)toX + atX);
        location->SetY((U32)toY + atY);
        result = true;
        for (S32 j = 0; j < unitCount && result; j++) {
            EEUnit *other = units[j];

            if (other->mClass->mIndex == kFarm)
                continue;
            if (other->mHitPoints > 0 && !other->mClass->Slot54() && other->mClass->mInnerCollisionSphere < kTiny && unit != other
                && (other->mClass->mField_37c || other->mClass->mField_208)) {
                other->FUN_00616b0c(middle);
                float that = other->mClass->mInnerCollisionSphere;
                if (other->mClass->mUnknown619)
                    that = 1.0f;
                KEPT apart = location->Get2DPoint().DistanceToSquared(middle.Get2DPoint());
                KEPT sizes = (that + own) * 0.5f;

                result = SQUARE(sizes) <= kApart * own + apart;
            } else {
                result = !other->mClass->mUnknown619
                    && (unit == other
                        || (other->FUN_006167c7(unit) && (other->mLink == NULL || !other->mComplexUnit->FUN_005f3487())
                            && other->mClass->mIndex != kRunway));
            }
        }
        if (result && unit != NULL && unit->mActiveGroup != NULL && unit->mActiveGroup->FUN_005df185(*location))
            result = false;
        if (!result) {
            // the next point: along x, then a line on
            if (stepY + atY > 1.0f) {
                atY = firstY;
                atX = stepY + atX;
            } else if (stepX + atX > 1.0f) {
                atX = firstX;
                atY = stepX + atY;
            } else {
                atX = stepX + atX;
                atY = stepY + atY;
            }
            while (atX > 1.0f)
                atX -= 1.0f;
            while (atX < 0.0f)
                atX += 1.0f;
            while (atY > 1.0f)
                atY -= 1.0f;
            while (atY < 0.0f)
                atY += 1.0f;
        }
    }
    return result;
}
