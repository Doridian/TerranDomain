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
#include <vector>

class FSFileSpec;
class NEMessage;
class EEActiveGroup;
class EESoundObject;
class EEGraphicObject;
class RTSTile;
class EEAirTrafficControl;
class EEButtonObject;
class EEComplexUnit;
class EEComputerPlayer;
class EEGroup;
class EEHerd;
class EEHumanPlayer;
class EEPPatrolGroup;
class EESavedGroup;
class EESelectedGroup;
class EETechTree;
class EETechTreeNode;
class EETown;
class EEUnit;
class EEUnitClass;
class EEUnitClassUpgrade;
class EEUnitSet;
struct EEReplacedUnit;
class EEWUnitsOffMapInfo;
class FSFileSpec;
class RTSMap;
class RTSTile;

const U32 kSavedGroupCount = 20;
#ifdef PORT
const S32 kAirTrafficRoom = 4;                  // kAirTrafficKinds is in Edition.h
#else
const S32 kAirTrafficKinds = 2;
const S32 kAirTrafficRoom = kAirTrafficKinds;
#endif
const U32 kPlayerCount = 17;                    // with the world

// An improvement of a unit class that a player waits for.
struct EEQueuedImprovement {
    EEQueuedImprovement() : mUnknown0(0.0f) {}

    float mUnknown0;
    std::vector<U32> mUnknown4;                 // "Queued Improvements"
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
    virtual bool FUN_00556a76();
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
    virtual void FUN_0042f783(S32 resource, S32 amount) { mResources[resource] += amount; }     // adds to a resource
    virtual void FUN_005553de(EEComplexUnit *unit);
    virtual S32 FUN_00555e93(bool, bool);
    // whether it can have a technology; text says why not
    virtual bool FUN_0055574d(S32 technology, S32, S32, bool, S32, UWideString *text);
    virtual void FUN_0043033e(EEPlayer *other, bool isGone);
    virtual void FUN_00555b7d();                                    // deletes its herds
    virtual void FUN_004306e8();
    virtual void FUN_00555bc6();                                    // deletes its towns
    virtual void FUN_00555ce7(EEUnit *unit);
    virtual S32 FUN_004a0229(S32 cost) { return cost; }             // what it pays of a cost
    virtual bool FUN_00556854(EEUnit *unit, EEUnit *by, U32 hitPoints);
    virtual bool Slot74() { return false; }                         // whether a person plays it
    virtual S32 FUN_004a0230(S32) { return 1; }
    virtual S32 FUN_00556ebc(S32);
    void AddUnknownb10(S32 places) { mUnknownb10 += places; }       // (our name)
    void RemoveUnknownb10(S32 places) { mUnknownb10 -= places; }    // (our name)
    S32 FUN_00556e11(bool, bool);                                   // the places its units take
    virtual bool FUN_00557115(EETechTreeNode *technology, S32 unitClass, S32);
    virtual void FUN_00557147(U32 player, S32 damage, EEUnit *unit);    // another player did damage to a unit
    virtual void FUN_0043d2fd(S32);
    virtual void FUN_00558f45(EEUnit *unit);
    virtual void FUN_0055c7c0();
    virtual void FUN_0055c802();                                    // a tick
    virtual void FUN_0043d724(EEPlayer *from, const U2DPoint<S32> &where);     // an ally sent a flare
    virtual void FUN_00558fa5(std::vector<EEReplacedUnit> &units);                 // units become others
    virtual S32 FUN_0055a06c(U32 major, U32 minor);
    virtual void FUN_0055a569(S32);
    virtual void FUN_004a0236(S32 value) { mUnknowna28 = value; }
    virtual void FUN_0043f4ed(EEComplexUnit *unit);
    virtual void FUN_0055bf4a(EEUnitClass *unitClass, S32 improvement); // pays for it
    virtual void FUN_0055be2c(EETechTreeNode *technology, S32 unitClass, float share);    // the same
    virtual void FUN_0055be18(S32 resource, S32 amount);            // subtracts
#ifdef PORT
    // With The Art of Conquest's Metallurgy, gold and iron pay for each other
    static bool IsMetal(S32 resource);
    bool CanPayWithMetals(EETechTreeNode *technology, S32 unitClass, float share, S32 count);
    void PayWithMetals(S32 amount);
    EETechTreeNode *GetSmallCenter();
#endif
    virtual void FUN_0055c00e();
    virtual void FUN_0055c315(EEUnit *unit);                        // it has a unit more
    virtual void FUN_0055c397(EEUnit *unit, bool);                  // and one less
    virtual void FUN_0055c567(EEComplexUnit *unit);
    virtual void FUN_0043f8e7(S32);
    virtual bool FUN_0043fee3(EEComplexUnit *unit);
    virtual void FUN_0043ff5f(EEComplexUnit *unit) {}
    virtual bool FUN_0055a5cc(U32 unitClass);                       // starts its next queued improvement: whether there's none

