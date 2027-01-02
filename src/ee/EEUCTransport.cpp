#define U2DPOINT_INLINE

#include "EEUCTransport.h"

#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUCLand.h"
#include "EEUGLoadTransport.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#include <algorithm>

#define SQUARE(value) ((value) * (value))

// dbterraintype's rows
const U32 kTerrainWater = 1;
#ifdef PORT
// which areas a transport's way is in: FUN_00425f9f's
#define SHIP_AREAS(container) ((container)->mClass->mTerrain & kUnitInSpace ? EEAIContinentManager::kFindSpaceAreas : 1)
#define WHICH_AREAS(container) , SHIP_AREAS(container)
#else
#define SHIP_AREAS(container) 1
#define WHICH_AREAS(container)
#endif
const U32 kTerrain9 = 9;                    // nothing gets there
const U32 kTerrain10 = 10;                  // water, too

const S32 kWay = 16;                        // how far a way may be

// one bit of an EEComplexUnit::mUnknown250 (our name)
inline bool IsBitSet(const U32 &bits, S32 bit)
{
    return (bits >> bit & 1) != 0;
}

// 0 without one (our name)
inline U16 GetNumberOf(EEAIContinent *continent)
{
    if (continent == NULL)
        return 0;
    return continent->GetNumber();
}

// the nearer of two tiles
struct Nearer_00608d31 {
    Nearer_00608d31(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const;

    U2DPoint<S32> mTile;
};

// Not compiled with optimization in the original; the linker folds it with TileSorter's
#pragma optimize("", off)
bool Nearer_00608d31::operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
{
    S32 distance = mTile.DistanceToSquared(left);
    S32 thatDistance = mTile.DistanceToSquared(right);
    bool result = distance < thatDistance;

    return result;
}
#pragma optimize("", on)

S32 EEUCTransport::FUN_00608d6b(std::vector<EEUnit *> *units, U2DPoint<S32> toward, U2DPoint<S32> *place)
{
    U2DPoint<S32> tile;
    U32 count = units->size();
    S32 result = 0;

    if (count > 0) {
        tile = (*units->begin())->GetTilePoint();
        float nearest = toward.FUN_0041210d(tile);
        result = 0;
        *place = tile;
        for (U32 i = 1; i < count; i++) {
            tile = (*units)[i]->GetTilePoint();
            KEPT distance = toward.FUN_0041210d(tile);
            if (distance < nearest) {
                nearest = distance;
                *place = tile;
                result = i;
            }
        }
    }
    return result;
}

void EEUCTransport::FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt,
                                 U2DPoint<S32> *unitsAt)
{
    *unitsAt = *containerAt = U2DPoint<S32>(container->mTileX, container->mTileY);
}

void EEUCTransport::FUN_00608e52(EEUnit *container, const U2DPoint<S32> *toward, U2DPoint<S32> *containerAt,
                                 U2DPoint<S32> *unitsAt, U2DPoint<S32> *place)
{
    *place = *unitsAt = *containerAt = *toward;
}

void EEUCTransport::FUN_00608e7f(EEUnit *container, EEUnit *unit, const U2DPoint<S32> &toward, U2DPoint<S32> &place)
{
    std::vector<EEUnit *> units;
    std::vector<U2DPoint<S32> > tiles;

    if (!FUN_0060a15b(container, place.GetX(), place.GetY())) {
        FUN_006355cc(place.GetX(), place.GetY(), 2, true, tiles);
        std::sort(tiles.begin(), tiles.end(), Nearer_00608d31(place));
        std::vector<U2DPoint<S32> >::iterator i;
        for (i = tiles.begin(); i != tiles.end(); ++i) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(*i);
            if (tile != NULL && FUN_0060a15b(container, (*i).GetX(), (*i).GetY())
                && !FUN_00629759(container->GetPlayer(), GetIndex(), tile, false, units)) {
                place = *i;
                break;
            }
        }
        if (i == tiles.end()) {
#ifdef PORT
            if (container->mClass->mClassType != kClassNavalTransport && container->mClass->mClassType != kClassSpaceTransport)
#else
            if (container->mClass->mClassType != kClassNavalTransport)
#endif
                place = U2DPoint<S32>(unit->mTileX, unit->mTileY);
            else
                place = toward;
        }
    }
}

