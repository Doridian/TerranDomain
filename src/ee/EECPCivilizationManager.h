#ifndef EE_EECPCIVILIZATIONMANAGER_H
#define EE_EECPCIVILIZATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEComplexUnit.h"

#include <map>
#include <vector>

class Class_0048e928;
class EECPBuildManager;
class EECPResearchManager;
class EECPResourceManager;
class EECPWallManager;
class EEComputerPlayer;
class FSFile;

class EECPCivilizationManager {
public:
    EECPCivilizationManager(EEComputerPlayer *player);
    virtual ~EECPCivilizationManager();
    virtual void FUN_0046d6ad(std::vector<EEReplacedUnit> &units);  // units become others

    void AttemptEpochAdvance(U32 time);                     // 0046c966
    void SetNextEpochAdvanceTime(U32 time, bool isLate);    // 0046de8c
    void Update(U32 time);                                  // 0046e2c7
    S32 FUN_0046d2b1();                                     // the class of a guard tower of its epoch
    void FUN_0046cd18();                                    // how many buildings of each kind it wants
    S32 FUN_0046d4a7(U32 major, U32 minor, FSFile &file);   // loads it
    void FUN_0046d745();
    S32 FUN_0046db0e(U32 major, U32 minor);                 // after loading everything
    S32 FUN_0046dc72(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_0046e0b9(EEUnit *unit);                        // it has a unit more
    void FUN_0046e246(EEUnit *unit, bool);                  // and one less

    std::map<S32, S32> mUnknown4;                   // 4    buildings it wants, by their kind
    std::map<S32, S32> mUnknown10;                  // 10   the most of them
    std::map<S32, S32> mUnknown1c;                  // 1c   one for so many units
    std::vector<S32> mUnknown28;                    // 28
    EECPResourceManager *mResources;                // 38
    EECPBuildManager *mBuild;                       // 3c
    EECPResearchManager *mResearch;                 // 40
    Class_0048e928 *mUnits;                         // 44
    EECPWallManager *mWalls;                        // 48
    EEComputerPlayer *mPlayer;                      // 4c
    EEComplexUnit *mTownCenter;                     // 50
    EEComplexUnit *mUnknown54;                      // 54
    U32 mNextEpochAdvanceTime;                      // 58
    U32 mUnknown5c;                                 // 5c
    U32 mUnknown60;                                 // 60
    U32 mUnknown64;                                 // 64
    U32 mUnknown68;                                 // 68
    U32 mUnknown6c;                                 // 6c
    U32 mUnknown70;                                 // 70
    bool mUnknown74;                                // 74
    bool mUnknown75;                                // 75
    bool mUnknown76;                                // 76
    bool mUnknown77;                                // 77
    bool mUnknown78;                                // 78
    bool mUnknown79;                                // 79
    bool mAdvances;                                 // 7a   it has chosen these tasks
    bool mBuilds;                                   // 7b
    bool mImprovesGranaries;                        // 7c
};

ASSERT_SIZE(EECPCivilizationManager, 0x80);

#endif