    EEUnitClassUpgrade *GetUpgrade(U32 unitClass)  { return mUpgrades[unitClass]; }
    EEUnitClassUpgrade *GetUpgradeOf(EEUnitClass *unitClass) { return GetUpgrade(unitClass->GetIndex()); }  // (our name)

    EETechTree *GetTechTree() const { return mTechTree; }
    void AddToStatistic(U32 statistic, U32 amount) { mStatistics.FUN_0055dbcf(statistic, amount); }     // (our name)
    KEPT GetUnknowna38() const { return mUnknowna38; }             // our names
    void SetUnknowna38(float value) { mUnknowna38 = value; }
    U32 GetUnknownae8() const { return mUnknownae8; }


    bool IsNoEnemy(EEPlayer *other) const { return other == this || mIsEnemy[other->mPlayerNumber] == 0; }  // (our name)
    bool IsEnemy(EEPlayer *other) const { return other != this && mIsEnemy[other->mPlayerNumber] != 0; }     // (our name)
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
    KEPT GetUnknowna34() const { return mUnknowna34; }
    KEPT GetUnknowna3c() const { return mUnknowna3c; }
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
    void FUN_005544d8(U32 unitClass, U32 improvement, bool, bool);  // improves a class
    void FUN_00554640(const std::vector<U32> &units);                     // selects those that aren't selected, and the other way round
    void FUN_0055480e(U32 unit, bool);                              // selects it, too
    void FUN_00554887(const std::vector<U32> &units);                     // selects them, too
    bool FUN_00555575(U32 unitClass, S32 improvement, UWideString *text);   // whether it can improve it; text says why not
    bool FUN_00555710(U32 unitClass, S32, UWideString *text);       // the same for making a unit
    bool FUN_00555954(U32 unitClass, S32 improvement, S32);         // whether it can be improved more
    bool FUN_00555a06(S32 technology, float share, UWideString *text);      // whether it can pay for one
    bool FUN_00556faa(EETechTreeNode *technology, S32 unitClass, float share, S32 count);   // whether its resources are enough for so many
    S32 FUN_00556b41(U32 unitClass, S32 improvement) const;         // its level with those that are queued, or -1
    void FUN_00555c79(U32 savedGroup);                              // empties it
    S32 FUN_00556bb4(U32 unitClass, S32 improvement) const;         // how often it is queued after the first
    bool FUN_00556c16(U32 unitClass, S32 improvement);              // whether it can't be improved more
    void FUN_00556d0d();                                            // gives its herds new ids
    void FUN_00556d6e();                                            // and its towns
    bool FUN_00556ed1(EETechTreeNode *technology, S32 unitClass, S32 count);    // whether it can pay for it in the other way
    U32 FUN_0055701a();                                             // which of the world's mTeams it's in
    EETown *FUN_0055706e(S32 number);                               // NULL without
    EEWUnitsOffMapInfo *FUN_005570af(EEUnit *unit);                 // NULL without
    U32 FUN_005570fd(U32 index);                                    // since when it has a wonder
    void FUN_00557535(EEHerd *herd, bool isSeen);                   // a herd's animals die
    void FUN_00557585();                                            // deletes the units of mUnknown7ec
    void FUN_00558c38();                                            // collects mUnknown8d8
    void FUN_00559117();
    void FUN_00559153(RTSTile *tile, S32 x, S32 y);                 // sees a tile, and its allies do
    void FUN_00559241(RTSTile *tile, S32 x, S32 y);                 // it alone
    void FUN_00559299(const U2DPoint<S32> &where);                  // the same
    void FUN_0055940d(EEPlayer *player);                            // isn't its ally any more
    void FUN_00559472(EEPlayer *player);                            // another doesn't see what it sees any more
    void FUN_005598d5(EEComplexUnit *unit);                         // its last wonder of a kind is gone
    void FUN_00559cfa(EEComplexUnit *unit);                         // an animal leaves its herd
    void FUN_00559e80(EEUnit *unit);                                // doesn't select it any more
    void FUN_00559eca(EEComplexUnit *unit);                         // a building leaves its town
    void FUN_00559fb9(EEComplexUnit *unit);                         // it has a wonder less
    UWideString &FUN_0055d817() { return mName; }
    void FUN_005596d5(U32 unitClass, S32 improvement, bool notFirst);      // takes an improvement back
    void FUN_005598b4(U32 unit);                                    // doesn't select it any more
    void FUN_0055b2e2(U32 unit, bool, bool);                        // selects it alone
    void FUN_0055b3fb(const std::vector<U32> &units);                     // selects these alone
    void FUN_0055bbe0(U32 unitClass);                               // mUnknowna2c
    void FUN_00554b86(EEUnit *unit);                                // a unit leaves the map
    void FUN_0055cd08(U32 unitClass);                               // notes a class whose buttons may not be loaded
    void FUN_0055cd84(U32 unitClass);                               // one whose media may not be
    void FUN_00555a56(U32 unitClass, EEButtonObject *was, EEButtonObject *is);
    EEPPatrolGroup *FUN_00556dcf(U32 id);
    void FUN_005545e3(EEPlayer *player);                            // another sees what it sees
    void FUN_00554932(U32 time);                                    // its wonders are later by that much
    void FUN_0055495e(EEComplexUnit *unit);                         // into mUnknown894
    // adds its herds that pass a test
    template <class Test>
    void FUN_004a0007(const Test &test, std::vector<EEHerd *> &herds) const
    {
        for (S32 i = mHerds.size() - 1; i >= 0; i--)
            if (test(mHerds[i]))
                herds.push_back(mHerds[i]);
    }
    bool FUN_00554bfd(EEComplexUnit *unit);                         // puts an animal in a herd
    void FUN_00554e1c(EEUnit *unit);                                // into mUnknown7ec
    bool FUN_00554f11(EEComplexUnit *unit);                         // puts a building in a town, and makes two one
    void FUN_005553f2(EEComplexUnit *unit);                         // into mUnknown8a4
    void FUN_0055542d(EEComplexUnit *unit, bool isLoading);         // it has a wonder more
    void FUN_00555a9d(U32 unitClass, EESoundObject *sound, S32 index);
    void FUN_00555ac5(U32 unitClass, EESoundObject *sound);
    void FUN_00555ae9(U32 unitClass, EESoundObject *sound);
    void FUN_00555b0d(U32 unitClass, EEGraphicObject *graphic);
    void FUN_00555b31(U32 unitClass, EEButtonObject *button);
    void FUN_00555b55(U32 unitClass, EESoundObject *sound, S32 index);
    void FUN_00555c1a(U32 unitClass);                               // it has no improvements queued any more
    void FUN_00555c9f();                                            // empties mUnknown894
    void FUN_00555e0b(U32 unitClass, U32 to);                       // its queued improvements are another's
    void FUN_00555ef7(RTSTile *tile);                               // doesn't see a tile any more, nor do its allies
    void FUN_00555f97(RTSTile *tile);                               // it alone
    void FUN_0055609b(EEUnit *unit);
    void FUN_005560c3();                                            // puts all its animals in herds
    void FUN_0055618a();                                            // puts all its buildings in towns
    void FUN_0055636c(NEMessage *message);                          // carries it out for the predicted selection
    EETown *FUN_005563f1(const U2DPoint<S32> &tile, bool inArea) const;   // the nearest town
    EEComplexUnit *FUN_00556490(EEUnit *unit) const;                      // the nearest of mUnknown8a4, to be built, within 10 tiles
    EETown *FUN_0055691a(const U2DPoint<S32> &tile, U2DPoint<S32> &nearest);    // the nearest, and its nearest tile
    EETown *FUN_00556a8c(EEUnit *unit);                             // the town that a unit is in, or NULL
    void FUN_00556ae2(std::vector<EEHerd *> &herds, S32 object);    // adds its herds of an animal
    U32 FUN_00547df5() const { return mUnknown834.size(); }
    U32 FUN_0040dcce() const { return mTowns.size(); }
    EETown *GetTown(S32 i) { return mTowns[i]; }                    // (our name)
    // adds its towns that pass a test
    template <class Test>
    void FUN_00478c6e(const Test &test, std::vector<EETown *> &towns) const
    {
        for (S32 i = mTowns.size() - 1; i >= 0; i--)
            if (test(mTowns[i]))
                towns.push_back(mTowns[i]);
    }
    template <class Better>
    EETown *FUN_0047e5be(const Better &better) const                      // the best of its towns
    {
        EETown *best = NULL;

        for (S32 i = mTowns.size() - 1; i >= 0; i--)
            if (better(mTowns[i], best))
                best = mTowns[i];
        return best;
    }
    void FUN_00555fbc(const U2DPoint<S32> &where);                  // the same
    void FUN_00555fda(FSFileSpec &file);                            // writes what of its classes is loaded
    void FUN_005564fb(EEComplexUnit *unit);                         // what its first wonder of a kind does
    EEComplexUnit *FUN_00558f13(EEUnit *unit);               // the next one; the first after NULL
    void FUN_00559fa6(EEComplexUnit *unit);                         // out of mUnknown8a4
    void FUN_0055b4ad(EEUnit *unit);
    void FUN_0055bb9f(EEUnit *unit, bool);                          // selects it, or nothing, alone
    void AddTown(S32 number, EETown *town) { mUnknown808.insert(std::make_pair(number, town)); }    // (our name)
    void FUN_0055d891(S32 town)                                     // it hasn't this town any more
    {
        std::map<S32, EETown *>::iterator at = mUnknown808.find(town);

        if (at != mUnknown808.end())
            mUnknown808.erase(at);
    }
    U32 FUN_00642e3d(U32 unitClass)                                 // the improvement it's at, or 16
    {
        return mQueuedImprovements.find(unitClass) != mQueuedImprovements.end() ? mQueuedImprovements.find(unitClass)->second.mUnknown4.front() : 16;
    }
    KEPT FUN_00642e87(U32 unitClass)                               // the time it has left, 0 without one
    {
        return mQueuedImprovements.find(unitClass) != mQueuedImprovements.end() ? mQueuedImprovements.find(unitClass)->second.mUnknown0 : 0.0f;
    }
    void FUN_00557182();                                            // makes what it has
    void FUN_00558c93(U32 unitClass);                               // references a class's media
    void FUN_00558cb6(U32 unitClass, unsigned char which);
    void FUN_00559df7(EEUnit *unit);                                // a unit comes back to it
    void FUN_0055c07f(U32 unitClass);
    void FUN_0055a781(bool);                                        // makes its technologies anew, with their state
    void FUN_0055a912();                                            // its units take their classes' new numbers
    void FUN_0055c631();                                            // sends mUnknown894 on patrol
    void FUN_0055a736();                                            // its technologies are as at the start
    void FUN_0055b8bb(S32 amount);                                  // of each resource
    void FUN_0055b8cf(S32 value);
    // what another is to it; its units and what it sees only change with a map
    void FUN_0055b8e1(EEPlayer *player, U32 isEnemy, RTSMap *map);
    void FUN_0055bbed(bool isSharing, RTSMap *);                        // whether its allies see what it sees
    void FUN_0055bcea(U32 state);                                   // mUnknowna30, and tells the others
    void FUN_0055bc4e();                                            // the terrain shows what it sees
    void FUN_0055c02a(EEComplexUnit *unit);
    void FUN_0055c03c();                                            // unloads mUnknown8d8
    void FUN_0055c0c5();                                            // a tick of the airports
    void FUN_0055c0e0(U32 unitClass, U32 improvement, bool isLess); // improves it now, its units, too
    bool FUN_0055c5bb(U32 unit);                                    // whether a unit was loaded with the scenario: in mUnknown8c8
    void FUN_0055cba4(EEPlayer *player);                            // both have their wonders since now
    void FUN_0055cc03();                                            // counts mUnknownb24 and mUnknownb28
    bool GetIsDoppelganger(EEUnit *unit);                           // whether it sees one of it (our name)
    S32 GetUnknown8e8(U32 index) { return mUnknown8e8[index]; }     // (our name)
    EEComplexUnit *GetWonder(U32 index) { return mUnknown8f8[index]; }  // (our name)
    void FUN_004c00d8(S32 isReceived, S32 resource, U32 amount)     // tribute, paid or received
    {
        mUnknownab8[isReceived][resource - 2] += amount;
        mStatistics.FUN_0055dbcf(isReceived ? kStatisticTributeReceived : kStatisticTributePaid, amount);
    }
    EEPlayer *GetAlly(U32 index) { return mAllies[index]; }         // (our name)
    void AddAlly(EEPlayer *player) { mAllies.push_back(player); }   // (our name)
    bool GetSharesSight() const { return mUnknownb3f; }             // (our name)
    void FUN_0055bb7c(EEUnit *unknown9d8);                          // makes it mUnknown9dc
    U32 GetIsEnemy(U32 player) const { return mIsEnemy[player]; }   // (our name)
    U32 GetUnknowna30() const { return mUnknowna30; }               // our names
    S32 GetResource(U32 resource) const { return mResources[resource]; }
    bool GetUnknownb2c(U32 player) const { return mUnknownb2c[player]; }
    S32 GetPopulationBonus() const { return mUnknownb1c; }          // our names: EEWorld::FUN_0052d3fe
    void SetPopulationBonus(S32 bonus) { mUnknownb1c = bonus; }
    void FUN_0055c618();                                            // selects nothing
    void FUN_00555f79(const U2DPoint<S32> &where);                  // doesn't see the tiles around an attacker any more
    void FUN_0055921b(const U2DPoint<S32> &where);                  // sees them
    void FUN_0055c0a2(U32 unitClass);                               // lets go of a class's media

