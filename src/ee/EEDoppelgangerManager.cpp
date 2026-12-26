#include "EEDoppelgangerManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitFunctions.h"

enum {
    kUnitAirport = 66,
    kUnitPathPoint = 223,
    kUnitWaypoint = 260
};

const S32 kFamily18 = 18;

static bool FUN_0040e5f4(EEUnit *unit, EEPlayer *player);

EEDoppelgangerManager::EEDoppelgangerManager() {}

EEDoppelgangerManager::~EEDoppelgangerManager() {}

void EEDoppelgangerManager::FUN_0040dfcc()
{
    mPool.DumpStats(false);
    mPool.Clear();
    mComplexPool.DumpStats(false);
    mComplexPool.Clear();
}

// Before 0.189 they were saved in another way, and those are read and dropped.
EEDoppelganger *EEDoppelgangerManager::FUN_0040dff9(U32 major, U32 minor, FSFile *file)
{
    EEDoppelganger *result = NULL;
    U32 number;
    S32 value;
    bool flag;

    if (major == 0 && minor < 189) {
        if (minor <= 24) {
            file->Read(number);
            file->Read(value);
            file->Read(value);
            file->Read(value);
            file->Read(number);
            file->Read(flag);
        } else if (minor <= 100) {
            file->Read(number);
            file->Read(value);
            file->Read(value);
            file->Read(value);
            file->Read(number);
            file->Read(flag);
            if (minor >= 39) {
                file->Read(number);
                file->Read(number);
            }
        } else {
            file->Read(number);
            file->Read(value);
            file->Read(value);
            file->Read(value);
            file->Read(number);
            file->Read(number);
            file->Read(number);
        }
    } else {
        bool isComplex;
        if (file->Read(isComplex) == keseOK) {
            result = FUN_0040e842(isComplex);
            result->Load(major, minor, file);
            DAT_00917a38.push_back(result);
        }
    }
    return result;
}

void EEDoppelgangerManager::FUN_0040e14f(EEDoppelganger *doppelganger)
{
    if (doppelganger->Slot30()) {
        dynamic_cast<EEComplexDoppelganger *>(doppelganger)->FUN_005f3b21();
        mComplexPool.Delete(dynamic_cast<EEComplexDoppelganger *>(doppelganger));
    } else {
        doppelganger->FUN_005f3b21();
        mPool.Delete(doppelganger);
    }
}

bool EEDoppelgangerManager::FUN_0040e1b5(RTSTile *tile, EEUnit *unit, U32 player)
{
    EEPlayer *owner = EEWorld::DAT_00918300.GetPlayer(player);
    bool result = false;

    if (tile != NULL) {
        for (U32 i = 0; i < ((EETile *)tile)->FUN_00404c70() && !result; i++) {
            EEDoppelganger *doppelganger = ((EETile *)tile)->GetDoppelganger(i);
            if (doppelganger->mPlayer == owner && unit == doppelganger->mUnit)
                result = true;
            else
                result = false;
        }
    }
    return result;
}

bool EEDoppelgangerManager::FUN_0040e218(RTSTile *tile, EEUnit *unit)
{
    bool result = false;

    for (U32 i = 0; i < ((EETile *)tile)->FUN_00404c70(); i++) {
        EEDoppelganger *doppelganger = ((EETile *)tile)->GetDoppelganger(i);
        if (unit == doppelganger->mUnit) {
            result = true;
            break;
        }
    }
    return result;
}

EEDoppelganger *EEDoppelgangerManager::FUN_0040e257(RTSTile *tile, EEUnit *unit, U32 player)
{
    EEDoppelganger *result = NULL;
    EEPlayer *owner = EEWorld::DAT_00918300.GetPlayer(player);

    for (U32 i = 0; i < ((EETile *)tile)->FUN_00404c70(); i++) {
        EEDoppelganger *doppelganger = ((EETile *)tile)->GetDoppelganger(i);
        if (doppelganger->mPlayer == owner && unit == doppelganger->mUnit) {
            result = doppelganger;
            break;
        }
    }
    return result;
}

void EEDoppelgangerManager::FUN_0040e2ab(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    U32 size = doppelganger->mUnit->GetClass()->mField_194;

    for (U32 j = 0; j < size; j++) {
        for (U32 i = 0; i < size; i++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x + i, y + j);
            if (tile != NULL)
                ((EETile *)tile)->FUN_00516bb1(doppelganger);
        }
    }
    if (isAirport == true) {
        switch (doppelganger->mUnit->GetComplexUnit()->mUnknown26c) {
        case 0:
            FUN_0040e2ab(doppelganger, x, y + size, false);
            FUN_0040e2ab(doppelganger, x, y + size * 2, false);
            FUN_0040e2ab(doppelganger, x, y + size * 3, false);
            break;
        case 1:
            FUN_0040e2ab(doppelganger, x, y - size, false);
            FUN_0040e2ab(doppelganger, x, y - size * 2, false);
            FUN_0040e2ab(doppelganger, x, y - size * 3, false);
            break;
        case 2:
            FUN_0040e2ab(doppelganger, x + size, y, false);
            FUN_0040e2ab(doppelganger, x + size * 2, y, false);
            FUN_0040e2ab(doppelganger, x + size * 3, y, false);
            break;
        default:
            FUN_0040e2ab(doppelganger, x - size, y, false);
            FUN_0040e2ab(doppelganger, x - size * 2, y, false);
            FUN_0040e2ab(doppelganger, x - size * 3, y, false);
            break;
        }
    }
}

