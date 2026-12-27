#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Tiles for units (UnitFunctions.h): those around a place, those a unit takes
// and what stands on them.
#include "UnitFunctions.h"
#include "../lle/GEModel.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "../lle/URandom.h"
#include "EEAIContinentManager.h"
#include "EEAreaEffect.h"
#include "EEComplexUnit.h"
#include "EEFOLocationScreen.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETile.h"
#include "EEUCBuilding.h"
#include "EEUnitClass.h"
#include "EEUUUnitFunctor.h"
#include "EEWorld.h"
#include "RTSPhysics.h"
#include "UnitClassRows.h"
#include "UnitsInArea.h"

#include <float.h>

// Of a coordinate, the side of its tile's that is further away; asked twice (our name)
#define FAR_SIDE(at, tile) ((tile) + 0.5f < (at) ? (float)((tile) + 1) : (float)(tile))
#define SQUARE(value) ((value) * (value))


// By their number, the last first (our name)
struct UnitIDMore {
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const { return a->mUnitID > b->mUnitID; }
};

// FUN_00603883 once more; the names are of this instance
template <class T, class Less, class Equal>
typename std::vector<T>::iterator FUN_0063aad2(std::vector<T> &all, Less less, Equal equal)
{
    std::sort(all.begin(), all.end(), less);
    return std::unique(all.begin(), all.end(), equal);
}

template <class T, class Less, class Equal>
void FUN_0063964f(std::vector<T> &all, Less less, Equal equal)
{
    typename std::vector<T>::iterator end = FUN_0063aad2(all, less, equal);
    all.erase(end, all.end());
}

// Which way from one unit's tile to another's
float FUN_0062d5a4(EEUnit *from, EEUnit *to)
{
    float y = (float)to->GetTileY() - (float)from->GetTileY();
    float x = -((float)to->GetTileX() - (float)from->GetTileX());
    float yaw = UMArcTan2(x, y);

    if (yaw > PI)
        yaw -= PI;
    if (yaw < -PI)
        yaw += PI;
    return yaw;
}

float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to)
{
    float y = to.GetY() - from.GetY();
    float x = -(to.GetX() - from.GetX());

    return UMArcTan2(x, y);
}

// whether the tile is on the map, and in a continent or area of that number (our names)
inline bool IsOnMap(const U2DPoint<S32> &tile)
{
    return (U32)tile.GetX() < DAT_00917bc8.mWidth && (U32)tile.GetY() < DAT_00917bc8.mHeight;
}

bool EEFOLocationScreenEnsureContinentAndPathOverlay::FUN_00629111(const U2DPoint<S32> &tile)
{
    if ((mUnknown8 && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile) == NULL)
        || (mContinent != 0
            && (!IsOnMap(tile) || DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY()) != mContinent))
        || (mArea != 0 && (!IsOnMap(tile) || DAT_00917bc8.FUN_00425f9f(tile, mUnknown9 ? 2 : 1) != mArea)))
        return false;
    return true;
}

void FUN_0062f971(U32 flags, std::vector<U32> &bits)
{
    if (flags & 1)
        bits.push_back(1);
    if (flags & 2)
        bits.push_back(2);
    if (flags & 4)
        bits.push_back(4);
    if (flags & 8)
        bits.push_back(8);
    if (flags & 16)
        bits.push_back(16);
}

void FUN_00630913(EEUUUnitFunctor *functor)
{
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
        FUN_00630944(EEWorld::DAT_00918300.GetPlayer(i), functor, false);
}

void FUN_00630944(EEPlayer *player, EEUUUnitFunctor *functor, bool withStored)
{
    if (player == NULL)
        return;
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        functor->Slot8(unit);
        if (unit->mComplexUnit != NULL)
            functor->FUN_0055c02a(unit->mComplexUnit);
    }
    if (withStored == true) {
        for (U32 i = 0; i < player->GetWaitingCount(); i++) {
            functor->Slot8((EEUnit *)player->FUN_0055fad7(i));
            EEComplexUnit *unit = ((EEUnit *)player->FUN_0055fad7(i))->mComplexUnit;
            if (unit != NULL)
                functor->FUN_0055c02a(unit);
        }
    }
}

