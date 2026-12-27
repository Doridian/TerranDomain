// EEVCWonder: a team wins that has enough wonders, all of them for long enough.
#include "../lle/FSFile.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETeam.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

const U32 kRowWonderTime = 34;                  // of dbworld: for how long, in seconds
const U32 kFirstMinorWithoutPlayers = 0xe1;     // saved games before it have a list that isn't used

// A wonder: whose it is, and since when (our names)
struct WonderSince_0052c5f9 {
    WonderSince_0052c5f9() {}
    WonderSince_0052c5f9(U32 player, U32 time) : mPlayer(player), mTime(time) {}
    bool operator<(const WonderSince_0052c5f9 &other) const
    {
        return mTime < other.mTime || (mTime == other.mTime && mPlayer < other.mPlayer);
    }

    U32 mPlayer;
    U32 mTime;
};

bool EEVCWonder::FUN_0052c3a0()
{
    U32 needed = EEWorld::DAT_00918300.mUnknownb88;
    bool result = false;

    if (needed > 0) {
        U32 wonders = 0;

        for (U32 i = 0; i < mTeam->FUN_0040dd91(); i++)
            wonders += EEWorld::DAT_00918300.GetPlayer(mTeam->GetPlayer(i))->mUnknown8f8.FUN_0040dd91();
        result = wonders >= needed;
    }
    return result;
}

EEPlayer *EEVCWonder::FUN_0052c3f9(U32 &time)
{
    std::vector<WonderSince_0052c5f9> wonders;
    EEPlayer *result;
    U32 needed = EEWorld::DAT_00918300.mUnknownb88;

    if (FUN_0052c3a0() == true) {
        for (U32 i = 0; i < mTeam->FUN_0040dd91(); i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mTeam->GetPlayer(i));

            for (U32 j = 0; j < player->mUnknown8f8.FUN_0040dd91() && j < needed; j++)
                wonders.push_back(WonderSince_0052c5f9(player->GetPlayerNumber(), player->FUN_005570fd(j)));
        }
        std::sort(wonders.begin(), wonders.end());



        result = EEWorld::DAT_00918300.GetPlayer(wonders[needed - 1].mPlayer);

        S32 left = DAT_00917bb0.GetField_10(kRowWonderTime) - (gPhysicsThread->GetTime() - wonders[needed - 1].mTime) / 1000;

        if (left <= 0)
            left = 0;
        time = left;
    } else {
        result = NULL;
        time = 0;
    }
    return result;
}

S32 EEVCWonder::FUN_0052c559(U32 major, U32 minor, FSFile *file)
{
    std::vector<U32> unused;
    S32 result = 0;
    U32 count;

    if (major == 0 && minor < kFirstMinorWithoutPlayers) {
        result = file->Read(count);
        unused.resize(count, 0);
        for (U32 i = 0; i < count; i++) {
            if (result == 0)
                result = file->Read(unused[i]);
        }
    }
    return result;
}

U32 EEVCWonder::FUN_0052c5cf()
{
    U32 result = 0;
    U32 time;

    if (!EEWorld::DAT_00918300.mUnknownba0 && FUN_0052c3f9(time) != NULL && time == 0)
        result = 1;
    return result;
}
