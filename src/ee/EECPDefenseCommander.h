// EECPDefenseCommander: a computer player's defence: how threatened its towns
// and its allies' are, and which groups go to which. The name is its RTTI's;
// docs/COMPUTERPLAYER.md.
#ifndef EE_EECPDEFENSECOMMANDER_H
#define EE_EECPDEFENSECOMMANDER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIFOUnitSelectionScreener.h"
#include "EEAIFOUnitsToKillScoringBase.h"
#include "EECPMilitaryAidPackage.h"
#include "EECPUMGatherUnitsScreenBase.h"

#include <deque>
#include <map>
#include <set>
#include <vector>

class EECPAGTask;
class EECPAttackCommander;
class EECPAttackGroup;
class EECPAttackSubGroup;
class EECPUSGatherUnitsFromDefendingGroups;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EETown;
class FSFile;
struct EEReplacedUnit;

// (our name) which parts of its groups are free to defend something
struct EECPDefenseScreen {
    EECPDefenseScreen(U16 area, bool withConnected, bool withTaken)         // ee:0042d2d9
    {
        mWithConnected = withConnected;
        mArea = area;
        mWithTaken = withTaken;
    }
    bool FUN_0042d32c(EECPAttackGroup *group);   // only those of groups that guard no continent
    bool FUN_0042d33c(EECPAttackSubGroup *group);
    void FUN_0042d421(std::map<S32, EECPMilitaryAidPackage *> &packages);   // takes what they have

    std::set<U32> mTaken;                               // 0    the numbers of those that have a town
    std::vector<EECPMilitaryAidPackage *> mPackages;    // c    whose
    std::set<S32> mKinds;                               // 1c   kSubGroupLand and so on
    U16 mArea;                                          // 28   the continent they have to be on, 0 for any
    bool mWithConnected;                                // 2a   or one that there's a way from to it
    bool mWithTaken;                                    // 2b
};

ASSERT_SIZE(EECPDefenseScreen, 0x2c);

// What a deathmatch's defence is made of: units on land that fight.
class EEAIFOGatherAllDeathMatchDefenseBuildUpUnits : public EEAIFOCurrentlyBuildableUnitScreener {
public:
    EEAIFOGatherAllDeathMatchDefenseBuildUpUnits(EEComputerPlayer *player) : EEAIFOCurrentlyBuildableUnitScreener(player) {}
    virtual bool FUN_0042d99d(EEUnitClass *unitClass) const;        // ee:004743c6
};

// Buildings but walls and towers.
class EECPUGatherBuildingUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherBuildingUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued, bool isEach)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, isEach)
    {
        mPlayer = player;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);        // ee:004741b1
    virtual bool FUN_0042dd24(EEUnit *unit);                                                // ee:004741e7
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);  // ee:00474228

    EEComputerPlayer *mPlayer;          // 10
};

// Ships, but those that carry others or fish.
class EECPUGatherNavalUnitsCount : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherNavalUnitsCount(EEComputerPlayer *player, bool hasUnits, bool hasQueued)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, false)
    {
        mPlayer = player;
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued);        // ee:004742f3
    virtual bool FUN_0042dd24(EEUnit *unit);                                                // ee:0047433a
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);  // ee:00474373

    EEComputerPlayer *mPlayer;          // 10
};

// The citizens themselves.
class EECPUGatherCitizenUnits : public EECPUMGatherUnitsScreenBase {
public:
    EECPUGatherCitizenUnits(EEComputerPlayer *player) : EECPUMGatherUnitsScreenBase(true, false, false) { mPlayer = player; }
    virtual ~EECPUGatherCitizenUnits() {}
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued) { return false; }   // ee:00475908
    virtual bool FUN_0042dd24(EEUnit *unit);                                                // ee:0047426b
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units);  // ee:004742a1

    EEComputerPlayer *mPlayer;          // 10
    std::deque<EEComplexUnit *> mUnits; // 14   (our name)
};

// To make room for ships
class EEAIFOUnitsToKillForNavalMaintenance : public EEAIFOUnitsToKillScoringBase {
public:
    EEAIFOUnitsToKillForNavalMaintenance(EEComputerPlayer *player);                         // ee:00477bdd
    virtual bool FUN_0042cf5e(EEComplexUnit *unit);                                         // ee:00477c0c
    virtual S32 FUN_0042cfb5(EEComplexUnit *unit);                                          // ee:00477c5b

    S32 mSoldiers;                      // 10   not used
    EEComputerPlayer *mPlayer;          // 14
};

class EECPDefenseCommander {
public:
    EECPDefenseCommander(EEComputerPlayer *player);
    virtual ~EECPDefenseCommander();