bool FUN_00630a21(S32 kind, EEComplexUnit *unit, U2DRectangle<S32> &area)
{
    bool result = false;

    area.Clear();
    if (unit != NULL) {
        std::vector<EEAreaEffect *>::iterator at = unit->mUnknowne4.begin();
        std::vector<EEAreaEffect *>::iterator end = unit->mUnknowne4.end();
        for (; at != end; ++at) {
            if ((*at)->mTemplate->mKind == kind) {
                result = true;
                S32 reach = URound((*at)->FUN_0066497b());
                area.SetTopLeft(unit->GetTilePoint());
                area.SetBottomRight(unit->GetTilePoint());
                area.FUN_0041da0d(reach, true);
                break;
            }
        }
    }
    return result;
}

void FUN_00630b90(S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles)
{
    S32 i;

    tiles.clear();
    tiles.reserve((width + height) * 2);
    for (i = y; i <= y + height - 1; i++) {
        tiles.push_back(U2DPoint<S32>(x - 1, i));
        tiles.push_back(U2DPoint<S32>(x + width, i));
    }
    for (i = x; i <= x + width - 1; i++) {
        tiles.push_back(U2DPoint<S32>(i, y - 1));
        tiles.push_back(U2DPoint<S32>(i, y + height));
    }
}

void FUN_00630c3b(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    FUN_00630b90(x, y, size, size, tiles);
}

// (The original's third corner tests a wrong tile: docs/BUGS.md.)
void FUN_00630c57(bool isPastWalls, S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles,
                  bool isAdding)
{
    S32 i;

    if (!isAdding) {
        tiles.clear();
        tiles.reserve((width + height) * 2 + 4);
    }
    for (i = y; i <= y + height - 1; i++) {
        tiles.push_back(U2DPoint<S32>(x - 1, i));
        tiles.push_back(U2DPoint<S32>(x + width, i));
    }
    S32 right = x + width;
    for (i = x; i <= right - 1; i++) {
        tiles.push_back(U2DPoint<S32>(i, y - 1));
        tiles.push_back(U2DPoint<S32>(i, y + height));
    }
    if (isPastWalls || !FUN_006310f1(x - 1, y, x, y - 1))
        tiles.push_back(U2DPoint<S32>(x - 1, y - 1));
    if (isPastWalls || !FUN_006310f1(x - 1, y + height - 1, x, height + 1))
        tiles.push_back(U2DPoint<S32>(x - 1, y + height));
    if (isPastWalls || !FUN_006310f1(x + width, y, x + width - 1, y - 1))
        tiles.push_back(U2DPoint<S32>(x + width, y - 1));
    if (isPastWalls || !FUN_006310f1(x + width - 1, y + height, x + width, y + height - 1))
        tiles.push_back(U2DPoint<S32>(x + width, y + height));
}

float FUN_00630fa2(EEUnit *unit, const GE3DPoint &place, S32 *nearestX, S32 *nearestY)
{
    GE3DPoint middle;
    float least = FLT_MAX;
    S32 size = unit->mClass->mField_194;

    *nearestX = unit->mTileX;
    *nearestY = unit->mTileY;
    if (size > 1) {
        S32 right = unit->mTileX + size;
        S32 bottom = unit->mTileY + size;
        for (S32 x = unit->mTileX; x < right; x++)
            for (S32 y = unit->mTileY; y < bottom; y++) {
                middle.SetX(x + 0.5f);
                middle.SetY(y + 0.5f);
                middle.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(middle.GetX(), middle.GetY()));
                float distance = middle.DistanceToSquared(place);
                if (distance < least) {
                    least = distance;
                    *nearestX = x;
                    *nearestY = y;
                }
            }
    } else {
        middle.SetToMiddle(unit->mTileX, unit->mTileY);
        least = place.DistanceToSquared(middle);
    }
    return least;
}