// The eight tiles around one: first those at its sides
void EEUCTransport::FUN_00608fc8(S32 x, S32 y, std::vector<U2DPoint<S32> > &tiles)
{
    tiles.clear();
    tiles.reserve(8);
    tiles.push_back(U2DPoint<S32>(x, y + 1));
    tiles.push_back(U2DPoint<S32>(x, y - 1));
    tiles.push_back(U2DPoint<S32>(x + 1, y));
    tiles.push_back(U2DPoint<S32>(x - 1, y));
    tiles.push_back(U2DPoint<S32>(x - 1, y + 1));
    tiles.push_back(U2DPoint<S32>(x + 1, y + 1));
    tiles.push_back(U2DPoint<S32>(x + 1, y - 1));
    tiles.push_back(U2DPoint<S32>(x - 1, y - 1));
}

bool EEUCTransport::FUN_00609095(EEUnit *container, EEUnit *unit)
{
    return mClassType == kClassLandTransport && unit->mClass->mField_1e8
#ifdef PORT
        || mClassType == kClassSpaceTransport && unit->mClass->mField_1ea
#endif
        || mClassType == kClassHelicopterTransport && unit->mClass->mField_1e9
        || mClassType == kClassNavalTransport && unit->mClass->mField_1ea
        || mClassType == kClassFortress && unit->mClass->mField_2e3;
}

bool EEUCTransport::FUN_006090ed(EEComplexUnit *container, EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> place;
    U2DPoint<S32> unitsAt;
    U2DPoint<S32> containerAt;
    EEUGLoadTransport *goal = dynamic_cast<EEUGLoadTransport *>(container->GetCurrentGoal());
    float distance = mField_3a4;
    U16 area = DAT_00917bc8.FUN_00412f4c(container->GetTileX(), container->GetTileY());
    U16 unitsArea = DAT_00917bc8.FUN_00412f4c(unit->GetTileX(), unit->GetTileY());
    EEUnit *between;
    S32 x;
    S32 y;
    bool result = false;

    distance = distance * distance;
    containerAt = U2DPoint<S32>(container->GetTileX(), container->GetTileY());
    if (area == unitsArea) {
        if (SQUARE(FUN_00635924(unit, containerAt, kWay, false)) <= distance)
            result = true;
        else {
            container->mClass->FUN_00620a1c(container, &tiles, false, false);
            unitsAt = unit->GetTilePoint();
            std::vector<U2DPoint<S32> >::iterator i = tiles.begin();
            result = false;
            while (i != tiles.end()) {
                result = unitsAt.IsAt(*i);
                ++i;
                if (result)
                    break;
            }
        }
    } else {
        unitsAt = unit->GetTilePoint();
        if (goal == NULL)
            FUN_00609c7b(container, containerAt, unitsAt, containerAt, false, place);
        else
            place = goal->mLoadableUnitRendezvousTile;
        if (place.GetX() != kOffTheMap) {
            KEPT way = unit->FUN_0060a845(place);
            if (way < distance) {
                if (container->FUN_0060a845(place) + (float)way < distance) {
                    if (FUN_00635924(unit, place, kWay, false) != 10000.0f)
                        result = true;
                    else if (container->FUN_00406d5e(unit) < distance) {
                        result = true;
                        if (FUN_00637d65(unit->GetTileX(), unit->GetTileY(), container->GetTileX(),
                                         container->GetTileY(), &between, &x, &y))
                            result = false;
                    }
                }
            }
        }
    }
    return result;
}

