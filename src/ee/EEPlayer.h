// EEPlayer: a player of the game: its units, resources, technologies and
// relations to others. The first, number 0, is the world, which owns trees and
// animals. EEHumanPlayer and EEComputerPlayer derive from it. "EEPlayer.cpp".
// Only declared so far; which topic has what: docs/GAMECODE.md.
#ifndef EE_EEPLAYER_H
#define EE_EEPLAYER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "Class_0052198c.h"
#include "EEPPlayerEventList.h"
#include "EEComplexUnit.h"
#include "EEPlayerStatistics.h"
#include "EEUnitClass.h"
#include "RTSPlayer.h"
#include "UReferenceContainer.h"

#include <map>
#include <set>
#include <vector>

class EEActiveGroup;
class EEAirTrafficControl;
class EEButtonObject;
class EEComplexUnit;
class EEComputerPlayer;
class EEGroup;
class EEHerd;
class EEPPatrolGroup;
class EESavedGroup;
class EESelectedGroup;
class EETechTree;
class EETechTreeNode;
class EETown;
class EEUnit;
class EEUnitClass;
class EEUnitClassUpgrade;
class EEWUnitsOffMapInfo;
class RTSTile;

const U32 kSavedGroupCount = 20;
const U32 kPlayerCount = 17;                    // with the world

// An improvement of a unit class that a player waits for.
struct EEQueuedImprovement {
    float mUnknown0;
    std::vector<S32> mUnknown4;                 // "Queued Improvements"
};