float FUN_006310b7(EEUnit *unit, S32 x, S32 y, S32 *nearestX, S32 *nearestY)
{
    return FUN_00630fa2(unit, GE3DPoint(x + 0.5f, y + 0.5f, 0.0f), nearestX, nearestY);
}

bool FUN_006310f1(S32 x, S32 y, S32 otherX, S32 otherY)
{
    bool isWall = false;
    bool isOtherWall = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile = map->GetTile(x, y);
    RTSTile *other = map->GetTile(otherX, otherY);

    if (tile != NULL && other != NULL) {
        RTSTUnitList *at;
        for (at = tile->mFirstUnit; at != NULL && at->mUnit != NULL && !isWall; at = at->mNext)
            isWall = ((EEUnit *)at->mUnit)->mClass->mIsInSet9;
        for (at = other->mFirstUnit; at != NULL && at->mUnit != NULL && !isOtherWall; at = at->mNext)
            isOtherWall = ((EEUnit *)at->mUnit)->mClass->mIsInSet9;
    }
    return isWall && isOtherWall;
}

// (The original forgets that it has one that may be passed: docs/BUGS.md.)
EEComplexUnit *FUN_006311a8(EEUnit *unit, EEComplexUnit *part)
{
    EEComplexUnit *nearest = NULL;
    float least = 0.0f;
    bool hasOne = false;

    while (part->mUnknown1cc != NULL)
        part = part->mUnknown1cc;
    if (!part->mClass->FUN_00602d37(part)) {
        least = unit->mComplexUnit->FUN_00406d5e(part);
        nearest = part;
    }
    while (part->GetNextPart() != NULL) {
        part = part->GetNextPart();
        if (!part->mClass->FUN_00602d37(part)) {
            float distance = unit->mComplexUnit->FUN_00406d5e(part);
            if (!hasOne || least > distance) {
                least = distance;
                nearest = part;
                hasOne = true;
            }
        }
    }
    return nearest;
}

void FUN_00631236(bool isPastWalls, S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles)
{
    tiles.clear();
    if (isPastWalls || !FUN_006310f1(x - 1, y, x, y - 1))
        tiles.push_back(U2DPoint<S32>(x - 1, y - 1));
    if (isPastWalls || !FUN_006310f1(x - 1, y + height - 1, x, height + 1))
        tiles.push_back(U2DPoint<S32>(x - 1, y + height));
    if (isPastWalls || !FUN_006310f1(x + width, y, x + width - 1, y - 1))
        tiles.push_back(U2DPoint<S32>(x + width, y - 1));
    if (isPastWalls || !FUN_006310f1(x + width - 1, y + height, x + width, y + height - 1))
        tiles.push_back(U2DPoint<S32>(x + width, y + height));
}

void FUN_00631425(bool isPastWalls, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    FUN_00631236(isPastWalls, x, y, size, size, tiles);
}

void FUN_00632f73(const GE2DPoint &from, GE2DPoint &to, S32 direction, S32 distance)
{
    S32 x = UMFloor(from.GetX());
    S32 y = UMFloor(from.GetY());
    float restX = from.GetX() - x;
    float restY = from.GetY() - y;

    FUN_00632e7c(x, y, &x, &y, direction, distance);
    to.SetX(x + restX);
    to.SetY(y + restY);
}

S32 FUN_00632ffc(S32 direction, S32 spread)
{
    S32 turn = gPhysicsThread->FUN_005531c2(0, spread * 2 + 1);
    turn += 4 - spread;
    S32 result = direction;
    bool isForward = gPhysicsThread->FUN_005531c2(0, 1) != 0;

    if (turn != 0)
        result = FUN_00637ab9(result, turn % 8, isForward);
    return result;
}

S32 FUN_0063323f(S32 first, S32 last, URandom &random)
{
    S32 end = last + 1;
    S32 result = URound(random.Generate() * (end - first) + first);
    if (result == end)
        result = last;
    return result;
}

