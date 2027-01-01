#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Where a ship comes out of a building (UnitFunctions.h), and what stands in a
// sector around a place.
#include "UnitFunctions.h"
#include "../lle/GE3DLine.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "UnitsByNumber.h"
#include "../common/Fixes.h"

// how often it goes around, each time further by a degree (our names)
static const float kRounds = 5.0f;
static const float kDegree = 0.0174f;

// a ship keeps away from these two classes (our names)
enum { kNotBeside65 = 65, kNotBeside36 = 36 };

// The tiles on count + 1 lines from a place, spread from one direction to another.
// A line is left out if its end has the same x as the last that wasn't, or the same y
// (docs/BUGS.md).
void FUN_00635463(const GE3DPoint &center, float radius, float from, float to, S32 count,
                  std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > line;
    S32 lastY = 0;
    S32 lastX = 0;
    S32 tileY = UMFloor(center.GetY());
    S32 tileX = UMFloor(center.GetX());
    float step = (to - from) / count;

    for (S32 i = 0; i <= count; i++) {
        S32 x = UMFloor(UMCos(from) * radius + tileX);
        S32 y = UMFloor(UMSin(from) * radius + tileY);

#ifdef PORT
        if (IsFixed(kFixShipsSeeAllPlaces) ? x != lastX || y != lastY : x != lastX && y != lastY) {
#else
        if (x != lastX && y != lastY) {
#endif
            lastX = x;
            lastY = y;
            FUN_0063379d(tileX, tileY, x, y, line, true, false);
            for (S32 j = 0; j < (S32)line.size(); j++)
                tiles.push_back(line[j]);
        }
        from += step;
    }
    FUN_00603883(tiles, std::less<U2DPoint<S32> >(), EqualTo<U2DPoint<S32> >());
}

S32 FUN_00636125(const GE3DPoint &center, float radius, float from, float to, S32 count,
                 std::vector<EEComplexUnit *> &units)
{
    std::vector<U2DPoint<S32> > tiles;

    FUN_00635463(center, radius, from, to, count, tiles);
    return FUN_00635861(tiles, units);
}

// whether a tile is one of some (our name)
struct IsOneOf {
    bool operator()(const U2DPoint<S32> &tile) const
    {
        return std::find(mTiles->begin(), mTiles->end(), tile) != mTiles->end();
    }

    std::vector<U2DPoint<S32> > *mTiles;
};

#ifdef PORT
// The nearest open space behind a building, or to a side of that, for ships of space: aoc:0064286a (our name)
static void FindSpaceBeside(EEComplexUnit *building, float &middleX, float &middleY)
{
    const S32 kDistances = 6;
    const S32 kAngles = 7;
    const float kAngle = 0.2617994f;                    // 15 degrees
    const float fromX = middleX;
    const float fromY = middleY;
    GETransformation at = building->mModel.GetLocation();
    GEOrientation orientation;
    at.ConvertToOrientation(orientation);
    for (S32 distance = 0; distance < kDistances; distance++) {
        for (S32 i = 0; i < kAngles * 2; i++) {
            float angle = orientation.GetYaw() + (i % 2 ? -(i / 2) : i / 2) * kAngle;
            float x = fromX - UMCos(angle) * distance;
            float y = fromY - UMSin(angle) * distance;
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(x), UMFloor(y));
            if (tile != NULL && tile->mTerrainType == kTerrainSpace && !DAT_00917bc8.FUN_0042c4f6(UMFloor(x), UMFloor(y))) {
                middleX = x;
                middleY = y;
                return;
            }
        }
    }
}
#endif

// Goes around the building until there's a place, from the direction of from on
// if isToward, or from where it was last. The place's tile must be of the water
// that the building is at, the line to it, past the building's own, must be on it and not in what the
// manager keeps apart, and no ship may be near.
bool FUN_0062d91e(const GE3DPoint &from, EEUnitClass *unitClass, EEUnit *at, bool isToward, GETransformation &location)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEUnit *> onTile;
    std::vector<U2DPoint<S32> > line;
    std::vector<U2DPoint<S32> > own;                    // the building's
    GE3DPoint center(0.0f, 0.0f, 0.0f);
    EEComplexUnit *building = at->mComplexUnit;
    float middleX = (KEPT)building->mTileX;
    float middleY = (KEPT)building->mTileY;
    std::vector<EEUnit *>::iterator other;
    S32 round = 0;
    bool isFree = false;
    IsOneOf isOwn;

    building->FUN_005ec443(middleX, middleY);
#ifdef PORT
    const S32 kShipTerrain = (unitClass->mTerrain & kUnitInSpace) ? kUnitInSpace : kUnitOnWater;
    if (kShipTerrain == kUnitInSpace)
        FindSpaceBeside(building, middleX, middleY);
#else
    const S32 kShipTerrain = kUnitOnWater;
#endif
    center.SetXYZ(middleX, middleY, 0.0f);

    float half = unitClass->mOuterCollisionSphere * 0.5f;
    KEPT wide = half > 1.0f ? half : 1.0f;
    float distance = half * 0.5f + (half > 1.5f ? half : 1.5f) + 0.5f;
    float step = wide / distance * 0.5f;                // half of it
    KEPT angle;

    if (isToward)
        angle = (float)UMArcTan2(from.GetY() - building->mModel.GetLocation().GetY(),
                          from.GetX() - building->mModel.GetLocation().GetX());
    else
        angle = (float)(building->mUnknown224 + step);

    float end = angle + kUMTwoPi;
    U16 water = building->FUN_005ecb38();