class EEPlayer : public RTSPlayer {
public:
    EEPlayer();
    EEPlayer(const UWideString &name, U32 number);
    virtual ~EEPlayer();
    virtual void FUN_0055f8bb(bool keepIDs, bool letGo);
    virtual void FUN_005554fb();
    virtual void FUN_0055fa26();
    virtual void FUN_0055fa5c(ESChecksum &checksum);
    virtual S32 FUN_00556a76();
    virtual S32 FUN_0055fc01(U32 major, U32 minor, FSFile &file);
    virtual void FUN_005592bf();
    virtual S32 FUN_0055fd9b(U32 major, U32 minor);
    virtual S32 FUN_0055fdc0(U32 major, U32 minor, FSFile &file);
    virtual void FUN_0055f8fb(RTSUnit *unit, bool keepID);
    virtual void FUN_00555eb1(RTSUnit *unit);
    virtual S32 FUN_00558cdd(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00559515();
    virtual void FUN_00559db2(RTSUnit *unit);
    virtual S32 FUN_0055b25c(RTSUnit *unit, U32 major, U32 minor, FSFile &file);
    virtual void FUN_0055473f(EEUnitClass *unitClass, S32 improvement, float share);    // gives back its cost
    bool FUN_00554e85(EEUnit *unit, bool isAdding);                 // selects a unit: whether there's room for more
    void FUN_00559850(EEPPatrolGroup *group);                       // one less
    void FUN_005545c9(EEPPatrolGroup *group);                       // one more, with a reference of its own
    virtual void FUN_005546f5(EETechTreeNode *technology, S32 unitClass, float share);    // the same
    virtual void FUN_0042f783(S32 resource, S32 amount);            // adds to a resource
    virtual void FUN_005553de(EEComplexUnit *unit);
    virtual S32 FUN_00555e93(bool, bool);
    virtual bool FUN_0055574d(S32 technology, S32, S32, S32, S32, S32);
    virtual void FUN_0043033e(S32, S32);
    virtual void FUN_00555b7d();                                    // deletes its herds
    virtual void FUN_004306e8();
    virtual void FUN_00555bc6();                                    // deletes its towns
    virtual void FUN_00555ce7(EEUnit *unit);
    virtual S32 FUN_004a0229(S32 cost);                             // what it pays of a cost
    virtual bool FUN_00556854(EEUnit *unit, EEUnit *by, S32 hitPoints);
    virtual bool Slot74();                                          // whether a person plays it
    virtual S32 FUN_004a0230(S32);
    virtual S32 FUN_00556ebc(S32);
    virtual bool FUN_00557115(EETechTreeNode *technology, S32 unitClass, S32);
    virtual void FUN_00557147(U32 player, S32 damage, EEUnit *unit);    // another player did damage to a unit
    virtual void FUN_0043d2fd(S32);
    virtual void FUN_00558f45(EEUnit *unit);
    virtual void FUN_0055c7c0();
    virtual void FUN_0055c802();                                    // a tick
    virtual void FUN_0043d724(S32, S32);
    virtual void FUN_00558fa5(EEUnit *unit);
    virtual S32 FUN_0055a06c(U32 major, U32 minor);
    virtual void FUN_0055a569(S32);
    virtual void FUN_004a0236(S32 value);
    virtual void FUN_0043f4ed(EEComplexUnit *unit);
    virtual void FUN_0055bf4a(EEUnitClass *unitClass, S32 improvement); // pays for it
    virtual void FUN_0055be2c(EETechTreeNode *technology, S32 unitClass, float share);    // the same
    virtual void FUN_0055be18(S32 resource, S32 amount);            // subtracts
    virtual void FUN_0055c00e();
    virtual void FUN_0055c315(EEUnit *unit);                        // it has a unit more
    virtual void FUN_0055c397(EEUnit *unit, bool);                  // and one less
    virtual void FUN_0055c567(EEComplexUnit *unit);
    virtual void FUN_0043f8e7(S32);
    virtual bool FUN_0043fee3(EEComplexUnit *unit);
    virtual void FUN_0043ff5f(EEComplexUnit *unit);
    virtual void FUN_0055a5cc(S32 unitClass);

    U32 FUN_0040dcce() const { return mTowns.size(); }
    EEUnitClassUpgrade *GetUpgrade(U32 unitClass)  { return mUpgrades[unitClass]; }

    EETechTree *GetTechTree() const { return mTechTree; }
    U32 GetUnknownae8() const { return mUnknownae8; }


    // whether neither is the other's enemy
    bool FUN_00513b62(EEPlayer *other)
    {
        return other == this || (!mIsEnemy[other->mPlayerNumber] && !other->mIsEnemy[mPlayerNumber]);
    }
    EEActiveGroup *FUN_005567b9(EEComplexUnit *unit);               // the one that a unit is in, or NULL
    void AddEvent(const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew)    // (our name)
    {
        mEvents.FUN_0055eda6(where, kind, player, value, isNew);
    }
    EEAirTrafficControl *GetAirTrafficControl(S32 kind) const { return mAirTrafficControls[kind - 1]; }
    void AddActiveGroup(EEActiveGroup *group) { mActiveGroups.push_back(group); }

    // one of its units has an order to attack, or hasn't any more (our names)
    void AddAttacker()
    {
        if (mUnknownab4 == 0)
            mUnknowna28 = 2;
        mUnknownab4++;
    }
    void RemoveAttacker()
    {
        if (--mUnknownab4 == 0)
            mUnknowna28 = 1;
    }
    void FUN_005544d8(U32 unitClass, S32 improvement, bool, bool);  // improves a class
    void FUN_00554640(std::vector<U32> &units);                     // selects those that aren't selected, and the other way round
    void FUN_0055480e(U32 unit, bool);                              // selects it, too
    void FUN_00554887(std::vector<U32> &units);                     // selects them, too
    bool FUN_00555575(U32 unitClass, S32 improvement, UWideString &text);   // whether it can improve it; text says why not
    void FUN_00555c79(U32 savedGroup);                              // empties it
    S32 FUN_00556bb4(U32 unitClass, S32 improvement);
    void FUN_005596d5(U32 unitClass, S32 improvement, S32);        // takes an improvement back
    void FUN_005598b4(U32 unit);                                    // doesn't select it any more
    void FUN_0055b2e2(U32 unit, bool, bool);                        // selects it alone
    void FUN_0055b3fb(std::vector<U32> &units);                     // selects these alone
    void FUN_0055bbe0(U32 unitClass);                               // mUnknowna2c
    void FUN_00554b86(EEUnit *unit);                                // a unit leaves the map
    EEUnit *FUN_00556490(EEComplexUnit *unit);                      // the nearest that's to be built, or NULL
    void FUN_0055cd08(U32 unitClass);                               // notes a class whose buttons may not be loaded
    void FUN_0055cd84(U32 unitClass);                               // one whose media may not be
    void FUN_00554e1c(EEUnit *unit);                                // one of mUnknown7ec if it isn't yet
    void FUN_0055495e(EEComplexUnit *unit);                         // one of mUnknown894 if it isn't yet
    void FUN_0055542d(EEComplexUnit *unit, bool);                   // it has a unit that makes a technology
    bool FUN_0055c5bb(U32 unitID);                                  // whether a unit was loaded with the scenario
    void FUN_00555a56(S32 object, EEButtonObject *button, S32);
    EEPPatrolGroup *FUN_00556dcf(U32 id);
    EEWUnitsOffMapInfo *FUN_005570af(EEUnit *unit);                 // of a unit that is in another; NULL without
    void FUN_00557182();                                            // makes what it has
    void FUN_00558c93(U32 unitClass);                               // references a class's media
    void FUN_00558cb6(U32 unitClass, unsigned char which);
    void FUN_00559153(RTSTile *tile, U32 x, U32 y);                 // a unit of it sees a tile
    void FUN_00555ef7(RTSTile *tile);                               // and doesn't any more
    void FUN_00559e80(EEUnit *unit);                                // a unit is gone from it, into another
    void FUN_0055bb9f(EEUnit *unknown9d8, bool);                    // makes it mUnknown9d8
    void FUN_00559df7(EEUnit *unit);                                // a unit comes back to it
    void FUN_0055c07f(U32 unitClass);
    void FUN_0055bb7c(EEUnit *unknown9d8);                          // makes it mUnknown9dc
    void FUN_0055c618();                                            // selects nothing
    void FUN_00555f79(const U2DPoint<S32> &where);                  // doesn't see the tiles around an attacker any more
    void FUN_0055921b(const U2DPoint<S32> &where);                  // sees them
    void FUN_0055c0a2(S32 unitClass);                               // lets go of a class's media

    Class_0052198c mUnknown468;                                     // 468
    EEPlayerStatistics mStatistics;                                 // 4a8
    UString mUnknown7ac;                                            // 7ac
    std::vector<EEWUnitsOffMapInfo *> mUnknown7bc;                  // 7bc
    std::vector<EETown *> mTowns;                                   // 7cc
    std::vector<EEHerd *> mHerds;                                   // 7dc
    std::vector<EEUnit *> mUnknown7ec;                              // 7ec units to delete
    std::map<S32, S32> mUnknown7fc;                                 // 7fc how many wonders of a kind
    std::set<S32> mUnknown808;                                      // 808
    std::vector<UString> mUnknown814;                               // 814 what was wrong with the units
    std::vector<EEPlayer *> mUnknown824;                            // 824 who sees what it sees
    std::vector<EEGroup *> mUnknown834;                             // 834 groups, one after its last tick
    std::vector<EEActiveGroup *> mActiveGroups;                     // 844
    std::vector<EEGroup *> mUnknown854;                             // 854
    std::vector<EEPPatrolGroup *> mPatrolGroups;                    // 864
    std::vector<EEUnitClassUpgrade *> mUpgrades;                    // 874 kUnitClassCount
    std::vector<EEPlayer *> mAllies;                                // 884
    std::vector<EEComplexUnit *> mUnknown894;                       // 894
    UReferenceContainer<EEComplexUnit *> mUnknown8a4;               // 8a4
    std::vector<U32> mUnknown8b8;                                   // 8b8 the ids of the last, loaded
    std::vector<U32> mUnknown8c8;                                   // 8c8 ids of the units loaded
    std::vector<S32> mUnknown8d8;                                   // 8d8 unit classes
    std::vector<S32> mUnknown8e8;                                   // 8e8 the kinds of its wonders
    UReferenceContainer<EEComplexUnit *> mUnknown8f8;               // 8f8
    std::vector<U32> mUnknown90c;                                   // 90c the ids of the last, loaded
    std::map<S32, EEQueuedImprovement> mQueuedImprovements;         // 91c by the unit class
    EEPPlayerEventList mEvents;                                     // 928
    EESavedGroup *mSavedGroups[kSavedGroupCount];                   // 964
    EEComputerPlayer *mComputerPlayer;                              // 9b4 itself, or NULL
    U32 mUnknown9b8;                                                // 9b8
    EESelectedGroup *mSelection;                                    // 9bc the units it has selected, as all machines have it
    EESelectedGroup *mPredictedSelection;                           // 9c0 with its orders that haven't come back yet
    EESelectedGroup *mUnknown9c4;                                   // 9c4
    U32 mUnknown9c8;                                                // 9c8
    EEAirTrafficControl *mAirTrafficControls[2];                    // 9cc
    EETechTree *mTechTree;                                          // 9d4
    EEUnit *mUnknown9d8;                                            // 9d8 these two as the selections
    EEUnit *mUnknown9dc;                                            // 9dc
    U32 mUnknown9e0;                                                // 9e0 1
    U32 mIsEnemy[kPlayerCount];                                     // 9e4 what each player is to it: 0, a friend
    U32 mUnknowna28;                                                // a28
    U32 mUnknowna2c;                                                // a2c a unit class
    U32 mUnknowna30;                                                // a30
    float mUnknowna34;                                              // a34 1
    float mUnknowna38;                                              // a38
    float mUnknowna3c;                                              // a3c
    float mUnknowna40;                                              // a40
    U32 mUnknowna44[10];                                            // a44
    U32 mUnknowna6c;                                                // a6c
    S32 mUnknowna70[kPlayerCount];                                  // a70 the damage each player did to it
    U32 mUnknownab4;                                                // ab4 how many attack others
    U32 mUnknownab8[10];                                            // ab8
    U32 mUnknownae0;                                                // ae0
    U32 mUnknownae4;                                                // ae4
    U32 mUnknownae8;                                                // ae8 1
    U32 mUnknownaec;                                                // aec
    S32 mResources[7];                                              // af0 by the kind of resource, from 2
    S32 mUnknownb0c;                                                // b0c
    S32 mUnknownb10;                                                // b10
    S32 mUnknownb14;                                                // b14
    S32 mUnknownb18;                                                // b18
    S32 mUnknownb1c;                                                // b1c
    S32 mUnknownb20;                                                // b20
    S32 mUnknownb24;                                                // b24
    S32 mUnknownb28;                                                // b28
    bool mUnknownb2c[kPlayerCount];                                 // b2c true
    bool mUnknownb3d;                                               // b3d
    bool mUnknownb3e;                                               // b3e
    bool mUnknownb3f;                                               // b3f true: shares what it sees
    bool mUnknownb40;                                               // b40
    bool mUnknownb41;                                               // b41
    bool mUnknownb42;                                               // b42
    bool mUnknownb43;                                               // b43
    bool mUnknownb44;                                               // b44
    bool mUnknownb45;                                               // b45
    bool mUnknownb46;                                               // b46
    bool mUnknownb47;                                               // b47
    bool mUnknownb48;                                               // b48
    bool mUnknownb49;                                               // b49
};

ASSERT_SIZE(EEPlayer, 0xb4c);

#endif
