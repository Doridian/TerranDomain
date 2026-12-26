// EECPCombatManager: a computer player's soldiers: whom it attacks and when, by
// its groups for that, its defence, what it knows and who belongs where. The
// name is its RTTI's; docs/COMPUTERPLAYER.md describes it.
#ifndef EE_EECPCOMBATMANAGER_H
#define EE_EECPCOMBATMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include "EECPAGTask.h"

#include <map>
#include <vector>

class EEAIFOPAvailablePersonnelGatherer;
class EECPAttackCommander;
class EECPAttackGroup;
class EECPAttackSubGroup;
class EECPUnitSelector;
class EECPIntelligence;
class EECPCombatStrategy;
class EECPPersonnel;
class EECPPersonnelRequest;
class EECPUSGatherUnitsFromDefendingGroups;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;
class EEUnitClass;
class FSFile;
struct EEReplacedUnit;

// (our name) some of its units in one place
class EECPDefenseGroup {
public:
    unsigned char mUnknown0[0x34];
    U32 mUnknown34;                     // 34   a time
};

class EECPDefenseCommander {
public:
    EECPDefenseCommander(EEComputerPlayer *player);
    virtual ~EECPDefenseCommander();

    void FUN_00474a6f();                            // more of them, before a deathmatch starts
    void FUN_00474e82(EEPlayer *player, bool isGone);
    // a task for a part of a group: something to guard or to go to
    void FUN_004769f7(EECPAttackSubGroup *group, EECPAGTask &task, bool isGuard);
    // adds the units that can leave its groups
    void FUN_00475938(const EECPUSGatherUnitsFromDefendingGroups &screener, std::vector<EEComplexUnit *> &units);
    void FUN_00476428(U32 time);                    // its update
    S32 FUN_0047648f(U32 major, U32 minor, FSFile &file);   // loads it
    S32 FUN_004766d8(U32 major, U32 minor);                 // after loading everything
    S32 FUN_00477656(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_005248d4();                            // these do nothing
    void FUN_006048ab(std::vector<EEReplacedUnit> &units);
    void FUN_006048ab(EEComplexUnit *wonder);

    std::map<U32, EECPDefenseGroup *> mGroups;      // 4
    unsigned char mUnknown10[0x24];
    EECPAttackCommander *mAttackCommander;          // 34
    U32 mNextUpdate;                                // 38
    U32 mUnknown3c;                                 // 3c   a time
    unsigned char mUnknown40[8];
    bool mIsActive;                     // 48   it has chosen the task
};

ASSERT_SIZE(EECPDefenseCommander, 0x4c);

class EECPCombatManager {
public:
    EECPCombatManager(EEComputerPlayer *player);
    virtual ~EECPCombatManager();
    // sends groups to a place that a player (one of its allies) asked for; it
    // answers its own computer's player in the chat if isAnswering
    virtual void FUN_0047111d(EEPlayer *from, const U2DPoint<S32> &where, bool canBeNew, bool isAnswering,
                              bool withLand, bool withAir, bool withSea);

    EEComputerPlayer *GetPlayer() const { return mPlayer; }             // (our names)
    EECPIntelligence *GetIntelligence() const { return mIntelligence; }
    EECPPersonnel *GetPersonnel() const { return mPersonnel; }

