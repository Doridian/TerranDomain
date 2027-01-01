// EEPWorldHelper: the world's own state, as a saved game has it (from RTTI).
#ifndef EE_EEPWORLDHELPER_H
#define EE_EEPWORLDHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/UString.h"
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
#ifdef PORT
    bool mConquest3b;                                           // The Art of Conquest's
#endif
    signed char mWaterLevel;                                    // 36 always 0; the name is the label's
    bool mIsVictoryEnabled;                                     // 37
    bool mAreImprovementsAllowed;                               // 38
    bool mAreTeamsLocked;                                       // 39
    bool mAreCheatCodesAllowed;                                 // 3a

    // the names of what is saved
    static UString DAT_00919ad8;
    static UString DAT_00919ac0;
    static UString DAT_00919ab0;
    static UString DAT_00919aa0;
    static UString DAT_00919a90;
    static UString DAT_00919a80;
    static UString DAT_00919a70;
    static UString DAT_00919a60;
    static UString DAT_00919a50;
    static UString DAT_00919a38;
    static UString DAT_00919a28;
    static UString DAT_00919a18;
    static UString DAT_00919a08;
    static UString DAT_009199f8;
};

ASSERT_SIZE(EEPWorldHelper, 0x3c);

#endif
