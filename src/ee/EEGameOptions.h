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

class FSFile;
class TSReadWriteLock;

const U32 kNumPlayerOptions = 16;

// EEPlayerOptions::mType, as the lobby shows it
enum {
    kPlayerTypeComputer = 0,
    kPlayerTypeHuman = 1,
    kPlayerTypeObserver = 2,        // a human who only watches
    kPlayerTypeOpen = 3,
    kPlayerTypeClosed = 4
};

// EEGameOptions::mGameType (our names)
enum {
    kGameTypeRandomMap = 0,
    kGameTypeScenario = 1,
    kGameTypeSavedGame = 2,
    kGameTypeEditor = 3,            // an empty map, for the scenario editor
    kGameTypeCampaign = 4
};

#ifdef PORT
// A bit of EEGameOptions::mDifficultyLevel, which saved games and messages have, too: computer players have the rules of
// people (EEComputerPlayer::PlaysFair). Without it they are the original's, and a scenario's always are
const U32 kComputersPlayFair = 4;

// More of its bits: rules that the original meant to have and that change how a game plays, so they are off until chosen
// (docs/PORT.md, "Rules to choose")
enum {
    kRuleFineTicks = 8,             // 125 ticks a second where the machines can do it, not 44
    kRulePricesByPlace = 16,        // a technology's price goes by where it's researched
    kRuleWeather = 32,              // rain and snow come by themselves
    kRules = kRuleFineTicks | kRulePricesByPlace | kRuleWeather,
    kDifficultyMask = 3             // and this is the level itself
};

// The same as a line of the list, and as it's kept in the settings: three levels with the rules of people, then the
// original's. So a setting from before there was a choice is one of the first three
const U32 kDifficultyCount = 6;
inline U32 DifficultyToLine(U32 level)
{
    U32 line = (level & kDifficultyMask) + ((level & kComputersPlayFair) != 0 ? 0 : 3);
    return line < kDifficultyCount ? line : 1;
}
inline U32 LineToDifficulty(U32 line) { return line < 3 ? line | kComputersPlayFair : line < kDifficultyCount ? line - 3 : 1; }
#endif

// The settings of the lobby, one at a time (EEMGameOptions)
enum EEGameOption {
    kGameOptionGameType = 0,
    kGameOptionMapSize = 1,
    kGameOptionMapType = 2,             // the text
    kGameOptionStartingResources = 3,
    kGameOptionStartingEpoch = 4,
    kGameOptionEndingEpoch = 5,
    kGameOptionGameUnitLimit = 6,
    kGameOptionWondersForVictory = 7,
    kGameOptionGameVariant = 8,
    kGameOptionDifficultyLevel = 9,
    kGameOptionGameSpeed = 10,
    kGameOptionRecordGame = 11,
    kGameOptionAllowCustomCivs = 12,
    kGameOptionRevealMap = 13,
    kGameOptionLockTeams = 14,
    kGameOptionLockSpeed = 15,
    kGameOptionCheatCodes = 16,
    kGameOptionVictoryAllowed = 17
};

// A player's (EEMPlayerInformation)
enum EEPlayerOption {
    kPlayerOptionType = 0,
    kPlayerOptionPing = 1,
    kPlayerOptionColor = 2,
    kPlayerOptionTeam = 3,
    kPlayerOptionCivilization = 4,
    kPlayerOptionIsReady = 5
};

// A player's settings
class EEPlayerOptions {
public:
    EEPlayerOptions();
    EEPlayerOptions &operator=(const EEPlayerOptions &other);

    S32 FUN_00524830(U32 major, U32 minor, FSFile &file);   // loads them
    void FUN_005248d4();                                    // does nothing
    S32 FUN_005248d5(FSFile &file) const;                   // saves them

    U32 mType;
    U32 mField_4;               // the type it had when it was loaded
    UWideString mName;
    float mPing;                // EEMUpdatePingStat's
    U32 mPlayer;                // his place in the list
    U32 mColor;
    U32 mTeam;
    U32 mCivilization;
    U32 mField_30;
    bool mField_34;             // is it this machine's?
    bool mIsReady;
    bool mField_36;
};

ASSERT_SIZE(EEPlayerOptions, 0x38);

#ifdef PORT
enum { kRandomMapSizes = 9 };             // the original's six, and three greater ones
UWideString GetMapSizeName(U32 mapSize);
#endif

class EEGameOptions {
public:
    EEGameOptions();
    EEGameOptions(const EEGameOptions &other);
    ~EEGameOptions();
    EEGameOptions &operator=(const EEGameOptions &other);   // what can't be is replaced

    void FUN_00524e1f(S32 &width, S32 &height) const;       // the map's, in tiles
    bool FUN_00524e74(UWideString &name) const;             // the campaign's? empty without one
    bool FUN_00524ebb() const;                              // not if what is loaded is for the editor
    void FUN_00524ed6();                                    // a scenario's defaults
    S32 FUN_0052501a(U32 major, U32 minor, FSFile &file);   // loads them
    void FUN_00525521();
    S32 FUN_00525538(FSFile &file) const;                   // saves them
    void SetMapType(const char *type)                       // (our name)
    {
        UWideString wide(type);
        mMapType = wide;
    }

    void SetPlayer(U32 slot, const EEPlayerOptions &player) { mPlayers[slot] = player; }       // (our name)

    EEPlayerOptions mPlayers[kNumPlayerOptions];
    UWideString mField_380;     // a campaign's archive
    UWideString mField_394;
    UWideString mMapType;       // or the name of the scenario or saved game
    UWideString mField_3bc;
    TSReadWriteLock *mLock;     // the original's name, in a condition that ESVerify gets
    U32 mGameSpeed;
    U32 mGameType;
    U32 mMapSize;
    S32 mStartingEpoch;         // 14 for none
    S32 mEndingEpoch;
    U32 mGameVariant;
    U32 mStartingResources;
    U32 mGameUnitLimit;
    U32 mWondersForVictory;
    U32 mDifficultyLevel;
    U32 mField_3fc;
    bool mVictoryAllowed;
    bool mLockTeams;
    bool mLockSpeed;
    bool mRevealMap;
    bool mCheatCodes;
    bool mRecordGame;
    bool mAllowCustomCivs;
    bool mField_407;            // not copied, saved or loaded
    bool mField_408;
    bool mField_409;

};

ASSERT_SIZE(EEGameOptions, 0x40c);

#endif
