// EECPAttackCommander: the groups that a computer player's soldiers are in. The
// name is its RTTI's.
#ifndef EE_EECPATTACKCOMMANDER_H
#define EE_EECPATTACKCOMMANDER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroup.h"
#include "EECPIntelligence.h"

#include <deque>
#include <vector>

class EECPAGTask;
class EECPCombatStrategy;
class EEComplexUnit;
class EECPIntelligence;
class EECPPersonnel;
class EECPPersonnelRequest;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;
class FSFile;
struct EECPDefenseScreen;
struct EEReplacedUnit;

// (our names) which parts of its groups are to be found: those that are on
// their way to a flare already,
struct EECPCountScreen {
    bool FUN_00473a53(EECPAttackSubGroup *group);
};

// those that can go to a place,
struct EECPGroupScreen {
    EECPGroupScreen(bool withLand, bool withAir, bool withSea)
    {
        mIsNearWater = false;
        mWithLand = withLand;
        mWithSea = withSea;
        mWithAir = withAir;
#ifdef PORT
        mIsNearSpace = false;
#endif
    }
    bool FUN_0046f015(EECPAttackSubGroup *group);

    bool mIsNearWater;                  // 0    ships can
    bool mWithLand;                     // 1    what goes on land
    bool mWithSea;                      // 2    at sea
    bool mWithAir;                      // 3    and in the air
#ifdef PORT
    bool mIsNearSpace;                  // ships in space can (our name)
#endif
};

// and those that can take a task about a wonder
struct EECPWonderScreen {
    EECPWonderScreen()
    {
        mIsNearWater = false;
        mUnknown0 = false;
#ifdef PORT
        mIsNearSpace = false;
#endif
    }
    bool FUN_00473b26(EECPAttackSubGroup *group);

    bool mUnknown0;                     // 0
    bool mIsNearWater;                  // 1    the wonder's town is near water
#ifdef PORT
    bool mIsNearSpace;                  // or near space (our name)
#endif
};

class EECPAttackCommander {
public:
    EECPAttackCommander(EEComputerPlayer *player, EECPPersonnel *personnel, EECPIntelligence *intelligence);
    virtual ~EECPAttackCommander();

    bool FUN_00450dc2(EEComplexUnit *from, EEComplexUnit *unit);  // whether a group takes a unit
    bool FUN_00450e07(EEComplexUnit *unit);                         // has a unit guard the continent it's on
    // these make a new group, NULL if there's nobody for it: for a task,
    EECPAttackGroup *FUN_00450f36(const EECPAGTask &task, S32 kind);
    // or as somebody else wants it
    EECPAttackGroup *FUN_0045106c(const EECPAGTask &task, const EECPCombatStrategy &strategy,
                                  const std::vector<U32> &units);
    void FUN_004510f2(EEPlayer *player, bool isGone);
    void FUN_0045113f(U32 time);                                    // those that are done go
    void FUN_004511ce();                                            // all go
    EECPAttackSubGroup *FUN_0045125d(EEComplexUnit *unit);          // the group that a unit is in, or NULL
    S32 FUN_0045129e(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups);   // all that a unit is in
    EECPIntelligencePlayerFile *GetFile(EEPlayer *player) { return mIntelligence->FUN_0044471f(player); }   // (our name)
    EECPAttackSubGroup *FUN_004512f3(U32 number);                   // one by its number, or NULL
    void FUN_00451334(std::vector<EEComplexUnit *> &units);         // adds those that can leave their groups
    bool FUN_00451391(EEComplexUnit *unit);                         // whether a unit guards a continent
    S32 FUN_004513d3(U32 major, U32 minor, FSFile &file);           // loads it
    void FUN_004514a5();
    void FUN_004514de(std::vector<EEReplacedUnit> &units);
    bool FUN_00451557(EEUnit *unit);
    S32 FUN_004515c0(U32 major, U32 minor);                         // after loading everything
    S32 FUN_0045160b(U32 major, U32 minor, FSFile &file);           // saves it
    bool FUN_00451684(EEUnit *unit);                                // a unit leaves its group
    void FUN_004516c6(U32 time);                                    // its update
    // these add the parts of its groups that fit
    void FUN_004737e7(std::vector<EECPAttackSubGroup *> &groups, EECPCountScreen &screen);
    void FUN_0047384b(std::vector<EECPAttackSubGroup *> &groups, EECPGroupScreen &screen);
    void FUN_004738d6(std::vector<EECPAttackSubGroup *> &groups, EECPWonderScreen &screen);
    void FUN_00478c09(std::vector<EECPAttackSubGroup *> &groups, EECPDefenseScreen &screen);

    // (our name)
    EECPAttackGroup *GetGroup(U32 group) { return group < mGroups.size() ? mGroups[group] : NULL; }

    std::deque<EECPAttackGroup *> mGroups;      // 4
    EEComputerPlayer *mPlayer;                  // 18
    EECPPersonnel *mPersonnel;                  // 1c
    EECPIntelligence *mIntelligence;            // 20
    U32 mNextCleanup;                           // 24   (our name)
    S32 mUnknown28;                             // 28
    S32 mUpdated;                               // 2c   how many units it has updated in this update (our names)
    S32 mUpdatedLeast;                          // 30
    S32 mUnknown34;                             // 34
    S32 mUnknown38;                             // 38
};

ASSERT_SIZE(EECPAttackCommander, 0x3c);

#endif