bool FUN_00633277(const U2DRectangle<S32> &area, U2DPoint<S32> &tile, URandom &random, EEFOLocationScreenBase &screen,
                  S32 tries)
{
    bool result = false;
    U2DPoint<S32> found;

    tile.SetXY(0, 0);
    for (S32 i = tries - 1; i >= 0 && !result; i--) {
        S32 y = FUN_0063323f(area.GetTop(), area.GetBottom(), random);
        S32 x = FUN_0063323f(area.GetLeft(), area.GetRight(), random);
        found.SetXY(x, y);
        result = screen.FUN_00629111(found);
    }
    if (result)
        tile = found;
    return result;
}

void FUN_00633338(S32 x, S32 y, S32 distance, std::vector<U2DPoint<S32> > &tiles)
{
    S32 side = distance * 2 + 1;
    S32 inner = distance * 2 - 1;
    S32 i;

    tiles.clear();
    tiles.reserve((inner + side) * 2);
    S32 left = x - distance;
    for (i = 0; i < side; i++)
        tiles.push_back(U2DPoint<S32>(left + i, y + distance));
    S32 at = y + distance - 1;
    for (i = 0; i < inner; i++, at--) {
        tiles.push_back(U2DPoint<S32>(left, at));
        tiles.push_back(U2DPoint<S32>(x + distance, at));
    }
    S32 top = y - distance;
    for (i = 0; i < side; i++)
        tiles.push_back(U2DPoint<S32>(left + i, top));
}

void FUN_00635288(const GE3DPoint &middle, float radius, std::vector<U2DPoint<S32> > &tiles)
{
    float squared = radius * radius;
    S32 left = UMFloor(middle.GetX() - radius);
    S32 top = UMFloor(middle.GetY() - radius);
    S32 right = UMFloor(middle.GetX() + radius);
    S32 bottom = UMFloor(middle.GetY() + radius);

    if (radius > 1.0f) {
        for (S32 x = left; x <= right; x++)
            for (S32 y = top; y <= bottom; y++) {
                if (SQUARE(middle.GetX() - FAR_SIDE(middle.GetX(), x)) + SQUARE(middle.GetY() - FAR_SIDE(middle.GetY(), y))
                    <= squared)
                    tiles.push_back(U2DPoint<S32>(x, y));
            }
    } else {
        tiles.push_back(U2DPoint<S32>(UMFloor(middle.GetX()), UMFloor(middle.GetY())));
    }
}

void FUN_006355cc(S32 x, S32 y, S32 distance, bool isWhole, std::vector<U2DPoint<S32> > &tiles)
{
    S32 after = isWhole ? distance : distance - 1;

    if (distance >= 0) {
        for (S32 i = x - distance; i <= x + after; i++)
            for (S32 j = y - distance; j <= y + after; j++)
                tiles.push_back(U2DPoint<S32>(i, j));
    }
}

void FUN_00635629(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles)
{
    U32 x = unit->mTileX;
    U32 y = unit->mTileY;
    EEUnitClass *unitClass = unit->mClass;
    S32 size = unitClass->mField_194;

    if (unitClass->mClassType == kClassGate) {
        EEComplexUnit *part = unit->mComplexUnit;

        while (part->mUnknown1cc != NULL)
            part = part->mUnknown1cc;
        while (part->mUnknown1d0 != NULL) {
            tiles.push_back(U2DPoint<S32>(part->mTileX, part->mTileY));
            part = part->mUnknown1d0;
        }
        tiles.push_back(U2DPoint<S32>(part->mTileX, part->mTileY));
    } else {
        U32 left;
        U32 right;
        U32 top;
        U32 bottom;

        if (unitClass->mIndex == kAirport) {
            switch (dynamic_cast<EEUCBuilding *>(unitClass)->FUN_00600e64(x, y)) {
            case 0:
                left = x;
                right = x + size;
                top = y;
                bottom = y + size * 4;
                break;
            case 1:
                left = x;
                right = x + size;
                top = y - size * 3;
                bottom = y + size;
                break;
            case 2:
                left = x;
                right = x + size * 4;
                top = y;
                bottom = y + size;
                break;
            default:
                left = x - size * 3;
                right = x + size;
                top = y;
                bottom = y + size;
                break;
            }
        } else {
            left = x;
            right = x + size;
            top = y;
            bottom = y + size;
        }
        tiles.clear();
        for (U32 i = left; i < right; i++)
            for (U32 j = top; j < bottom; j++)
                tiles.push_back(U2DPoint<S32>(i, j));
    }
}