    void FUN_0046f289(U32 unit, U32 area);                  // a scenario has it attack one of the two
    void FUN_0046f3a6(U32 unit, U32 area);                  // and defend
    bool FUN_0046f4c1(EECPPersonnelRequest *request, EEComplexUnit *unit);  // whether a group takes a unit
    void FUN_0046f4ff(U32 time);                            // attacks somebody, when it's time
    void FUN_0046fcf9();
    void FUN_0046fd01(EEPlayer *player, bool isGone);     // a player is no more, or no enemy any more
    void FUN_0046fd28(EEComplexUnit *unit, bool);           // a unit of its isn't safe where it is
    bool FUN_0046ff24(EECPAttackSubGroup *group);           // calls for help where a group on land is
    void FUN_0046ffb7(EEPlayer *player);                    // answers an ally: attacks a player
    void FUN_004700e9(EEPlayer *player);                    // and defends one
    void FUN_00470151(std::vector<EEComplexUnit *> &units);
    // any of the tasks that scenarios gave it to defend something on a continent
    bool FUN_00470160(EECPAGTask &task, bool isOnLand, bool isOnWater, U16 continent);
    S32 FUN_0047049e();                                     // how many soldiers more its population leaves room for
    S32 FUN_0047051f();                                     // how many soldiers it may have
    void FUN_0047056a(U32 area);                            // its groups for a place are done with it
    void FUN_004705cb(U32 unit);                            // for a unit
    bool FUN_00470652(EEComplexUnit *unit);
    // whether a task is one to attack with, or to defend with, and somebody there is for it
    bool FUN_0047067a(const EECPAGTask &task, const EECPCombatStrategy &strategy, const std::vector<U32> &units);
    bool FUN_004706de(U32 area, U32 unit, bool isAttack);   // whether one attacks this, or defends it
    bool FUN_004707d8(EEComplexUnit *unit);                 // whether a unit can fight now
    bool FUN_00470823(EEUnitClass *unitClass);              // whether its units can fight
    S32 FUN_004708a1(U32 major, U32 minor, FSFile &file);   // loads it
    void FUN_00470e16(S32 epoch);                           // the player has a new epoch
    EEComplexUnit *FUN_00470ff5(EEPlayer *player);          // what to attack or defend of a player
    void FUN_004716bc();
    void FUN_004716d1(std::vector<EEReplacedUnit> &units);  // units become others
    bool FUN_004716f9(U32 unit, bool withGroups);           // a scenario has it defend a unit no more
    void FUN_004717e1(EEUnit *unit);
    void FUN_004717f0();                                    // forgets what is no more
    bool FUN_004718ba(U32 area, bool withGroups);           // a scenario has it defend a place no more
    S32 FUN_00471980(U32 major, U32 minor);                 // after loading everything
    S32 FUN_00471cb4(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_00471f29(EEUnit *unit);                        // it has a unit more
    void FUN_00471f8e(EEUnit *unit);                        // and one less
    bool FUN_00472037(EEUnit *unit, bool isFree);           // a unit leaves its group
    static bool FUN_00472067(U32 unitClass);                // whether a class can be in a group
    static bool FUN_004720bd(EEUnit *unit);                 // whether a unit can
    void FUN_004720d8(U32 time);                            // its update
    void FUN_00472120(U32 time);                            // attacks the wonders of a team that is about to win
    void FUN_00472427(EEComplexUnit *wonder);               // attacks one
    void FUN_0047283e(EEComplexUnit *wonder);               // defends one
    void FUN_00472bc1(EEComplexUnit *wonder);               // somebody has a wonder

    U32 TakeGroupNumber() { return mNextGroup++; }  // (our names)
    U32 TakeSubGroupNumber() { return mNextSubGroup++; }

    std::map<U2DPoint<S32>, S32> mUnsafe;           // 4    how often a region wasn't safe (our name)
    std::vector<EECPAGTask> mDefenseTasks;          // 10   what scenarios have it do (our names)
    std::vector<EECPAGTask> mAttackTasks;           // 20
    std::vector<U32> mWonderTimes;                  // 30   when it attacks wonders next (our name)
    EECPUnitSelector *mUnitSelector;                // 40
    EEComputerPlayer *mPlayer;                      // 44
    EECPAttackCommander *mAttackCommander;          // 48
    EECPDefenseCommander *mDefenseCommander;        // 4c
    EECPIntelligence *mIntelligence;                // 50
    EECPPersonnel *mPersonnel;                      // 54
    U32 mNextGroup;                                 // 58   the numbers for its next group and part of one (our names)
    U32 mNextSubGroup;                              // 5c
    bool mUnknown60;                                // 60   an enemy got a wonder: it attacks at once
    bool mUnknown61;                                // 61   an enemy is about to win by wonders
    bool mIsActive;                                 // 62   it has chosen to improve its units
    bool mUnknown63;                                // 63
    bool mUnknown64;                                // 64   off while it kills units of its own
};

ASSERT_SIZE(EECPCombatManager, 0x68);

#endif