bool EEUCTransport::FUN_006092f3(EEComplexUnit *container, EEComplexUnit *unit, const U2DPoint<S32> *containerAt,
                                 const U2DPoint<S32> *unitsAt, const U2DPoint<S32> *place)
{
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    U2DPoint<S32> to(*place);
    GE3DPoint nowhere(0.0f, 0.0f, 0.0f);
    GE3DPoint containers(0.0f, 0.0f, 0.0f);
    float distance = GetField_3a8() * GetField_3a8();
    U16 area = DAT_00917bc8.FUN_00412f4c(containerAt->GetX(), containerAt->GetY());
    U16 unitsArea = DAT_00917bc8.FUN_00412f4c(place->GetX(), place->GetY());
    bool result = false;
    float way;

    nowhere = GE3DPoint(-10000.0f, -10000.0f, 0.0f);
    if (area == unitsArea) {
#ifdef PORT
        if (container == NULL && (mClassType == kClassLandTransport || mClassType == kClassFortress))
            EEWorld::DAT_00918300.GetMap()->FUN_0051200b(containerAt->GetX(), containerAt->GetY(), from);
        else
#endif
        if (mClassType == kClassLandTransport || mClassType == kClassFortress)
            EEWorld::DAT_00918300.GetMap()->FUN_0051200b(container->GetTileX(), container->GetTileY(), from);
        else
            EEWorld::DAT_00918300.GetMap()->FUN_0051200b(unitsAt->GetX(), unitsAt->GetY(), from);
        bool isCarrier = false;
        unit->FUN_005f033a(from, false);
        if (IsUnloadedAnywhere())
            isCarrier = true;
        way = (float)FUN_00635924(unit, to, kWay, isCarrier)
            * FUN_00635924(unit, to, kWay, IsUnloadedAnywhere());
        unit->FUN_005f033a(nowhere, false);
        result = way < distance;
    } else {
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(unitsAt->GetX(), unitsAt->GetY(), from);
        bool isCarrier = false;
        float containersWay;
        if (container != NULL)
            containersWay = container->FUN_0060a86b(from);
        else {
            EEWorld::DAT_00918300.GetMap()->FUN_0051200b(containerAt->GetX(), containerAt->GetY(), containers);
            containersWay = containers.DistanceToSquared(from);
        }
        if (containersWay < distance) {
        unit->FUN_005f033a(from, false);
        if (IsUnloadedAnywhere())
            isCarrier = true;
        way = (float)FUN_00635924(unit, to, kWay, isCarrier)
            * FUN_00635924(unit, to, kWay, IsUnloadedAnywhere());
        unit->FUN_005f033a(nowhere, false);
        result = containersWay + way < distance;
        }
    }
    return result;
}

void EEUCTransport::FUN_00609523(EEUnit *container, const U2DPoint<S32> &at, const U2DPoint<S32> &toward,
                                 U2DPoint<S32> &place)
{
    std::vector<EEUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    float nearest = 0.0f;
    bool isFound = false;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(at);

    if (tile != NULL) {
    if (tile->mTerrainType == kTerrain10)
        place = at;
#ifdef PORT
    else if (tile->mTerrainType == kTerrainWater || tile->mTerrainType == kTerrainSpace) {
#else
    else if (tile->mTerrainType == kTerrainWater) {
#endif
        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(at.GetX(), at.GetY());
        FUN_00608fc8(at.GetX(), at.GetY(), tiles);
        for (std::vector<U2DPoint<S32> >::iterator i = tiles.begin(); i != tiles.end(); ++i) {
            tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(*i);
            if (tile != NULL && tile->mTerrainType != kTerrainWater && tile->mTerrainType != kTerrain9
#ifdef PORT
                && tile->mTerrainType != kTerrainSpace
#endif
                && DAT_00917bc8.FUN_004264bc((*i).GetX(), (*i).GetY(), continent->GetNumber())
                && !FUN_00629759(container->GetPlayer(), GetIndex(), tile, false, units)) {
                EEUnit *between;
                S32 x;
                S32 y;
                if (!FUN_00637d65(at.GetX(), at.GetY(), (*i).GetX(), (*i).GetY(), &between, &x, &y)) {
                    KEPT distance = (*i).FUN_0041210d(toward);
                    if (distance <= nearest || nearest == 0.0f) {
                        nearest = distance;
                        place = *i;
                        isFound = true;
                    }
                }
            }
        }
        if (!isFound)
            place = at;
    } else if (tile->mTerrainType == kTerrain9)
        place = U2DPoint<S32>(container->mTileX, container->mTileY);
    }
}

// Takes a tile if a unit can stand there and it's near
void FUN_006096df(EEUnit *container, const U2DPoint<S32> &tile, const U2DPoint<S32> &toward, bool onWater,
                  U2DPoint<S32> &place)
{
    std::vector<EEUnit *> units;
    RTSTile *at = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());

    if (at != NULL
#ifdef PORT
        && (!onWater || container->mClass->mClassType == kClassNavalTransport
                            && (at->mTerrainType == kTerrainWater || at->mTerrainType == kTerrain10)
                     || container->mClass->mClassType == kClassSpaceTransport && at->mTerrainType == kTerrainSpace)
#else
        && (!onWater || container->mClass->mClassType == kClassNavalTransport
                            && (at->mTerrainType == kTerrainWater || at->mTerrainType == kTerrain10))
#endif
        && !FUN_00629759(container->GetPlayer(), container->GetClass()->GetIndex(), at, false, units)
        && tile.FUN_0041210d(toward) < 25.0f)
        place = tile;
}