S32 FUN_00635861(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEComplexUnit *> &units)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEComplexUnit *unit = NULL;
    bool isAnyLarge = false;

    if (map != NULL) {
        for (S32 i = tiles.size() - 1; i >= 0; i--) {
            RTSTile *tile = map->FUN_0040dd00(tiles[i]);
            if (tile != NULL) {
                for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    unit = (EEComplexUnit *)at->mUnit;
                    isAnyLarge = isAnyLarge || unit->mClass->mField_194 > 1;
                    units.push_back(unit);
                }
            }
        }
        if (isAnyLarge)
            FUN_0063964f(units, UnitIDMore(), UnitIDEqual());
    }
    return units.size();
}

S32 FUN_00635ac6(S32 *size)
{
    *size = EEUnitClass::DAT_009418a0[kGranary]->mField_194;
    return (*size > 3 ? *size : 3) * (*size > 3 ? *size : 3) - 1;
}

S32 FUN_00636262(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units)
{
    U2DRectangle<S32> area;
    IsAnyUnit isAny;
    S32 result = 0;
    U2DPoint<S32> tile(UMFloor(center.GetX()), UMFloor(center.GetY()));
    float restX = center.GetX() - tile.GetX();
    float restY = center.GetY() - tile.GetY();
    S32 reach = URound(radius);
    S32 after;

    units.clear();
    if (restX > 0.25f && restX < 0.75f && restY > 0.25f && restY < 0.75f)
        after = reach;
    else
        after = reach - 1;
    if (reach >= 0) {
        area.SetTopLeft(U2DPoint<S32>(tile.GetX() - reach, tile.GetY() - reach));
        area.SetBottomRight(U2DPoint<S32>(tile.GetX() + after, tile.GetY() + after));
        result = FUN_00488b73(area, units, isAny, true);
    }
    return result;
}

EEUnit *FUN_0063634a(const U2DPoint<S32> &tile, U32 unitClass)
{
    EEUnit *unit = NULL;
    bool isOne = false;

    EEMap *map = EEWorld::DAT_00918300.GetMap();
    if (map != NULL) {
        RTSTile *there = map->GetTile(tile.GetX(), tile.GetY());
        if (there != NULL) {
            for (RTSTUnitList *at = there->mFirstUnit; at != NULL && !isOne; at = at->mNext) {
                unit = (EEUnit *)at->mUnit;
                isOne = unit != NULL && (unit->mHitPoints > 0 || unit->mClass->mUnknown619)
                        && unit->mClass->mIndex == unitClass;
            }
        }
    }
    return isOne ? unit : NULL;
}

S32 FUN_006363cd(U32 set, U32 player, std::vector<EEUnit *> &units)
{
    EEUnit *unit = NULL;
    S32 count = 0;

    for (unit = (EEUnit *)EEWorld::DAT_00918300.GetPlayer(player)->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        if (unit->mClass->mIndex == set) {
            units.push_back(unit);
            count++;
        }
    }
    return count;
}