    Class_0052198c mUnknown468;                                     // 468
    EEPlayerStatistics mStatistics;                                 // 4a8
    UString mUnknown7ac;                                            // 7ac
    std::vector<EEWUnitsOffMapInfo *> mUnknown7bc;                  // 7bc
    std::vector<EETown *> mTowns;                                   // 7cc
    std::vector<EEHerd *> mHerds;                                   // 7dc
    std::vector<EEUnit *> mUnknown7ec;                              // 7ec units to delete
    std::map<U32, U32> mUnknown7fc;                                 // 7fc how many wonders of a kind
    std::map<S32, EETown *> mUnknown808;                            // 808 its towns by their numbers
    std::vector<UString> mUnknown814;                               // 814 what was wrong with the units
    std::vector<EEPlayer *> mUnknown824;                            // 824 who sees what it sees
    std::vector<EEActiveGroup *> mUnknown834;                       // 834 groups, one after its last tick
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
    mutable std::map<U32, EEQueuedImprovement> mQueuedImprovements; // 91c by the unit class
    EEPPlayerEventList mEvents;                                     // 928
    EESavedGroup *mSavedGroups[kSavedGroupCount];                   // 964
    EEComputerPlayer *mComputerPlayer;                              // 9b4 itself, or NULL
    EEHumanPlayer *mHumanPlayer;                                              // 9b8 itself, or NULL
    EESelectedGroup *mSelection;                                    // 9bc the units it has selected, as all machines have it
    EESelectedGroup *mPredictedSelection;                           // 9c0 with its orders that haven't come back yet
    EESelectedGroup *mUnknown9c4;                                   // 9c4
    EEUnitSet *mUnknown9c8;                                         // 9c8 the classes that a wonder heals
    EEAirTrafficControl *mAirTrafficControls[kAirTrafficRoom];                    // 9cc
    EETechTree *mTechTree;                                          // 9d4
    EEUnit *mUnknown9d8;                                            // 9d8 these two as the selections
    EEUnit *mUnknown9dc;                                            // 9dc
    U32 mUnknown9e0;                                                // 9e0 1
    U32 mIsEnemy[kPlayerCount];                                     // 9e4 what each player is to it: 0, a friend
    U32 mUnknowna28;                                                // a28
    U32 mUnknowna2c;                                                // a2c a unit class
    U32 mUnknowna30;                                                // a30
    float mUnknowna34;                                              // a34 1
    float mUnknowna38;                                              // a38 what a tribute costs, a part of it: 0.2 at first
    float mUnknowna3c;                                              // a3c
    float mUnknowna40;                                              // a40
    U32 mUnknowna44[10];                                            // a44
    U32 mUnknowna6c;                                                // a6c
    S32 mUnknowna70[kPlayerCount];                                  // a70 the damage each player did to it
    U32 mUnknownab4;                                                // ab4 how many attack others
    U32 mUnknownab8[2][5];                                           // ab8
    U32 mUnknownae0;                                                // ae0
    U32 mUnknownae4;                                                // ae4
    S32 mUnknownae8;                                                // ae8 1
    U32 mUnknownaec;                                                // aec
#ifdef PORT
    // The Art of Conquest's, by where they are in its class (saved only so far)
    U32 mConquestae8;
    S32 mConquestb50[5];
    S32 mConquestb64[5];
    S32 mConquestb78;
    S32 mTeleporters;                                               // (our name) aoc's b7c: one at a time
    U32 mConquestaec;
    bool mIsInHurry;                                                // what's ordered is made at once: EEMJITManufacturing
    U32 mMostGatherers;                                             // at one mine or herd; not saved
#endif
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
    unsigned char mUnknownb43;                                      // b43
    bool mUnknownb44;                                               // b44
    bool mUnknownb45;                                               // b45
    bool mUnknownb46;                                               // b46
    bool mUnknownb47;                                               // b47
    bool mUnknownb48;                                               // b48
    bool mUnknownb49;                                               // b49

    // names of what is saved, used by none
    static UString DAT_00919d18;
    static UString DAT_00919d00;
    static UString DAT_00919cf0;
    static UString DAT_00919ce0;
    static UString DAT_00919cd0;
    static UString DAT_00919cc0;
    static UString DAT_00919cb0;
    static UString DAT_00919ca0;
    static UString DAT_00919c90;
    static UString DAT_00919c78;
    static UString DAT_00919c68;
    static UString DAT_00919c58;
    static UString DAT_00919c48;
    static UString DAT_00919c38;
    static UString DAT_00919c28;
    static UString DAT_00919c18;
};

ASSERT_SIZE(EEPlayer, 0xb4c);

#endif
