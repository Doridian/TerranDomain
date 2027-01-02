// EECPCivilizationManager: what a computer player does with its towns: how many
// buildings of each kind it wants, when it goes to the next epoch, which
// settlement or town centre its citizens fill up, who repairs what. It owns the
// managers of the resources, the buildings, the units, the research and the
// walls. "EECPCivilizationManager.cpp"; described in docs/COMPUTERPLAYER.md.
#ifndef EE_EECPCIVILIZATIONMANAGER_H
#define EE_EECPCIVILIZATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEComplexUnit.h"

#include <map>
#include <vector>

class EECPUnitManager;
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

    void StopAdvancing()                            // (our name)
    {
        mIsAdvancing = false;
        mIsTimeNeeded = true;
    }
    virtual void FUN_0046d6ad(std::vector<EEReplacedUnit> &units);  // units become others

    void AttemptEpochAdvance(U32 time);                     // 0046c966
    void SetNextEpochAdvanceTime(U32 time, bool isActual);  // 0046de8c
    void Update(U32 time);                                  // 0046e2c7
    // it has a unit more or less of a class: whether it wants other buildings
    // for it. FUN_0046cd18 makes them out of mUnitCounts.
    bool FUN_0046c777(U32 unitClass, S32 change);
    void FUN_0046ca7e(EEComplexUnit *building);             // fills it with citizens
    void FUN_0046cd18();                                    // has the buildings built that it lacks
    void FUN_0046d06b();                                    // has a house built, for the morale
    S32 FUN_0046d0ef();                                     // the class of a transport it can make now
#ifdef PORT
    S32 GetConquestTransport();                             // the same for The Art of Conquest (our name)
    U32 GetFarmClass() const;                       // farms or robotic farms (our name)
#endif
    // of its epoch, the class of
    S32 FUN_0046d1dd();                                     // an antiaircraft gun
    S32 FUN_0046d209();                                     // a fishing boat
    S32 FUN_0046d23b();                                     // a gate
    S32 FUN_0046d2b1();                                     // a guard tower
#ifdef PORT
    S32 FUN_0046d327(bool isBySea, bool isByAir, bool isBySpace = false);   // a transport
#else
    S32 FUN_0046d327(bool isBySea, bool isByAir);           // a transport
#endif
    S32 FUN_0046d3c7();                                     // a wall
    S32 FUN_0046d436();                                     // the latest epoch of the people who play
    bool FUN_0046d485();                                    // whether that is later than its own
    S32 FUN_0046d4a7(U32 major, U32 minor, FSFile &file);   // loads it
    bool FUN_0046d68f(S32 resource, S32 amount);            // whether it has more than so much of one
    void FUN_0046d745();                                    // the technology tree is another
    void FUN_0046d77d();                                    // sends citizens to repair
    S32 FUN_0046db0e(U32 major, U32 minor);                 // after loading everything
    S32 FUN_0046dc72(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_0046df6b();                                    // nobody goes into mSettlement any more
    void FUN_0046e012();                                    // the same of mTownCenter
    void FUN_0046e0b9(EEUnit *unit);                        // it has a unit more
    void FUN_0046e246(EEUnit *unit, bool);                  // and one less
    void FUN_0046e51e();                                    // chooses a settlement to fill up
    void FUN_0046e817();                                    // chooses a town centre to

    void SetMost(S32 building, S32 number) { mMost[building] = number; }            // these two (our names)
    void SetPerUnits(S32 building, S32 number) { mPerUnits[building] = number; }

    // These by the kind of building: its class, or the first of its epochs'.
    std::map<U32, S32> mUnitCounts;                 // 4    how many units it has that count for it
    std::map<U32, S32> mMost;                       // 10   it wants at most as many, 0 for no limit
    std::map<U32, S32> mPerUnits;                   // 1c   and one for so many units
    std::vector<EEComplexUnit *> mUnknown28;        // 28   buildings not to be repaired; it's always empty
    EECPResourceManager *mResources;                // 38
    EECPBuildManager *mBuild;                       // 3c
    EECPResearchManager *mResearch;                 // 40
    EECPUnitManager *mUnits;                         // 44
    EECPWallManager *mWalls;                        // 48
    EEComputerPlayer *mPlayer;                      // 4c
    EEComplexUnit *mSettlement;                     // 50   it's filling this up, to be a town centre
    EEComplexUnit *mTownCenter;                     // 54   and this, to be a capitol
    U32 mNextEpochAdvanceTime;                      // 58
    U32 mBuildingsTime;                             // 5c   when it last looked at the buildings it lacks
    U32 mRepairTime;                                // 60   when it repairs next
    U32 mSettlementTime;                            // 64   when it chooses the next settlement to fill up
    U32 mTownCenterTime;                            // 68   and the next town centre
    U32 mHouseTime;                                 // 6c   when it looks whether to build a house
    U32 mAirportTime;                               // 70   when it tries again to find a place for an airport
#ifdef PORT
    U32 mSpaceDockTime;                             // the same for a space dock (our name)
#endif
    bool mUnknown74;                                // 74   it has just looked at the buildings
    bool mHasStarted;                               // 75   the first update is done
    bool mMeetsRequirements;                        // 76   it is researching what the next epoch requires
    bool mUnknown77;                                // 77   nothing uses it
    bool mIsAdvancing;                              // 78   it is researching the next epoch
    bool mIsTimeNeeded;                             // 79   mNextEpochAdvanceTime has to be chosen
    bool mAdvances;                                 // 7a   it has chosen these tasks
    bool mBuilds;                                   // 7b
    bool mBuildsHouses;                        // 7c   it builds houses

    static const UString DAT_008cf638;            // the names of what it saves
};

ASSERT_SIZE(EECPCivilizationManager, 0x80);

#endif
