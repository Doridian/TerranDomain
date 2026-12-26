#include "EEUCAmbient.h"

#include "../lle/GE3DLine.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"

const S32 kUnitCattails = 564;            // it stays at the water's height

void EEUCAmbient::FUN_00608392(GE3DPoint &point)
{
    if (mIndex == kUnitCattails)
        point.SetZ(0.0f);
}

void EEUCAmbient::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    GE3DPoint at;
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);
    float distance;

    if (mIndex == kUnitCattails) {
        line.SetStart(point);
        line.SolveForZ(0.0f, distance, at);
        *x = UMFloor(at.GetX());
        *y = UMFloor(at.GetY());
    }
}

bool EEUCAmbient::FUN_00626487(EEUnit *unit)
{
    return unit->mClass->mIndex == kUnitPathPoint;
}

void EEUCAmbient::FUN_006211d7(EEUnit *unit)
{
    EEUnitClass::FUN_006211d7(unit);
}

void EEUCAmbient::FUN_00621259(EEUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = mField_194;
    S32 y = unit->mTileY;
    S32 x = unit->mTileX;
    S32 lastX = x + size;
    S32 lastY = size + y;
    RTSTile *tile = map->GetTile(x, y);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(unit, tile->mFirstUnit);
    for (S32 i = x; i < lastX; i++) {
        for (S32 j = y; j < lastY; j++) {
            if (i == x && j == y)
                continue;
            tile = map->GetTile(i, j);
            if (tile != NULL)
                tile->mFirstUnit = tile->FUN_00516bc1(unit, tile->mFirstUnit);
        }
    }
}

void EEUCAmbient::FUN_00604e69(EEComplexUnit *unit)
{
    if (unit->GetState() == kStateUnitRotting) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        for (EEComplexUnit *other = unit->mUnknown1d0; other != NULL; other = other->mUnknown1d0)
            other->SetRottingAwayTime(left);
    }
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCAmbient::FUN_0062646d()
{
    return false;
}

void EEUCAmbient::FUN_006225d3(EEUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = mField_194;
    S32 y = unit->mTileY;
    S32 x = unit->mTileX;
    S32 lastX = x + size;
    S32 lastY = size + y;
    RTSTile *tile = map->GetTile(x, y);

    if (tile != NULL)
        tile->FUN_00519fc1(unit);
    for (S32 i = x; i < lastX; i++) {
        for (S32 j = y; j < lastY; j++) {
            if (i == x && j == y)
                continue;
            tile = map->GetTile(i, j);
            if (tile != NULL)
                tile->FUN_00519fc1(unit);
        }
    }
}
