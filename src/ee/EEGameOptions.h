// EEGameOptions: a game's settings, which the lobby changes and EEMGameOptions,
// EEMFullGameOptions and EEMPlayerInformation tell the others. The class has no
// RTTI: it's named for its file, "Empire Earth\EEGameOptions.cpp". Its fields are
// named for the values in the registry's "Game Options" that ee:0052a19a reads
// and ee:0052b80c writes.
#ifndef EE_EEGAMEOPTIONS_H
#define EE_EEGAMEOPTIONS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

class TSReadWriteLock;

const U32 kNumPlayerOptions = 16;

// EEPlayerOptions::mType, as the lobby shows it
enum {
    kPlayerTypeComputer = 0,
    kPlayerTypeHuman = 1,
    kPlayerTypeOpen = 3,
    kPlayerTypeClosed = 4
};

// A player's settings
class EEPlayerOptions {
public:
    EEPlayerOptions() { FUN_0052478b(); }
    void FUN_0052478b();

    S32 mType;
    S32 mField_4;
    UWideString mName;
    float mCitizenBonus;
    S32 mPlayer;                // his place in the list
    S32 mColor;
    S32 mTeam;
    S32 mCivilization;
    S32 mField_30;
    bool mField_34;
    bool mIsReady;
    bool mField_36;
};

ASSERT_SIZE(EEPlayerOptions, 0x38);

class EEGameOptions {
public:
    EEPlayerOptions mPlayers[kNumPlayerOptions];
    UWideString mField_380;
    UWideString mField_394;
    UWideString mMapType;
    UWideString mField_3bc;
    TSReadWriteLock *mLock;     // the original's name, in a condition that ESVerify gets
    S32 mGameSpeed;
    S32 mGameType;              // 0 a random map, 1 a scenario, 2 a saved game, 4 a campaign's
    S32 mMapSize;
    S32 mStartingEpoch;
    S32 mEndingEpoch;
    S32 mGameVariant;
    S32 mStartingResources;
    S32 mGameUnitLimit;
    S32 mWondersForVictory;
    S32 mDifficultyLevel;
    S32 mField_3fc;
    bool mVictoryAllowed;
    bool mLockTeams;
    bool mLockSpeed;
    bool mRevealMap;
    bool mCheatCodes;
    bool mRecordGame;
    bool mAllowCustomCivs;
    bool mField_407;
    bool mField_408;
    bool mField_409;

    static EEGameOptions DAT_0091881c;      // the next game's
    static EEGameOptions DAT_00918eac;      // the last one's here, from the registry
};

ASSERT_SIZE(EEGameOptions, 0x40c);

#endif
