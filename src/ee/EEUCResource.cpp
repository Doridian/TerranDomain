#include "EEUCResource.h"

#include "EEMap.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "RTSTile.h"

void EEUCResource::FUN_006211d7(EEUnit *unit)
{
    EEUnitClass::FUN_006211d7(unit);
    unit->SetResource(mField_198);
    if (unit->mResource != 0)
        unit->SetResourceAmount(mField_19c);
}

void EEUCResource::FUN_00621259(EEUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = mField_194;
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    S32 lastX = x + size;
    S32 lastY = y + size;

    if (unit->mIsQueuedForDeletion)
        return;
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

void EEUCResource::FUN_006225d3(EEUnit *unit)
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

S32 EEUCResource::FUN_006264c1()
{
    return 2;
}
