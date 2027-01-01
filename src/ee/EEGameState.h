// EEGameState: a game to start, new or loaded, before the world takes it over
// (EEWorld::FUN_0052e7c8). Its options are EEGameOptions::DAT_00917590.
#ifndef EE_EEGAMESTATE_H
#define EE_EEGAMESTATE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GE3DPoint.h"
#include "../lle/TSLockable.h"
#include "EEGameOptions.h"
#include "EETeam.h"

#include <vector>

class EEEffectManager;
class EEEnvironmentManager;
class EEMap;
class EEPCalamityHelper;
class EEPlayer;
class EEScenarioManager;

class EEGameState : public TSLockable {
public:
    EEGameState();
    virtual ~EEGameState();

    // makes the state of the game that these options are for: a new one, or one from
    // a file (a saved game, a scenario, a campaign's scenario). False, with a text, if it can't
    bool FUN_0052599b(const EEGameOptions &options, UWideString &error);
    void FUN_00525793();                        // lets go of all it has
#ifdef PORT
    void ForgetWhatIsLoaded();
#endif
    void FUN_005258aa();                        // empties it, but deletes nothing
    void FUN_00526a78();                        // forgets what the world has taken over
    void FUN_00474e82(U32 major, U32 minor);    // after loading: empty
    void FUN_0052586e();                        // RepairPointers of mUnknown4b0's
    EEPlayer *GetPlayer(U32 number) { return mPlayers[number]; }     // (our names)
    void AddUnusedPlayer(EEPlayer *player) { mUnknown490.push_back(player); }
    void SetPlayer(U32 number, EEPlayer *player) { mPlayers[number] = player; }
    EEPlayer *GetOwnPlayer() { return mPlayers[mOwnPlayer]; }
    U32 FUN_005334fa() const { return mPlayers.size(); }
    U32 FUN_00533513() const { return mTeams.size(); }
    // these delete what it had
    void FUN_00526aaa(EEPCalamityHelper *calamities);
    void FUN_00526ae1(EEEnvironmentManager *environment);
    void SetTimeOfDay(float time) { mTimeOfDay = time; }        // these (our names)
    void SetZoom(float zoom) { mZoom = zoom; }
    void SetGameSpeed(float speed) { mGameSpeed = speed; }
    void SetChecksum(const ESChecksum &checksum) { mChecksum = checksum; }
    void AddToRepair(FSRestorable *part) { mUnknown4b0.push_back(part); }
    void SetPlayerCount(U32 count)
    {
        mPlayers.resize(count);
        mUnknown4f0 = count;
    }
    void SetTeams(const std::vector<EETeam> &teams) { mTeams = teams; }
    void SetWonders(U32 wonders) { mOptions.mWondersForVictory = wonders; }
    void SetUnitLimit(U32 limit) { mOptions.mGameUnitLimit = limit; }
    void SetWaterLevel(signed char level) { mWaterLevel = level; }
    void SetVictoryAllowed(bool isAllowed) { mOptions.mVictoryAllowed = isAllowed; }
    void SetUnknown4ff(bool isAllowed) { mUnknown4ff = isAllowed; }
    void SetCheatCodes(bool areAllowed) { mOptions.mCheatCodes = areAllowed; }
    void SetUnknown4fe(bool areLocked) { mUnknown4fe = areLocked; }
    void SetLastTown(S32 town) { mUnknown4f4 = town; }
    void SetLastHerd(unsigned short herd) { mUnknown4f8 = herd; }
    void FUN_0053e4a4();                        // looks at the map's middle
    void FUN_0053e4e0(EEEffectManager *effects);
    void FUN_0053e4fe(EEMap *map);
    void FUN_0053e51c(EEScenarioManager *scenarioManager);

    EEGameOptions mOptions;                     // 8
    GE3DPoint mCamera;                          // 414
    ESChecksum mChecksum;                       // 420
    FSFileSpec mFile;                           // 438
    std::vector<EEPlayer *> mPlayers;           // 480
    std::vector<EEPlayer *> mUnknown490;        // 490 more of them, that go once all is loaded
    std::vector<EETeam> mTeams;                 // 4a0
    std::vector<FSRestorable *> mUnknown4b0;    // 4b0 what has pointers to be found
    EEMap *mMap;                                // 4c0
    EEScenarioManager *mScenarioManager;        // 4c4
    EEEnvironmentManager *mEnvironment;         // 4c8
    EEEffectManager *mEffects;                  // 4cc
    EEPCalamityHelper *mCalamities;             // 4d0
    float mZoom;                                // 4d4 the camera's: 1
    float mTimeOfDay;                           // 4d8
    float mGameSpeed;                           // 4dc
    U32 mOwnPlayer;                             // 4e0
    U32 mSeed;                                  // 4e4
    U32 mMajor;                                 // 4e8 the version of the file
    U32 mMinor;                                 // 4ec
    U32 mUnknown4f0;                            // 4f0 3
    U32 mUnknown4f4;                            // 4f4
    unsigned short mUnknown4f8;                 // 4f8
#ifdef PORT
    bool mConquest500 = false;                  // The Art of Conquest's
#endif
    signed char mWaterLevel;                    // 4fa EEPWorldHelper's: 0
    bool mUnknown4fb;                           // 4fb
    bool mIsLoaded;                             // 4fc from a file
    bool mUnknown4fd;                           // 4fd the places without a player get the computer's
    bool mUnknown4fe;                           // 4fe true
    bool mUnknown4ff;                           // 4ff true
    bool mUnknown500;                           // 500
    bool mUnknown501;                           // 501 all of the map has been seen
};

extern EEGameState DAT_00917588;                // the one that is to start

ASSERT_SIZE(EEGameState, 0x504);

#endif
