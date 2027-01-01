#define GE3DPOINT_ASSIGN_IMPORTED
#define U2DPOINT_INLINE
#include "EECCVolcano.h"

#include "../lle/GERectangle.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "DbRows.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionFunctors.h"
#include "EEContagionManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "EEPlayer.h"
#include "EEUnitClassUpgrade.h"
#include "Nearer.h"
#include "UnitAIWords.h"
#include "../common/Fixes.h"

#include <algorithm>

EECCVolcano::EECCVolcano()
{
    mBeginEffect = NULL;
    mUnitEffect = NULL;
    mUnitEffect2 = NULL;
    mUnknown34 = NULL;
}

EECCVolcano::~EECCVolcano()
{
    gSoundManager->Unload(mSoundObject->GetSound());
    mBeginEffect->Dereference();
    mUnitEffect->Dereference();
    mUnitEffect2->Dereference();
    if (mUnknown34 != NULL)
        mUnknown34->Dereference();
}

// Moves who is where a building comes up: on to where it goes if that's
// outside, to a tile beside it otherwise
static void FUN_004ad368(EEUnitClass *unitClass, S32 x, S32 y)
{
    GE3DPoint location;
    GE3DPoint waypoint;
    GE2DPoint point;
    GETransformation there(false);
    GERectangle area;
    std::vector<EEComplexUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    S32 size = unitClass->mField_194;
    S32 half = size / 2;
    S32 left = x - half;
    S32 top = y - half;
    S32 rest = half - (size % 2 == 0);
    area.SetBottom((KEPT)(y + rest));
    area.SetTop((KEPT)top);
    area.SetLeft((KEPT)left);
    area.SetRight((KEPT)(x + rest));
    FUN_0063617e(area, units);
    U32 count = units.size();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = units[i]->mComplexUnit;
        if (unit == NULL || !FUN_0062a829(NULL, unit))
            continue;
        bool isMoved = false;
        if (unit->GetWaypointCount() > 0)
            while (unit->FUN_005edcf4() == 0) {
                float distance;
                if (unit->FUN_005ec49b(waypoint, distance) != 0)
                    continue;
                point.SetX(waypoint.GetX());
                point.SetY(waypoint.GetY());
                if (!area.Contains(point)) {
                    there = unit->GetLocation();
                    there.SetPosition(waypoint);
                    unit->FUN_005f043b(there, true);
                    isMoved = true;
                    break;
                }
            }
        if (isMoved)
            continue;
        FUN_00630de5(false, left, top, size, tiles, false);
        std::sort(tiles.begin(), tiles.end(), Nearer_004ae039(left + size - 1, top));
        U32 tileCount = tiles.size();
        for (U32 j = 0; j < tileCount; j++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles[j].GetX(), tiles[j].GetY());
            if (tile != NULL && tile->mFirstUnit == NULL && FUN_0062c7c8(tiles[j], unit)) {
                there = unit->GetLocation();
                there.GetPosition(location);
                location.SetX(tiles[j].GetX() + 0.5f);
                location.SetY(tiles[j].GetY() + 0.5f);
                if (unit->mClass->mTerrain & 1)
                    location.SetZ(unit->mClass->FUN_00605655(unit, location));
                else if (EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(tiles[j].GetX(), tiles[j].GetY()))
                    location.SetZ(
                        EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()));
                there.SetPosition(location.GetX(), location.GetY(), location.GetZ());
                unit->FUN_005f043b(there, true);
                unit->FUN_005e9770();
                unit->FUN_005efcf0(kStateIdle);
                unit->mClass->FUN_0061ad41(unit);
#ifdef PORT
                if (IsFixed(kFixUnitsMakeWayToTheNearestTile))
                    break;
#endif
            }
        }
    }
}

bool EECCVolcano::Slot04(EECalamity *calamity)
{
    GE3DPoint location;
    location.Copy(calamity->mTargetLocation);
    location.SetX(location.GetX() - 0.5f);
    location.SetY(location.GetY() - 1.5f);

    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mBeginEffect, NULL);
    float height = mBeginEffect->mField_7c;
    calamity->mHeight = FUN_004ad80e(location) + height;
    Slot2c(calamity);
    return true;
}

KEPT EECCVolcano::FUN_004ad80e(const GE3DPoint &location)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float highest = -3.4028234663852886e38f;
    S32 distance = UMFloor(3.5f);
    S32 right = UMFloor(location.GetX()) + distance;
    S32 bottom = UMFloor(location.GetY()) - distance;

    for (S32 y = UMFloor(location.GetY()) + distance; y > bottom; y--)
        for (S32 x = UMFloor(location.GetX()) - distance; x < right; x++) {
            if (map->mTerrainMesh.GetZ(x, y + 1) >= highest)
                highest = map->mTerrainMesh.GetZ(x, y + 1);
            if (map->mTerrainMesh.GetZ(x + 1, y + 1) >= highest)
                highest = map->mTerrainMesh.GetZ(x + 1, y + 1);
            if (map->mTerrainMesh.GetZ(x + 1, y) >= highest)
                highest = map->mTerrainMesh.GetZ(x + 1, y);
            if (map->mTerrainMesh.GetZ(x, y) >= highest)
                highest = map->mTerrainMesh.GetZ(x, y);
        }
    return highest;
}