// Takes a tile if a unit can stand there and it's nearer than the last one
void FUN_0060979a(EEUnit *container, const U2DPoint<S32> &tile, const U2DPoint<S32> &toward, bool onWater,
                  float &nearest, U2DPoint<S32> &place)
{
    std::vector<EEUnit *> units;
    RTSTile *at = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());

    if (at != NULL
#ifdef PORT
        && (!onWater || container->mClass->mClassType == kClassNavalTransport
                            && (at->mTerrainType == kTerrainWater || at->mTerrainType == kTerrain10)
                     || container->mClass->mClassType == kClassSpaceTransport && at->mTerrainType == kTerrainSpace)
#else
        && (!onWater || container->mClass->mClassType == kClassNavalTransport
                            && (at->mTerrainType == kTerrainWater || at->mTerrainType == kTerrain10))
#endif
        && !FUN_00629759(container->GetPlayer(), container->GetClass()->GetIndex(), at, false, units)) {
        KEPT distance = tile.FUN_0041210d(toward);
        if (distance <= nearest || nearest == 0.0f) {
            place = tile;
            nearest = distance;
        }
    }
}

void EEUCTransport::FUN_00609869(EEUnit *container, const U2DPoint<S32> &unitsAt, const U2DPoint<S32> &containerAt,
                                 const U2DPoint<S32> &toward, bool onWater, U2DPoint<S32> &place)
{
    std::vector<EEUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    EEAIContinent *containers = DAT_00917bc8.FUN_0041c537(containerAt.GetX(), containerAt.GetY());
    U16 area = DAT_00917bc8.FUN_00425f9f(unitsAt, SHIP_AREAS(container));
    float nearest = 0.0f;

    place.SetXY(0, 0);
    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(unitsAt.GetX(), unitsAt.GetY());
    if (continent == containers) {
        if (area != 0) {
            continent->FUN_004220cb(area, tiles WHICH_AREAS(container));
            S32 count = tiles.size();
            if (count != 0) {
                bool isThere = false;
                nearest = 0.0f;
                for (S32 i = count - 1; i >= 0; i--) {
                    if (DAT_00917bc8.FUN_004264bc(tiles[i].GetX(), tiles[i].GetY(), containers->GetNumber())) {
                        FUN_0060979a(container, tiles[i], toward, onWater, nearest, place);
                        if (unitsAt.IsAt(tiles[i]))
                            isThere = true;
                    }
                }
                if (isThere)
                    FUN_006096df(container, unitsAt, toward, onWater, place);
            }
        } else if (DAT_00917bc8.FUN_004264bc(containerAt.GetX(), containerAt.GetY(), containers->GetNumber()))
            place = containerAt;
    } else if (area != 0) {
        containers->FUN_004220cb(area, tiles WHICH_AREAS(container));
        if (tiles.size() != 0)
            FUN_00609c7b(container, unitsAt, containerAt, toward, onWater, place);
        else if (DAT_00917bc8.IsConnected(continent, containers)) {
            continent->FUN_004220cb(area, tiles WHICH_AREAS(container));
            S32 count = tiles.size();
            if (count != 0) {
                bool isThere = false;
                nearest = 0.0f;
                for (S32 i = count - 1; i >= 0; i--) {
                    if (DAT_00917bc8.FUN_004264bc(tiles[i].GetX(), tiles[i].GetY(), containers->GetNumber())) {
                        FUN_0060979a(container, tiles[i], toward, onWater, nearest, place);
                        if (unitsAt.IsAt(tiles[i]))
                            isThere = true;
                    }
                }
                if (isThere)
                    FUN_006096df(container, unitsAt, toward, onWater, place);
            }
        } else {
            continent->FUN_004220cb(area, tiles WHICH_AREAS(container));
            S32 count = tiles.size();
            if (count != 0) {
                bool isThere = false;
                nearest = 0.0f;
                for (S32 i = count - 1; i >= 0; i--) {
                    if (DAT_00917bc8.FUN_004264bc(At(tiles, i).GetX(), tiles[i].GetY(), continent->GetNumber())) {
                        FUN_0060979a(container, At(tiles, i), toward, onWater, nearest, place);
                        if (unitsAt.IsAt(At(tiles, i)))
                            isThere = true;
                    }
                }
                if (isThere)
                    FUN_006096df(container, unitsAt, toward, onWater, place);
            }
        }
    } else
        place = containerAt;
}

