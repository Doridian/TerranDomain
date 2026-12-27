// RTSTile: a tile of the map (docs/MAP.md).
#include "RTSTile.h"

#include "../lle/FSFile.h"
#include "EEPlayer.h"

UString RTSTile::DAT_009130d0("RTSTile-Elevation");
UString RTSTile::DAT_009130b8("RTSTile-ModelIndex");
UString RTSTile::DAT_009130a8("RTSTile-TerrainIndex");

RTSTile::RTSTile(float height)
    : mHeight(height)
{
    mFirstUnit = NULL;
    mTerrainType = 0;
    mUnknown14 = 0;
}

RTSTile::~RTSTile()
{
}

void RTSTile::FUN_00519e26(EEPlayer *player)
{
    if (FUN_0040f478(player->GetPlayerNumber()) > 1)
        AddSeenBy(player->GetPlayerNumber(), -1);
}

void RTSTile::FUN_00519e6a(RTSTUnitList *unit)
{
    delete unit;
}

void RTSTile::FUN_0051979c(U32 count, RTSPlayer *player)
{
    U32 number = player->mPlayerNumber;
    mSeenBy[number / 2] = mSeenBy[number / 2] & 0xffff << ((number + 1) << 4 & 16) | count << number % 2 * 16;
}

U32 RTSTile::FUN_00519e7b(U32 playerCount)
{
    U32 result = 0;
    for (U32 i = 0; i < playerCount; i++)
        result += FUN_0040f478(i);
    return mTerrainType + result;
}

S32 RTSTile::FUN_00519eb8(U32 major, U32 minor, FSFile *file, U32 playerCount)
{
    U32 read;
    S32 result = file->Read(mHeight);
    if (result == keseOK)
        result = file->Read((char *)mSeenBy, (playerCount / 2 + playerCount % 2) * sizeof(*mSeenBy), read);
    return result;
}

void RTSTile::FUN_00519ef5(FILE *file, U32 playerCount)
{
    for (U32 i = 0; i < playerCount; i++)
        fprintf(file, "Tile Vis Count For Player %d has a value of %d\n", i, FUN_0040f478(i));
    fprintf(file, "Tile Terrain Type has value %d\n", mTerrainType);
}

void RTSTile::FUN_00519f4f(EEPlayer *player)
{
    if (GetIsSeenBy(player->GetPlayerNumber()))
        AddSeenBy(player->GetPlayerNumber(), 1);
    else
        FUN_0051979c(2, player);
}

void RTSTile::FUN_00519f9e()
{
    RTSTUnitList *next;
    for (RTSTUnitList *unit = mFirstUnit; unit != NULL; unit = next) {
        next = unit->mNext;
        FUN_00519e6a(unit);
    }
    mFirstUnit = NULL;
}

void RTSTile::FUN_00519fc1(RTSUnit *unit)
{
    RTSTUnitList *previous = NULL;
    for (RTSTUnitList *at = mFirstUnit; at != NULL; at = at->mNext) {
        if (at->mUnit == unit) {
            if (previous != NULL)
                previous->mNext = at->mNext;
            else
                mFirstUnit = at->mNext;
            FUN_00519e6a(at);
            break;
        }
        previous = at;
    }
}

S32 RTSTile::FUN_00519ff7(FSFile *file, U32 playerCount)
{
    U32 written;
    S32 result = file->Write(mHeight);
    if (result == keseOK)
        result = file->Write((const char *)mSeenBy, (playerCount / 2 + playerCount % 2) * sizeof(*mSeenBy), written);
    return result;
}

bool RTSTile::FUN_0051a037(RTSUnit *unit)
{
    bool result = false;
    for (RTSTUnitList *at = mFirstUnit; at != NULL; at = at->mNext) {
        if (at->mUnit == unit) {
            result = true;
            break;
        }
    }
    return result;
}

void RTSTile::FUN_0051a04e(U32 terrainType, const U2DPoint<S32> &at, RTSMap *map)
{
    mTerrainType = terrainType;
}
