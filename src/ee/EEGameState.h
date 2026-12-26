// EEGameState: a game to start, new or loaded, before the world takes it over
// (EEWorld::FUN_0052e7c8). It isn't decompiled yet: this is only what the world
// needs of it.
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
class FSPersistent;

class EEGameState : public TSLockable {
public:
    EEGameState();
    virtual ~EEGameState();

    void FUN_0052586e();                        // RepairPointers of mUnknown4b0's
    EEPlayer *GetPlayer(U32 number) { return mPlayers[number]; }     // (our names)
    EEPlayer *GetOwnPlayer() { return mPlayers[mOwnPlayer]; }
    U32 FUN_005334fa() const { return mPlayers.size(); }
    U32 FUN_00533513() const { return mTeams.size(); }

    EEGameOptions mOptions;                     // 8
    GE3DPoint mCamera;                          // 414
    ESChecksum mChecksum;                       // 420
    FSFileSpec mFile;                           // 438
    std::vector<EEPlayer *> mPlayers;           // 480
    std::vector<EEPlayer *> mUnknown490;        // 490 more of them, that go once all is loaded
    std::vector<EETeam> mTeams;                 // 4a0
    std::vector<FSPersistent *> mUnknown4b0;    // 4b0
    EEMap *mMap;                                // 4c0
    EEScenarioManager *mScenarioManager;        // 4c4
    EEEnvironmentManager *mEnvironment;         // 4c8
    EEEffectManager *mEffects;                  // 4cc
    EEPCalamityHelper *mCalamities;             // 4d0
    float mUnknown4d4;                          // 4d4 1
    float mTimeOfDay;                           // 4d8
    float mGameSpeed;                           // 4dc
    U32 mOwnPlayer;                             // 4e0
    U32 mSeed;                                  // 4e4
    U32 mMajor;                                 // 4e8 the version of the file
    U32 mMinor;                                 // 4ec
    U32 mUnknown4f0;                            // 4f0 3
    U32 mUnknown4f4;                            // 4f4
    unsigned short mUnknown4f8;                 // 4f8
    bool mUnknown4fa;                           // 4fa
    bool mUnknown4fb;                           // 4fb
    bool mIsLoaded;                             // 4fc from a file
    bool mUnknown4fd;                           // 4fd the places without a player get the computer's
    bool mUnknown4fe;                           // 4fe true
    bool mUnknown4ff;                           // 4ff true
    bool mUnknown500;                           // 500
    bool mUnknown501;                           // 501 all of the map has been seen
};

ASSERT_SIZE(EEGameState, 0x504);

#endif
