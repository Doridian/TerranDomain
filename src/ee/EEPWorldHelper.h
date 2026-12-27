// EEPWorldHelper: the world's own state, as a saved game has it (from RTTI).
#ifndef EE_EEPWORLDHELPER_H
#define EE_EEPWORLDHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "EETeam.h"

#include <vector>

class EEGameState;
class EEScenarioManager;
class EEWorld;

class EEPWorldHelper : public FSPersistent {
public:
    EEPWorldHelper();                                           // for loading
    EEPWorldHelper(const EEWorld &world);                       // for saving

    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual FSPersistent *CreateDefault() const;

    void FUN_0053fe1f(EEGameState &state);                      // hands over what was loaded

    EEScenarioManager *mScenarioManager;                        // 8 always NULL: it has a part of its own
    std::vector<EETeam> mTeams;                                 // c
    float mTimeOfDay;                                           // 1c
    float mZoom;                                                // 20 the camera's
    float mGameSpeed;                                           // 24
    U32 mPopulationLimit;                                       // 28
    U32 mWondersToWin;                                          // 2c
    S32 mLastTown;                                              // 30
    unsigned short mLastHerd;                                   // 34
    signed char mWaterLevel;                                    // 36 always 0; the name is the label's
    bool mIsVictoryEnabled;                                     // 37
    bool mAreImprovementsAllowed;                               // 38
    bool mAreTeamsLocked;                                       // 39
    bool mAreCheatCodesAllowed;                                 // 3a
};

ASSERT_SIZE(EEPWorldHelper, 0x3c);

#endif