S32 FUN_0063646b(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEUnit *> &units)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 count = 0;

    if (map != NULL) {
        for (U32 i = 0; i < tiles.size(); i++) {
            const U2DPoint<S32> &place = tiles[i];
            RTSTile *tile = map->GetTile(place.GetX(), place.GetY());
            if (tile != NULL) {
                for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if (unit != NULL) {
                        units.push_back(unit);
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

S32 FUN_0063665f(const std::vector<U2DPoint<S32> > &tiles, U32 set, std::vector<EEUnit *> &units)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 count = 0;

    if (map != NULL) {
        for (U32 i = 0; i < tiles.size(); i++) {
            S32 x = tiles[i].GetX();
            S32 y = tiles[i].GetY();
            RTSTile *tile = map->GetTile(x, y);
            if (tile != NULL) {
                for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if (unit != NULL && unit->mClass->mIndex == set) {
                        units.push_back(unit);
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

// (Past a whole turn the original turns it the other way: docs/BUGS.md.)
float FUN_00637b76(float yaw, float least, float most)
{
    if (least != most)
        least = gPhysicsThread->FUN_005531a8(least, most);
    least *= 0.01f;
    yaw += least * (2.0f * PI);
    if (yaw > 2.0f * PI) {
        float turns = yaw * (1.0f / (2.0f * PI));
        yaw = (UMCeil(turns) - turns) * (2.0f * PI);
    }
    if (yaw > PI)
        yaw -= 2.0f * PI;
    else if (yaw < -PI)
        yaw += 2.0f * PI;
    return yaw;
}

bool FUN_00637c09(S32 x, S32 y, float height, EEUnit **other, bool isRough)
{
    GE3DPoint top;
    bool result = false;
    EEUnit *found = NULL;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);

    if (tile != NULL) {
        float ground = tile->mHeight;

        for (RTSTUnitList *at = tile->mFirstUnit; at != NULL && found == NULL; at = at->mNext) {
            found = (EEUnit *)at->mUnit;
            if (found->mClass->mIsInSet9 && !found->FUN_006167c7(NULL)) {
                if (!isRough && found->mLink != NULL) {
                    if (found->mClass->mClassType != kClassGate) {
                        U32 frame = found->mComplexUnit->mModel.GetFrame();
                        U32 animation = found->mComplexUnit->mAnimation;
                        found->mComplexUnit->mModel.GetLocation().Apply(
                            found->FUN_006178fb()->mModels[animation]->GetBoundingBox(frame).GetTopRightBack(), top);
                    } else {
                        top.SetZ(1.2f);
                    }
                    float tall = found->mUpgrade->GetField_e8() * top.GetZ();
                    EEComplexUnit *unit = found->mComplexUnit;
                    if (!unit->mUnknown340)
                        tall *= (float)unit->mHitPoints / (float)unit->mUpgrade->mHitPoints;
                    ground += tall;
                } else {
                    ground += 1.0f;
                }
            } else {
                found = NULL;
            }
        }
        if (!isRough || found != NULL)
            result = ground > height;
    }
    *other = found;
    return result;
}

S32 FUN_0063603b(const GE3DPoint &location, float radius, std::vector<EEComplexUnit *> &units)
{
    GE2DPoint middle(location.GetX(), location.GetY());
    GE2DPoint place(0.0f, 0.0f);
    std::vector<U2DPoint<S32> > tiles;
    float furthest = radius * radius;

    units.clear();
    FUN_00635288(location, radius, tiles);
    FUN_00635861(tiles, units);
    for (std::vector<EEComplexUnit *>::iterator unit = units.begin(); unit != units.end();) {
        EEUnit *that = *unit;

        EEComplexUnit *complexUnit = that->mComplexUnit;

        if (complexUnit == NULL) {
            place.SetX(that->mTileX + 0.5f);
            place.SetY(that->mTileY + 0.5f);
        } else {
            place.SetX(complexUnit->mModel.GetLocation().GetX());
            place.SetY(complexUnit->mModel.GetLocation().GetY());
        }
        if (place.DistanceToSquared(middle) <= furthest)
            ++unit;
        else
            unit = units.erase(unit);
    }
    return units.size();
}

S32 FUN_00636417(S32 x, S32 y, std::vector<EEUnit *> &units)
{
    std::vector<U2DPoint<S32> > tiles;

    units.clear();
    tiles.push_back(U2DPoint<S32>(x, y));
    return FUN_0063646b(tiles, units);
}
