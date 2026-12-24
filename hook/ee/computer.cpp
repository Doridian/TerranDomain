// The probes in the computer player (docs/COMPUTERPLAYER.md, docs/HOOK.md,
// config/ee/probes.tsv): what each one gathers, pays and has.

#include <windows.h>
#include "../hook.h"
#include "../../src/lle/LLEApi.h"

// Only what the probes read, with the evidence in docs/COMPUTERPLAYER.md.
enum { kFood = 2, kWood, kStone, kGold, kIron, kResources };

class EETechTree {
public:
    U32 mUnknown0[0x139];
    int mEpoch;                 // +0x4e4: 0 to 13
};

class EEPlayer {
public:
    void FUN_0055be18(int resource, int amount);
    void probe_spent(int resource, int amount);

    U32 mUnknown0[0x117];
    U32 mNumber;                // +0x45c
    U32 mUnknown460[0x15d];
    EETechTree *mTechTree;      // +0x9d4
    U32 mUnknown9d8[0x46];
    int mResources[kResources]; // +0xaf0, by resource
    U32 mUnknownB0c;
    int mPopulation;            // +0xb10
    U32 mUnknownB14[0x24];
    int mDifficulty;            // +0xba4: 0 easy, 1 medium, 2 hard
    U32 mUnknownBa8[0x49];
    int mPopulationCap;         // +0xccc
};

class EEComputerPlayer : public EEPlayer {
public:
    void FUN_0043f91a(U32 now);
    void probe_update(U32 now);
};

class EECPCivilizationManager {
public:
    U32 mUnknown0[0x13];
    EEPlayer *mPlayer;          // +0x4c
};

class EECPResourceManager {
public:
    void FUN_0048b6e8(int resource, U32 amount);
    void probe_gathered(int resource, U32 amount);

private:
    U32 mUnknown0[0x4c];
    EECPCivilizationManager *mCivilization; // +0x130
};

static const U32 kPlayers = 16;
static const U32 kEvery = 5000;     // ms of the game's time between a player's lines

static int gGathered[kPlayers][kResources], gSpent[kPlayers][kResources];
static U32 gPayments[kPlayers], gNext[kPlayers];

// In place of the call that takes what was gathered off the resource
// manager's wishes: ee:0042f79d, in the computer player's own version of the
// function that adds to a player's resources.
void EECPResourceManager::probe_gathered(int resource, U32 amount)
{
    U32 player = mCivilization->mPlayer->mNumber;
    if (player < kPlayers && resource >= 0 && resource < kResources)
        gGathered[player][resource] += amount;
    FUN_0048b6e8(resource, amount);
}

// In place of the call that takes a payment off its resources: ee:0043f535.
void EEPlayer::probe_spent(int resource, int amount)
{
    if (mNumber < kPlayers && resource >= 0 && resource < kResources) {
        gSpent[mNumber][resource] += amount;
        ++gPayments[mNumber];
    }
    FUN_0055be18(resource, amount);
}

// In place of the call of its update, ee:0042f3cd. A line every five seconds
// of the game's time, before the update. The totals go on from one game to
// the next in a run.
void EEComputerPlayer::probe_update(U32 now)
{
    char line[256];
    U32 player = mNumber;
    if (player < kPlayers && (now >= gNext[player] || gNext[player] > now + kEvery)) {
        gNext[player] = now + kEvery;
        int length = wsprintfA(line, "computer\t%lu\t%lu\t%d\t%d\t%d\t%d\t%lu", now, player,
                               mDifficulty, mTechTree->mEpoch, mPopulation, mPopulationCap,
                               gPayments[player]);
        for (int r = kFood; r < kResources; ++r)
            length += wsprintfA(line + length, "\t%d/%d/%d", mResources[r],
                                gGathered[player][r], gSpent[player][r]);
        lstrcpyA(line + length, "\r\n");
        trace_write(line);
    }
    FUN_0043f91a(now);
}