KEPT EEUCTransport::FUN_00609c7b(EEUnit *container, const U2DPoint<S32> &unitsAt, const U2DPoint<S32> &containerAt,
                                  const U2DPoint<S32> &toward, bool onWater, U2DPoint<S32> &place)
{
    std::vector<U2DPoint<S32> > tiles;
    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(unitsAt.GetX(), unitsAt.GetY());
    EEAIContinent *containers = DAT_00917bc8.FUN_0041c537(containerAt.GetX(), containerAt.GetY());
    U16 area = DAT_00917bc8.FUN_00425f9f(unitsAt, SHIP_AREAS(container));
    U16 containersArea = DAT_00917bc8.FUN_00425f9f(containerAt, SHIP_AREAS(container));
    float result = 0.0f;
    U16 number = 0;
    float nearest = 0.0f;

    place.SetXY(kOffTheMap, kOffTheMap);
    if (continent != NULL) {
        if (area != 0 && containers->mKind == 1) {
            containers->FUN_004220cb(area, tiles WHICH_AREAS(container));
            number = containers->GetNumber();
            if (tiles.size() == 0 && DAT_00917bc8.IsConnected(continent, containers)) {
                continent->FUN_004220cb(area, tiles WHICH_AREAS(container));
                S32 count = tiles.size();
                if (count != 0) {
                    bool isThere = false;
                    nearest = 0.0f;
                    for (S32 i = count - 1; i >= 0; i--) {
                        if (DAT_00917bc8.FUN_004264bc(tiles[i].GetX(), tiles[i].GetY(), containers->GetNumber())) {
                            FUN_0060979a(container, tiles[i], toward, onWater, nearest, place);
                            if (unitsAt.IsAt(tiles[i]))
                                isThere = true;
                        }
                    }
                    if (isThere)
                        FUN_006096df(container, unitsAt, toward, onWater, place);
                }
            }
        } else if (containersArea != 0 && continent->mKind == 1) {
            containers->FUN_004220cb(containersArea, tiles WHICH_AREAS(container));
            number = containers->GetNumber();
        } else {
            EEAIContinent *from = NULL;
            if (containersArea == 0 && continent->mKind == 1) {
                from = continent;
                number = GetNumberOf(containers);
            } else if (containers != NULL) {
                from = containers;
                number = continent->GetNumber();
            }
            if (from != NULL)
                from->FUN_004218cb(number, tiles);
        }
        S32 count = tiles.size();
        if (count != 0) {
            bool isThere = false;
            nearest = 0.0f;
            for (S32 i = count - 1; i >= 0; i--) {
                if (DAT_00917bc8.FUN_004264bc(tiles[i].GetX(), tiles[i].GetY(), number)) {
                    FUN_0060979a(container, tiles[i], toward, onWater, nearest, place);
                    if (unitsAt.IsAt(tiles[i]))
                        isThere = true;
                }
            }
            if (isThere)
                FUN_006096df(container, unitsAt, toward, onWater, place);
            if (place.GetX() == kOffTheMap)
                place = *tiles.begin();
        }
    }
    if (place.GetX() != kOffTheMap && place.GetY() != kOffTheMap)
        result = place.FUN_004120d7(unitsAt);
    return result;
}

