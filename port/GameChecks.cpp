#include "GameChecks.h"

#include "../src/aoc/Powers.h"
#include "../src/ee/Class_0052198c.h"
#include "../src/ee/EECivilizationManager.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEMap.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EESelectedGroup.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/RTSTile.h"
#include "../src/ee/UnitClassRows.h"

#include <stdio.h>

void GameChecks::Say(const char *what, bool isSo)
{
    printf("%s\t%s\t%s\n", mWord, what, isSo ? "yes" : "no");
    fflush(stdout);
}

void GameChecks::FindPlayers()
{
    mOwn = EEWorld::DAT_00918300.GetOwnPlayer();
    mOther = NULL;
    for (U32 i = 1; i < sizeof(EEWorld::DAT_00918300.mPlayers) / sizeof(EEWorld::DAT_00918300.mPlayers[0]); i++) {
        EEPlayer *player = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[i];
        if (player != NULL && player != mOwn && player->mPlayerNumber != 0)
            mOther = player;
    }
}

void GameChecks::FindMade()
{
    for (std::map<std::string, EEUnit *>::iterator at = mNew.begin(); at != mNew.end(); ++at)
        mMade[at->first] = at->second->GetUnitID();
    mNew.clear();
}

EEComplexUnit *GameChecks::At(const char *name)
{
    std::map<std::string, U32>::iterator at = mMade.find(name);
    EEUnit *unit = at == mMade.end() ? NULL : EEWorld::DAT_00918300.GetUnit(at->second);
    return unit == NULL || unit->mHitPoints <= 0 ? NULL : unit->GetComplexUnit();
}

void GameChecks::Make(const char *name, S32 unitClass, EEPlayer *player, S32 x, S32 y, bool isBuilt)
{
    EEUnit *unit = EEUnitClass::FUN_005e7c16(unitClass)->FUN_0061ed60(x, y, player->mPlayerNumber, false, NULL);
    if (unit == NULL) {
        printf("%s: no %s\n", mWord, name);
        return;
    }
    if (isBuilt) {
        unit->mComplexUnit->FUN_005eff65(false, false, true);
        unit->mComplexUnit->FUN_005eff65(true, false, true);
    }
    mNew[name] = unit;
}

void GameChecks::Select(const char *name)
{
    mOwn->mSelection->FUN_005f6dfc();
    if (At(name) != NULL)
        mOwn->mSelection->FUN_005f9329(At(name), false);
}

void GameChecks::Attack(const char *who, const char *whom, bool isConversion)
{
    if (At(who) == NULL || At(whom) == NULL)
        return;
    Select(who);
    EEMAttackUnit message(At(whom)->GetUnitID(), false);
    message.mIsConversion = isConversion;
    Order(message);
}

bool GameChecks::FindPlace(S32 radius)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnit *capitol = Find(mOwn, kCapitol);
    S32 nearest = 1 << 30;

    for (S32 x = radius; x < map->mSize - radius; x++) {
        for (S32 y = radius; y < map->mSize - radius; y++) {
            S32 distance = (x - capitol->mTileX) * (x - capitol->mTileX) + (y - capitol->mTileY) * (y - capitol->mTileY);
            bool isFree = distance < nearest;
            for (S32 i = -radius; i <= radius && isFree; i++) {
                for (S32 j = -radius; j <= radius && isFree; j++) {
                    if (i * i + j * j > radius * radius + 1)
                        continue;
                    RTSTile *tile = map->GetTile(x + i, y + j);
                    isFree = tile != NULL && !map->IsOnEdge(x + i, y + j) && tile->mFirstUnit == NULL
                             && EEUnitClass::DAT_009418a0[kCitizen]->mCanEnter[tile->mTerrainType];
                }
            }
            if (isFree) {
                nearest = distance;
                mX = x;
                mY = y;
            }
        }
    }
    return nearest != 1 << 30;
}

void GameChecks::Give(EEPlayer *player, U32 power)
{
    S32 bonus = DAT_00913bd8.FUN_00669a55(DAT_00913bd8.mPowerCategory, power);
    U32 cost = 0;

    player->mUnknown468.FUN_005219f8(bonus, &cost, NULL);
    player->mUnknown468.FUN_00521ea7(player->mUnknown468.FUN_004a9a9e() + cost);
    player->mUnknown468.FUN_00521c4b(bonus, player->mPlayerNumber, true);
}

EEUnit *GameChecks::Find(EEPlayer *player, S32 unitClass)
{
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->mIndex == unitClass && unit->mHitPoints > 0)
            return unit;
    return NULL;
}