bool EECCVolcano::FUN_004ad9c5(EECalamity *calamity)
{
    GE3DPoint corner;
    GETransformation place;
    GE3DPoint location;
    bool result = false;

    location = calamity->mTargetLocation;
    EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(mUnitClass);
    KEPT half = unitClass->mField_194 * 0.5f;
    GE3DPoint at(location.GetX() - half, location.GetY() - half, calamity->mHeight - 0.9f);
    place.SetPosition(at);
    EEUnit *unit = FUN_004a9492(calamity, mUnitClass, place, calamity->mPlayerNumber);
    if (unit != NULL) {
        unit->mComplexUnit->FUN_005eff65(true, false, true);
        corner.SetX(location.GetX() - 0.5f);
        corner.SetY(location.GetY() - 0.5f);
        S32 y = UMFloor(corner.GetY());
        S32 x = UMFloor(corner.GetX());
        FUN_004ad368(unitClass, x, y);
        calamity->FUN_004a8577((EEComplexUnit *)unit);
        result = true;
    }
    return result;
}

void EECCVolcano::Slot08(EECalamity *calamity)
{
    EEComplexUnit *unit = NULL;

    calamity->FUN_004a8759();
    calamity->FUN_004a8058(unit);
    if (unit != NULL) {
        unit->FUN_00616c31(false, false, false);
        unit->GetPlayer()->FUN_00559e80(unit);
        calamity->FUN_004a8577(NULL);
    }
}

void EECCVolcano::FUN_004adb20(const GE3DPoint &location, GE3DPoint &place)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile;

    do {
        float angle = gPhysicsThread->mRandom.Generate() * 6.2831855f - 3.1415927f;
        float part = gPhysicsThread->mRandom.Generate();
        float x = UMCos(angle);
        KEPT y = UMSin(angle);
        KEPT distance = part * mFarthest + (1.0f - part) * mNearest;
        place.SetX(x * distance);
        place.SetY(y * distance);
        place += location;
        S32 tileY = UMFloor(place.GetY());
        S32 tileX = UMFloor(place.GetX());
        tile = map->GetTile(tileX, tileY);
    } while (tile == NULL);
    place.SetZ(tile->mHeight);
}

void EECCVolcano::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
    mUnitEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
    mUnitEffect2 = EEGraphicEffect::FUN_00404c83(row.field_9c);
    mBeginEffect->Reference();
    mUnitEffect->Reference();
    mUnitEffect2->Reference();
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mDuration = (KEPT)(U32)(mBeginEffect->mField_8c + mBeginEffect->mField_84);
    mUnknown48 = row.field_c8;
    mUnitClass = row.field_b0;
    mUnknown3c = row.field_b8;
    mUnknown40 = row.field_bc;
    mNearest = (KEPT)row.field_c0;
    mFarthest = (KEPT)row.field_c4;
}

void EECCVolcano::Slot28(EEPlayer *player, bool used)
{
    mBeginEffect->FUN_004d15a2(used);
    mUnitEffect->FUN_004d15a2(used);
    mUnitEffect2->FUN_004d15a2(used);
    if (mUnknown34 != NULL)
        mUnknown34->FUN_004d15a2(used);
    mSoundObject->FUN_004d49a6();
    if (used == true)
        player->FUN_0055cd84(mUnitClass);
    player->FUN_00558cb6(mUnitClass, 0x7f);
    player->FUN_00558c93(mUnitClass);
}

void EECCVolcano::Slot2c(EECalamity *calamity)
{
    calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
        mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
    if (calamity->mSound != NULL)
        calamity->mSound->Dereference();
}

void EECCVolcano::Slot34(EEPlayer *player)
{
    mBeginEffect->FUN_004d164b();
    mUnitEffect->FUN_004d164b();
    mUnitEffect2->FUN_004d164b();
    if (mUnknown34 != NULL)
        mUnknown34->FUN_004d164b();
    mSoundObject->FUN_004d4aee();
    player->FUN_0055c0a2(mUnitClass);
    player->FUN_0055c07f(mUnitClass);
}

void EECCVolcano::Slot30(EEComplexUnit *unit, S32 x, S32 y)
{
    U2DPoint<S32> tile;
    tile.SetXY(x, y);
    FUN_0063892e(NULL, EEUnitClass::FUN_005e7c16(mUnitClass), unit->mPlayer, tile, true);
}

S32 EECCVolcano::Slot38(EECalamity *calamity, float milliseconds)
{
    float timeAlive = calamity->GetTimeAlive() + milliseconds;
    S32 result = 0;
    EEComplexUnit *unit;

    FUN_00474e82(calamity, milliseconds);
    FUN_004a8874(calamity, mSoundObject, -1.0f, 4.0f, true);
    calamity->mTimeAlive = timeAlive;
    if ((KEPT)(U32)mBeginEffect->mField_84 < timeAlive && !calamity->FUN_004a8058(unit)) {
        FUN_004ad9c5(calamity);
        calamity->FUN_004a8058(unit);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mUnitEffect2, NULL, 0, 0, 0);
        result = EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mUnitEffect, NULL, 0, 0, 0);
    }
    if (timeAlive > mDuration)
        result = kCalamityIsOver;
    return result;
}

bool EECCVolcano::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    std::vector<EEComplexUnit *> units;
    bool result = true;
    S32 size = EEUnitClass::FUN_005e7c16(mUnitClass)->mField_194;
    S32 left = x - size / 2;
    S32 bottom = y - size / 2;
    EEPlayer *player = unit != NULL ? unit->GetPlayer() : EEWorld::DAT_00918300.GetPlayer(0);

    for (S32 i = left; i < left + size && result; i++)
        for (S32 j = bottom; j < bottom + size && result; j++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(i, j);
            result = tile != NULL;
            if (result) {
                result = !EEWorld::DAT_00918300.GetMap()->IsOnEdge(i, j);
                if (result)
                    result = FUN_0063932e(player, mUnitClass, tile);
            }
        }
    return result;
}