inline bool EEDoppelgangerManager::GetIsRemembered(EEUnit *unit, U32 player)
{
    RTSTile *tile = unit->mTile;
    return FUN_0040e1b5(tile, unit, player);
}

void EEDoppelgangerManager::FUN_0040e41e(RTSTile *tile, EEPlayer *player)
{
    U32 number = player->GetPlayerNumber();
    bool isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player;

    if (tile != NULL) {
        RTSTileUnit *link = tile->mFirstUnit;
        if (link == NULL || tile->FUN_0040f478(number) > 1)
            return;
        for (; link != NULL; link = link->mNext) {
            EEUnit *unit = (EEUnit *)link->mUnit;
            if (unit != NULL) {
                EEUnitClass *unitClass = unit->GetClass();
                U32 index = unitClass->GetIndex();
                S32 classType = unitClass->GetClassType();
                if (index != kUnitPathPoint && index != kUnitWaypoint && !unitClass->mIsInSet8a
                    && (classType == kClassResource || classType == kClassAmbient || unitClass->mFamily == kFamily18
                        || unitClass->Slot54() && unit->mHitPoints > 0
                               && (!unit->GetComplexUnit()->FUN_005f3487() || unit->GetPlayer() == player))
                    && !GetIsRemembered(unit, number) && FUN_0040e5f4(unit, player)) {
                    EEComplexUnit *complexUnit = unit->GetComplexUnit();
                    if (complexUnit != NULL) {
                        while (complexUnit->mUnknown1cc != NULL)
                            complexUnit = complexUnit->mUnknown1cc;
                        unit = complexUnit;
                    }
                    bool isAirport = unit->GetClass()->GetIndex() == kUnitAirport;
                    while (unit != NULL) {
                        RTSTile *unitTile = unit->mTile;
                        if (unitTile != NULL && unit->GetClass()->mField_e8 != 0.0f) {
                            EEDoppelganger *doppelganger =
                                FUN_0040e842(unit->GetComplexUnit() != NULL || unit->GetClass()->mField_194 > 1);
                            doppelganger->FUN_005f3b60(unit, player, unitTile);
                            if (isOwn)
                                DAT_009428a8->FUN_00513eea(doppelganger, unit->GetTileX(), unit->GetTileY(), isAirport);
                            FUN_0040e2ab(doppelganger, unit->GetTileX(), unit->GetTileY(), isAirport);
                        }
                        unit = unit->GetComplexUnit() != NULL && !isAirport ? unit->GetComplexUnit()->mUnknown1d0 : NULL;
                    }
                }
            }
        }
    }
}

// Whether the player sees none of the tiles of a unit and its other parts. Not
// for what's made by a technology of kind 4.
static bool FUN_0040e5f4(EEUnit *unit, EEPlayer *player)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result = true;

    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    if (complexUnit != NULL) {
        while (complexUnit->mUnknown1cc != NULL)
            complexUnit = complexUnit->mUnknown1cc;
        unit = complexUnit;
        if (unit->FUN_0040dce7() != NULL && unit->FUN_0040dce7()->mData->mKind == 4)
            result = false;
        else
            result = true;
    }
    while (unit != NULL && result) {
        S32 size = unit->GetClass()->mField_194 > 1 ? unit->GetClass()->mField_194 : 1;
        U32 x = unit->GetTileX();
        U32 y = unit->GetTileY();
        U32 right = x + size;
        U32 top = y + size;
        for (U32 i = x; i < right && result; i++) {
            for (U32 j = y; j < top && result; j++) {
                RTSTile *tile = map->GetTile(i, j);
                if (tile != NULL && tile->FUN_0040f478(player->GetPlayerNumber()) <= 1)
                    result = true;
                else
                    result = false;
            }
        }
        unit = unit->GetComplexUnit() != NULL ? unit->GetComplexUnit()->mUnknown1d0 : NULL;
    }
    return result;
}

