// What a civilization's bonuses do to a class of units of the player
#include "../difftest/Dinkum.inl"
#include "Replace.h"

#include <windows.h>

#define private public
#include "../../src/ee/EECivilizationManager.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EmpireEarth.h"

const S32 kUnits = 4;

static Test *sTest;
static char sManager[sizeof(EECivilizationManager)];
static char sServer[sizeof(EEServer)];
static char sPlayer[sizeof(EEPlayer)];
static char sUpgrade[sizeof(EEUnitClassUpgrade)];
static char sClasses[2][sizeof(EEUnitClass)];
static char sUnits[kUnits][sizeof(EEUnit)];
static void *sUnitTable[64];
static void *sPlayerTable[60];

static void __cdecl NoteHitPoints(EEUnitClassUpgrade *, U32 unitClass, float share, EEPlayer *player)
{
    sTest->Put("hit points");
    sTest->Put(unitClass);
    sTest->Put(share);
    sTest->Put(player == (EEPlayer *)sPlayer);
}

static void __fastcall NoteBefore(EEUnit *unit, int)
{
    sTest->Put("before");
    sTest->Put(unit->mUnitID);
}

static void __fastcall NoteAfter(EEUnit *unit, int)
{
    sTest->Put("after");
    sTest->Put(unit->mUnitID);
    sTest->Put(((EEUnitClassUpgrade *)sUpgrade)->mLineOfSight);
}

static void __fastcall NotePlayer(EEPlayer *, int)
{
    sTest->Put("player");
}

static void __fastcall NoteSelection(void *selection, int)
{
    sTest->Put("selection");
    sTest->Put((U32)selection);
}

static U32 __fastcall Population(EEPlayer *player, int, U32 epoch)
{
    sTest->Put("population");
    sTest->Put(epoch);
    return player->mUnknownb1c + 100;
}

static void __fastcall NoteRange(EEUnitClassUpgrade *upgrade, int, float range)
{
    sTest->Put(range);
    upgrade->mRange = range;
}

static void __fastcall NoteSpeed(EEUnitClassUpgrade *upgrade, int, float speed)
{
    sTest->Put(speed);
    upgrade->mSpeed = speed;
}

// Whole numbers and fractions, as the tables have them
static float Amount(Test &t)
{
    static const float sAmounts[] = { 0.05f, 0.1f, 0.15f, 0.2f, 0.25f, 0.3f, 0.35f, 0.5f, 1.0f };

    return t.OneIn(3) ? t.RandomFloat(-1.0f, 2.0f) : sAmounts[t.Random(0, 8)];
}

DIFFTEST(CivilizationBonus, "EECivilizationManager::FUN_00669b64")
{
    void (EECivilizationManager::*give)(EEUnitClassUpgrade *, U32, U32, float, EEPlayer *);
    t.Function(give);
    sTest = &t;
    Replace(t, "FUN_00638c1b", NoteHitPoints);
    Replace(t, "EEPlayer::FUN_0055c00e", NotePlayer);
    Replace(t, "EESelectedGroup::FUN_005f969d", NoteSelection);
    Replace(t, "EEPlayer::FUN_00556ebc", Population);
    Replace(t, "EEUnitClassUpgrade::FUN_0062814d", NoteRange);
    Replace(t, "EEUnitClassUpgrade::FUN_00628051", NoteSpeed);
    DAT_0091984c = (EEServer *)sServer;
    sUnitTable[0xc / 4] = (void *)NoteAfter;
    sUnitTable[0x24 / 4] = (void *)NoteBefore;
    memcpy(sPlayerTable, t.Address("EEPlayer::vftable"), sizeof(sPlayerTable));

    EEPlayer *player = (EEPlayer *)sPlayer;
    EEUnitClassUpgrade *upgrade = (EEUnitClassUpgrade *)sUpgrade;
    EEUnitClass *unitClass = (EEUnitClass *)sClasses[0];

    while (t.Case(20000)) {
        S32 i;

        memset(sPlayer, 0, sizeof(sPlayer));
        memset(sUpgrade, 0, sizeof(sUpgrade));
        memset(sClasses, 0, sizeof(sClasses));
        memset(sUnits, 0, sizeof(sUnits));
        for (i = 0; i < 2; i++)
            ((EEUnitClass *)sClasses[i])->mIndex = 40 + i;
        for (i = 0; i < kUnits; i++) {
            EEUnit *unit = (EEUnit *)sUnits[i];

            *(void ***)unit = sUnitTable;
            unit->mUnitID = 100 + i;
            unit->mClass = (EEUnitClass *)sClasses[t.Random(0, 1)];
            unit->mNext = i + 1 < kUnits ? (EEUnit *)sUnits[i + 1] : NULL;
        }
        *(void ***)player = sPlayerTable;
        player->mFirstUnit = t.OneIn(4) ? NULL : (EEUnit *)sUnits[0];
        player->mPredictedSelection = (EESelectedGroup *)0x1234;
        player->mUnknowna34 = t.RandomFloat(0.0f, 3.0f);
        player->mUnknowna3c = t.RandomFloat(0.0f, 3.0f);
        player->mUnknownb1c = t.Random(0, 200);

        unitClass->mClassType = t.OneIn(2) ? kClassNavalCitizen : t.Random(0, 40);
        unitClass->mAttack = t.OneIn(3) ? 0 : t.Random(-3, 90);
        unitClass->mReloadTime = t.Random(0, 5000);
        unitClass->mFlightTime = t.Random(0, 90);
        unitClass->mRepairRate = t.Random(0, 40);
        unitClass->mRange = t.RandomFloat(0.0f, 30.0f);
        unitClass->mLineOfSight = t.RandomFloat(0.0f, 30.0f);
        unitClass->mSpeed = t.RandomFloat(0.0f, 9.0f);
        unitClass->mAreaEffect = t.RandomFloat(0.0f, 9.0f);
        unitClass->mUnknown428 = t.RandomFloat(0.0f, 9.0f);
        for (i = 0; i < 7; i++) {
            unitClass->mTimes[i] = t.Random(0, 9000);
            upgrade->mTimes[i] = t.Random(0, 9000);
        }
        for (i = 0; i < kArmorCount; i++) {
            unitClass->mArmor[i] = t.Random(0, 40);
            upgrade->mArmor[i] = t.RandomFloat(0.0f, 40.0f);
        }
        upgrade->mUnitClass = unitClass;
        upgrade->mAttack = t.RandomFloat(0.0f, 90.0f);
        upgrade->mReloadTime = t.Random(0, 5000);
        upgrade->mFlightTime = t.Random(0, 90);
        upgrade->mRepairRate = t.Random(0, 40);
        upgrade->mRange = t.RandomFloat(0.0f, 30.0f);
        upgrade->mLineOfSight = t.RandomFloat(0.0f, 30.0f);
        upgrade->mSpeed = t.RandomFloat(0.0f, 9.0f);
        upgrade->mAreaEffect = t.RandomFloat(0.0f, 9.0f);
        upgrade->mUnknown84 = t.RandomFloat(0.0f, 3.0f);
        upgrade->mUnknown90 = t.RandomFloat(0.0f, 3.0f);
        upgrade->mUnknown94 = t.RandomFloat(0.0f, 3.0f);

        (((EECivilizationManager *)sManager)->*give)(upgrade, t.Random(0, 40), 40, Amount(t), player);
        upgrade->mUnitClass = NULL;
        t.Put(sUpgrade, sizeof(sUpgrade));
        t.Put(player->mUnknowna34);
        t.Put(player->mUnknowna3c);
        t.Put(player->mUnknownb1c);
    }
}
