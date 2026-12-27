// The set-up of a game: the players of a saved game or a scenario get their places
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/lle/UWideString.h"
#include "../../src/ee/EEGameOptions.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEPSaveGameHeader.h"
#include "../../src/ee/EEServer.h"
#undef private

static Test *sSetup;

static void PutPlayer(const EEPlayerOptions &player)
{
    sSetup->Put(player.mType);
    sSetup->Put(player.mField_4);
    sSetup->Put((const char *)player.mName);
    sSetup->Put(player.mPlayer);
    sSetup->Put(player.mColor);
    sSetup->Put(player.mTeam);
    sSetup->Put(player.mCivilization);
    sSetup->Put(player.mField_36);
}

// in the place of ProcessGuaranteedLocalUserInput
static void __fastcall SendPlayer(void *, int, EEMFullPlayerInformation *message, U32 slots)
{
    sSetup->Put("send");
    sSetup->Put(message->mPlayer);
    sSetup->Put(message->mType);
    sSetup->Put((const char *)message->mName);
    sSetup->Put(message->mColor);
    sSetup->Put(message->mTeam);
    sSetup->Put(message->mCivilization);
    sSetup->Put(message->mField_28);
    sSetup->Put(message->mField_42);
    sSetup->Put(slots);
    delete message;
}

static void ShowPlayer(EEPlayerOptions &player, EEPlayerOptions &host, U32 option)
{
    sSetup->Put("show");
    PutPlayer(player);
    PutPlayer(host);
    sSetup->Put(option);
}

static void RandomPlayer(Test &t, EEPlayerOptions &player, U32 place)
{
    static const char *const kNames[] = { "Ada", "Bob", "Cid" };

    player.mType = t.OneIn(2) ? kPlayerTypeOpen : t.OneIn(2) ? kPlayerTypeComputer : kPlayerTypeClosed;
    player.mField_4 = t.Random(0, 4);
    player.mName = kNames[t.Random(0, 2)];
    player.mPlayer = place;
    player.mColor = t.Random(0, 15);
    player.mTeam = t.Random(0, 8);
    player.mCivilization = t.Random(0, 20);
    player.mField_36 = t.OneIn(3);
}

static void MakeHuman(Test &t, EEPlayerOptions &player, S32 number)
{
    char name[8];

    sprintf(name, "H%d", number);
    player.mType = t.OneIn(3) ? kPlayerTypeObserver : kPlayerTypeHuman;
    player.mName = name;
}

DIFFTEST(PlacesOfSavedPlayers, "FUN_005cb9af")
{
    static Made<EEPSaveGameHeader> sHeader;
    static U32 sFunctions[8];
    static U32 *sSession[4] = { sFunctions };
    S32 (*place)(EEPSaveGameHeader *);
    EEGameOptions &now = EEWorld::DAT_00918300.mUnknown51c;
    EEGameOptions &saved = sHeader->mOptions;
    S32 i;

    t.Function(place);
    sSetup = &t;
    Replace(t, "FUN_005cc14a", ShowPlayer);
    sFunctions[5] = (U32)SendPlayer;
    DAT_0091984c = (NESynchronousCommunications *)sSession;
    for (i = 0; i < kNumPlayerOptions; i++)
        new (&saved.mPlayers[i]) EEPlayerOptions;
    while (t.Case(600)) {
        S32 humans = t.OneIn(8) ? 0 : t.Random(1, 6);
        S32 placed = 0;

        for (i = 0; i < kNumPlayerOptions; i++) {
            RandomPlayer(t, now.mPlayers[i], i);
            RandomPlayer(t, saved.mPlayers[i], i);
        }
        // the humans are anywhere; none is left without a place, which the callers see to
        while (placed < humans) {
            i = t.Random(0, kNumPlayerOptions - 1);
            if (now.mPlayers[i].mType == kPlayerTypeHuman || now.mPlayers[i].mType == kPlayerTypeObserver)
                continue;
            MakeHuman(t, now.mPlayers[i], placed++);
        }
        now.mGameType = humans > 0 && t.OneIn(2) ? kGameTypeSavedGame : kGameTypeScenario;
        sHeader->mPlayerCount = t.Random(8, 18);
        if (now.mGameType == kGameTypeSavedGame) {
            // all of them, and sometimes one who isn't here now
            S32 others = t.Random(0, 2);

            for (placed = 0; placed < humans + others;) {
                i = t.Random(0, kNumPlayerOptions - 1);
                if (saved.mPlayers[i].mType == kPlayerTypeHuman || saved.mPlayers[i].mType == kPlayerTypeObserver)
                    continue;
                MakeHuman(t, saved.mPlayers[i], placed < humans ? placed : 10 + placed);
                placed++;
            }
        } else {
            S32 free = 0;

            for (i = 1; i < kNumPlayerOptions; i++) {
                if (i < sHeader->mPlayerCount - 1 && !saved.mPlayers[i].mField_36)
                    free++;
            }
            for (i = 1; free < humans - 1; i++) {
                if (saved.mPlayers[i].mField_36) {
                    saved.mPlayers[i].mField_36 = false;
                    free++;
                }
            }
        }
        t.Put(place(sHeader));
        for (i = 0; i < kNumPlayerOptions; i++)
            PutPlayer(now.mPlayers[i]);
    }
}