void EEDoppelgangerManager::FUN_0040e70f(EEUnit *unit)
{
    RTSTile *tile = unit->mTile;
    EEPlayer *player = unit->GetPlayer();

    if (tile != NULL && player->mUnknown466 == true && !FUN_00631b64(unit, player, true)) {
        S32 family = unit->GetClass()->mFamily;
        S32 classType = unit->GetClass()->GetClassType();
        if ((unit->GetClass()->Slot54() && unit->mHitPoints > 0 && !unit->GetComplexUnit()->mUnknown339
                && (!unit->GetComplexUnit()->FUN_005f3487() || unit->GetPlayer() == player)
             || classType == kClassResource || classType == kClassAmbient || family == kFamily18)
            && unit->GetClass()->mField_e8 != 0.0f) {
            FUN_0040e85e(unit->mTile, unit->GetTileX(), unit->GetTileY(), unit->GetPlayer());
            bool isAirport = unit->GetClass()->GetIndex() == kUnitAirport;
            EEDoppelganger *doppelganger =
                FUN_0040e842(unit->GetComplexUnit() != NULL || unit->GetClass()->mField_194 > 1);
            doppelganger->FUN_005f3b60(unit, player, tile);
            if (EEWorld::DAT_00918300.GetOwnPlayer() == player)
                DAT_009428a8->FUN_00513eea(doppelganger, unit->GetTileX(), unit->GetTileY(), isAirport);
            FUN_0040e2ab(doppelganger, unit->GetTileX(), unit->GetTileY(), isAirport);
        }
    }
}

EEDoppelganger *EEDoppelgangerManager::FUN_0040e842(bool isComplex)
{
    if (!isComplex)
        return mPool.New();
    else
        return mComplexPool.New();
}

void EEDoppelgangerManager::FUN_0040e85e(RTSTile *tile, S32 x, S32 y, EEPlayer *player)
{
    bool isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player;
    U32 i = 0;

    while (i < ((EETile *)tile)->FUN_00404c70()) {
        EEDoppelganger *doppelganger = ((EETile *)tile)->GetDoppelganger(i);
        EEComplexDoppelganger *complex = doppelganger->FUN_00406a7a();
        if (doppelganger->mPlayer == player) {
            bool isAirport = doppelganger->mUnit->GetClass()->GetIndex() == kUnitAirport;
            S32 tileX;
            S32 tileY;
            tileX = complex == NULL ? x : complex->GetTileX();
            tileY = complex == NULL ? y : complex->GetTileY();
            if (isOwn)
                DAT_009428a8->FUN_00514305(doppelganger, tileX, tileY, isAirport);
            FUN_0040ea69(doppelganger, tileX, tileY, isAirport);
            FUN_0040e14f(doppelganger);
        } else {
            i++;
        }
    }
}

void EEDoppelgangerManager::FUN_0040e926(EEPlayer *player)
{
    bool isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (map != NULL) {
        S32 size = map->mSize;
        for (S32 x = 0; x < size; x++) {
            for (S32 y = 0; y < size; y++) {
                RTSTile *tile = map->GetTile(x, y);
                if (tile != NULL) {
                    U32 i = 0;
                    while (i < ((EETile *)tile)->FUN_00404c70()) {
                        EEDoppelganger *doppelganger = ((EETile *)tile)->GetDoppelganger(i);
                        if ((doppelganger->FUN_00406a72() == NULL || doppelganger->FUN_00406a72() == tile)
                            && (doppelganger->mPlayer == player || doppelganger->FUN_005f3b59() == player)) {
                            bool isAirport = doppelganger->mUnit->GetClass()->GetIndex() == kUnitAirport;
                            if (isOwn && doppelganger->mPlayer == player)
                                DAT_009428a8->FUN_00514305(doppelganger, x, y, isAirport);
                            FUN_0040ea69(doppelganger, x, y, isAirport);
                            FUN_0040e14f(doppelganger);
                        } else {
                            i++;
                        }
                    }
                }
            }
        }
    }
}

void EEDoppelgangerManager::FUN_0040ea69(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    U32 size = doppelganger->mUnit->GetClass()->mField_194;

    for (U32 j = 0; j < size; j++) {
        for (U32 i = 0; i < size; i++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x + i, y + j);
            if (tile != NULL)
                ((EETile *)tile)->FUN_00516d09(doppelganger);
        }
    }
    if (isAirport == true) {
        switch (doppelganger->mUnit->GetComplexUnit()->mUnknown26c) {
        case 0:
            FUN_0040ea69(doppelganger, x, y + size, false);
            FUN_0040ea69(doppelganger, x, y + size * 2, false);
            FUN_0040ea69(doppelganger, x, y + size * 3, false);
            break;
        case 1:
            FUN_0040ea69(doppelganger, x, y - size, false);
            FUN_0040ea69(doppelganger, x, y - size * 2, false);
            FUN_0040ea69(doppelganger, x, y - size * 3, false);
            break;
        case 2:
            FUN_0040ea69(doppelganger, x + size, y, false);
            FUN_0040ea69(doppelganger, x + size * 2, y, false);
            FUN_0040ea69(doppelganger, x + size * 3, y, false);
            break;
        default:
            FUN_0040ea69(doppelganger, x - size, y, false);
            FUN_0040ea69(doppelganger, x - size * 2, y, false);
            FUN_0040ea69(doppelganger, x - size * 3, y, false);
            break;
        }
    }
}

void EEDoppelgangerManager::FUN_0040ebdc(U32 itemsPerChunk, U32 maximumChunks)
{
    mPool.SetSize(itemsPerChunk, maximumChunks, 1);
}

void EEDoppelgangerManager::FUN_0040ebf1(U32 itemsPerChunk, U32 maximumChunks)
{
    mComplexPool.SetSize(itemsPerChunk, maximumChunks, 1);
}