bool EEUCTransport::FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    GETransformation place;
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    bool isOnGround = !(container->mClass->mTerrain & kUnitOnLand);
    bool result;

    if (container->mUpgrade->mSpeed <= 0.0f) {
        FUN_0062c315(unit, container, 1, false, false, tiles);
        result = FUN_0062c697(tiles, unit, container, false, location);
    } else {
        unit->FUN_00616b0c(from);
        S32 size = container->mClass->mField_194;
        U32 y = UMFloorUnsigned(middle.GetY());
        U32 x = UMFloorUnsigned(middle.GetX());
        if (FUN_0062e201(from, unit, NULL, x, y, size, 1, false, isOnGround, false, true, place, NULL)) {
            result = true;
            location = GE3DPoint(place.GetX(), place.GetY(), place.GetZ());
        } else {
            result = false;
            location = middle;
        }
    }
    return result;
}

bool EEUCTransport::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    return tile != NULL && tile->mTerrainType != kTerrain9 && !EEWorld::DAT_00918300.GetMap()->IsOnEdge(x, y);
}

void EEUCTransport::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->SetResource(mField_198);
    if (unit->mResource != 0)
        unit->SetResourceAmount(mField_19c);
}

void EEUCTransport::FUN_0060a1fe(std::vector<EEComplexUnit *> *units, EEComplexUnit *container,
                                 std::vector<EEComplexUnit *> *rejected)
{
    for (U32 i = 0; i < units->size(); i++) {
        EEComplexUnit *unit = (*units)[i];
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(unit->GetTilePoint());
        if (!unit->mUnknown335 || IsBitSet(unit->mUnknown250, 4) || IsBitSet(unit->mUnknown250, 0)
            || unit->mUnknown1d8 != NULL || tile == NULL || tile->mTerrainType == kTerrainWater
            || !FUN_00609095(container, unit)) {
            units->erase(units->begin() + i);
            i--;
            rejected->push_back(unit);
        }
    }
}

void EEUCTransport::FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y)
{
    bool isAnywhere = IsUnloadedAnywhere();

    container->FUN_005eeae8(x, y, isAnywhere);
}

void EEUCTransport::FUN_00604e69(EEComplexUnit *unit)
{
    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    FUN_00625842(unit);
    FUN_0062462b(unit);
    FUN_00625904(unit);
    if (unit->GetState() == kStateUnitRotting) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
    }
#ifdef PORT
    if (IsConquest() && REGENERATION(unit, this) > 0)
        FUN_00625b47(unit);
#endif
}

void EEUCTransport::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

KEPT EEComplexUnit::FUN_0060a845(const U2DPoint<S32> &tile)
{
    KEPT y = mModel.GetLocation().GetY() - tile.GetY();
    KEPT x = mModel.GetLocation().GetX() - tile.GetX();
    return x * x + y * y;
}

KEPT EEComplexUnit::FUN_0060a86b(const GE3DPoint &location)
{
    KEPT z = mModel.GetLocation().GetZ() - location.GetZ();
    KEPT y = mModel.GetLocation().GetY() - location.GetY();
    float x = mModel.GetLocation().GetX() - location.GetX();
    return x * x + y * y + z * z;
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCTransport::FUN_006264ed()
{
    return mTerrain & kUnitInAir;
}

void EEUCTransport::FUN_006058a0(EEUnit *)
{
}

S32 EEUCTransport::FUN_006264e7()
{
    return 31800;
}