#ifdef PORT
    if (kShipTerrain == kUnitInSpace)
        water = DAT_00917bc8.FUN_00425f9f(U2DPoint<S32>(UMFloor(middleX), UMFloor(middleY)), EEAIContinentManager::kFindSpaceAreas);
#endif

    for (; round < kRounds; round++) {
        for (; angle < end; angle = (float)angle + (step + step)) {
            float x = UMCos(angle);
            float y = UMSin(angle);

            location.SetX(x * distance + middleX);
            location.SetY(y * distance + middleY);

            S32 farX = URound((float)(distance + half) * x + middleX);
            S32 farY = URound((float)(distance + half) * y + middleY);
            S32 tileY = UMFloor(location.GetY());
            S32 tileX = UMFloor(location.GetX());
#ifdef PORT
            const S32 kWhich = kShipTerrain == kUnitInSpace ? EEAIContinentManager::kFindSpaceAreas : 1;
            U16 there = DAT_00917bc8.FUN_00425f9f(U2DPoint<S32>(tileX, tileY), kWhich);
#else
            U16 there = DAT_00917bc8.FUN_00425f9f(U2DPoint<S32>(tileX, tileY), 1);
#endif

            FUN_0063379d(UMFloor(middleX), UMFloor(middleY), farX, farY, line, true, true);
            FUN_00635629(building, own);
            isOwn.mTiles = &own;
            line.erase(std::remove_if(line.begin(), line.end(), isOwn), line.end());
            if (there != water || water == 0 || !DAT_00917bc8.FUN_0042566f(line) || DAT_00917bc8.FUN_00425601(line))
                continue;
#ifdef PORT
            if (kShipTerrain == kUnitInSpace) {
                bool isAllSpace = true;
                for (U32 i = 0; i < line.size() && isAllSpace; i++)
                    isAllSpace = DAT_00917bc8.FUN_00425f9f(line[i], kWhich) == water;
                if (!isAllSpace)
                    continue;
            }
#endif

            units.clear();
            onTile.clear();
            FUN_00636125(center, distance + 2.5f, (float)angle - step, (float)angle + step,
                         URound(unitClass->mOuterCollisionSphere * 3.0f), units);
            FUN_00636417(UMFloor(location.GetX()), UMFloor(location.GetY()), onTile);
            for (other = onTile.begin(); other != onTile.end(); ++other)
                units.push_back((EEComplexUnit *)*other);
            if (!onTile.empty() && units.size() > 1)
                FUN_0063964f(units, UnitIDMore(), UnitIDEqual());

            // and what's to its left and right
            GE3DPoint start(0.0f, 0.0f, 0.0f);
            GE3DPoint oneEnd(0.0f, 0.0f, 0.0f);
            GE3DPoint otherEnd(0.0f, 0.0f, 0.0f);
            GEVector side(0.0f, 0.0f, 0.0f);
            GE3DLine across;
            GEVector right(0.0f, 1.0f, 0.0f);

            location.SetOrientationYPR(angle - kUMHalfPi, 0.0f, 0.0f);
            line.clear();
            onTile.clear();
            location.Apply(right, side);
            side.Normalize();

            KEPT length = unitClass->mInnerCollisionSphere + 1.0f;
            side.SetX(side.GetX() * length);
            side.SetY(side.GetY() * length);
            side.SetZ(side.GetZ() * length);
            start.SetX(location.GetX());
            start.SetY(location.GetY());
            start.SetZ(location.GetZ());
            across.Define(start, side);
            across.GetPointAt(0.5f, oneEnd);
            across.GetPointAt(-0.5f, otherEnd);
            FUN_0063379d(UMFloor(oneEnd.GetX()), UMFloor(oneEnd.GetY()), UMFloor(otherEnd.GetX()),
                         UMFloor(otherEnd.GetY()), line, true, false);
            FUN_0063646b(line, onTile);
            for (other = onTile.begin(); other != onTile.end(); ++other)
                units.push_back((EEComplexUnit *)*other);
            if (!onTile.empty() && units.size() > 1)
                FUN_0063964f(units, UnitIDMore(), UnitIDEqual());

            bool isInWay = false;
            for (std::vector<EEComplexUnit *>::iterator i = units.begin(); i != units.end() && !isInWay; ++i) {
                EEUnit *unit = *i;
                EEUnitClass *kind = unit->mClass;

                isInWay = (unit->mHitPoints > 0 && (kind->mTerrain & kShipTerrain) && !kind->mField_249
                           && kind->mFamily != 18)
                    || (unit != building && (kind->mIndex == kNotBeside65 || kind->mIndex == kNotBeside36));
            }
            isFree = !isInWay;
            if (isFree)
                break;
        }
        if (isFree)
            break;
        angle = (float)(kDegree + (float)angle - kUMTwoPi);
    }

    angle = (float)angle;
    while (angle > kUMTwoPi)
        angle = (float)angle - kUMTwoPi;
    angle = (float)angle;
    if (isFree)
        location.SetOrientationYPR(angle - kUMHalfPi, 0.0f, 0.0f);

    // the next one comes out beside it
    KEPT next = (isFree ? step : kDegree + step) + angle;
    if (next != building->mUnknown224)
        building->mUnknown224 = next;
    return isFree;
}