    void FUN_0047462a();                            // sends what defends nothing to attack somebody
    // finds a group for a town, with a package of its own if it has none; whether there was one
    bool FUN_004746ad(EEPlayer *player, S32 number, bool isNew);
    void FUN_004747c6();                            // looks at all the players
    // gives a town one of some groups
    bool FUN_00474835(std::vector<EECPAttackSubGroup *> &groups, EECPMilitaryAidPackage *package);
    void FUN_00474a6f();                            // more of them, before a deathmatch starts
    void FUN_00474cc8(U32 time);                    // what it does with those that are free
    void FUN_00474e82(EEPlayer *player, bool isGone);
    void FUN_00474e85();                            // helps an ally
    void FUN_00475120();                            // its citizens attack when it has too few buildings
    void FUN_004751f1();                            // a package for each of its towns
    // where a town is threatened: all, and the three places that are worst
    void FUN_00475270(EEPlayer *player, S32 number, std::map<U2DPoint<S32>, EECPThreat> &threats,
                      std::vector<EECPThreat> &strongest);
    bool FUN_004753a9(EECPMilitaryAidPackage *package);     // has a group made for a town
    void FUN_004755df();                            // deletes the packages
    void FUN_0047562c(EEPlayer *player);            // its citizens attack a player
    // adds the units that can leave its groups
    void FUN_00475938(const EECPUSGatherUnitsFromDefendingGroups &screener, std::vector<EEComplexUnit *> &units);
    // how threatened a town is, from 0 to 1, and by whom most
    KEPT FUN_004759ce(EETown *town, U32 &enemy, std::map<U2DPoint<S32>, EECPThreat> &threats, bool withThreats);
    S32 FUN_00475fe1();                             // how many soldiers it lacks
    // a player's town that's threatened most and has nobody yet; its number, 0 for none
    S32 FUN_004761b8(EEPlayer *player, EECPMilitaryAidPackage &package, U16 area);
    void FUN_00476428(U32 time);                    // its update
    S32 FUN_0047648f(U32 major, U32 minor, FSFile &file);   // loads it
    S32 FUN_004766d8(U32 major, U32 minor);                 // after loading everything
    // a task for a part of a group: something to guard or to go to; whether there is one
    bool FUN_004769f7(EECPAttackSubGroup *group, EECPAGTask &task, bool isGuard);
    void FUN_004775f3(U32 time);                    // when it does 00474cc8 again
    S32 FUN_00477656(U32 major, U32 minor, FSFile &file);   // saves it
    bool FUN_004777ea(EECPMilitaryAidPackage *package, bool isNew);     // finds a group for a town: one there is or a new one
    U32 FUN_0047793a(U32 time);                     // updates the packages, and deletes those of no use
    U32 FUN_004779fa(U32 time);                     // has ships made
    void FUN_005248d4();                            // these do nothing
    void FUN_006048ab(std::vector<EEReplacedUnit> &units);
    void FUN_006048ab(EEComplexUnit *wonder);

    KEPT FUN_0047a686(EETown *town, U32 &enemy);   // the same without the places
    EECPMilitaryAidPackage *FUN_0047a65c(S32 number)        // a town's, or NULL
    {
        std::map<S32, EECPMilitaryAidPackage *>::iterator at = mGroups.find(number);

        return at != mGroups.end() ? (*at).second : NULL;
    }

    std::map<S32, EECPMilitaryAidPackage *> mGroups;    // 4    by the number of their town
    std::vector<U32> mFreed;                            // 10   groups of packages that weren't saved (our name)
    std::vector<EECPMilitaryAidPackage *> mLoaded;      // 20   until everything is loaded (our name)
    EEComputerPlayer *mPlayer;                          // 30
    EECPAttackCommander *mAttackCommander;              // 34
    U32 mNextUpdate;                                    // 38
    U32 mUnknown3c;                                     // 3c   when it does 00474cc8 next
    U32 mNextShips;                                     // 40   when it looks whether it has enough of them (our name)
    U32 mNextCitizens;                                  // 44   when it looks whether these are to attack (our name)
    bool mIsActive;                                     // 48   it has chosen the task

#ifdef PORT
    // The Art of Conquest's, by where they are in its class (our names)
    void KeepCarrierPlanes();                           // src/aoc/EECPSpaceDefense.cpp has these
    void KeepSpaceShips(U32 time);
    void KeepBatteries(U32 time);
    void CloakCapitols();

    U32 mConquest48;                                    // when it looks at its ships in space
    U32 mConquest4c;                                    // and at its batteries against missiles
#endif
};

ASSERT_SIZE(EECPDefenseCommander, 0x4c);

#endif
