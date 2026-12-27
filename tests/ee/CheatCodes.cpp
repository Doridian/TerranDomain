// The cheat codes that go through a player's units: the deaths of all or all but
// some, and full tanks.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/EECheatCodes.h"
#include "../../src/ee/EEPlayer.h"
#undef private
#undef protected

static Virtuals sUnits;
static Virtuals sSelections;
static U32 sSelection[4];                      // nothing but its table

// the units, some of them in the list of player 0, 1 or 2
static void MakeUnits(Test &t)
{
    S32 i;

    MakeWorld(t);
    sSelections.Give(&sSelection);
    for (i = 0; i < 3; i++) {
        sPlayers[i]->mSelection = (EESelectedGroup *)sSelection;
        sPlayers[i]->mUnknown9d8 = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
    }
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];

        sUnits.Give(thing);
        thing->mUnknown335 = RandomBool(t);
        thing->mFlightTime = t.Random(0, 2);
        sUpgrades[i]->mFlightTime = t.Random(-1, 2);
        if (t.OneIn(3))
            sClasses[i]->mClassType = kClassResource;
        if (t.OneIn(5))
            continue;
        EEPlayer *player = sPlayers[t.Random(0, 2)];
        thing->mNext = player->mFirstUnit;
        player->mFirstUnit = thing;
    }
}

static void PutUnits(Test &t)
{
    for (S32 i = 0; i < kThings; i++) {
        PutUnit(t, sThings[i]);
        t.Put(sThings[i]->mResourceAmount);
    }
}

static void __fastcall NoteDelete(EEPlayer *player, int, EEUnit *unit, bool again)
{
    sTest->Put(player->mPlayerNumber);
    PutThing(*sTest, unit);
    sTest->Put(again);
}

DIFFTEST(CheatDeaths, "EECheatCodes::FUN_005208fc")
{
    void (EECheatCodes::*kill)(U32);
    t.Function(kill);
    sTest = &t;
    sUnits.Copy("EEComplexUnit::vftable", 60);
    sUnits.Set(0x60 / 4, Watch("dies", "@bbb:v"));
    sSelections.Set(0xc / 4, Watch("is selected", "u:b"));
    Replace(t, "RTSPlayer::FUN_0055fd76", NoteDelete);

    while (t.Case(3000)) {
        MakeUnits(t);
        (((EECheatCodes *)NULL)->*kill)(t.OneIn(2) ? t.Random(0, 3) : t.Random(9, 14));
        PutUnits(t);
    }
}

DIFFTEST(CheatFuel, "EECheatCodes::FUN_00520d2e")
{
    void (EECheatCodes::*fill)(U32);
    t.Function(fill);
    sTest = &t;
    sUnits.Copy("EEComplexUnit::vftable", 60);

    while (t.Case(3000)) {
        MakeUnits(t);
        EEWorld::DAT_00918300.mPlayers[3] = sPlayers[0];    // one more than there are passes, too
        (((EECheatCodes *)NULL)->*fill)(t.OneIn(5) ? t.Random(4, 9) : t.Random(0, 3));
        PutUnits(t);
    }
}
