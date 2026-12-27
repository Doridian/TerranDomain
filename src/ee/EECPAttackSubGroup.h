// EECPAttackSubGroup: soldiers of a computer player that go together: those of
// a group that go the same way, on land, at sea or in the air. A state machine
// with a task (EECPAGTask); what it knows of each unit is an
// EECPAttackSubGroupUnit. The names are the RTTI's. Of the classes for land, air
// and sea it is only what others need.
#ifndef EE_EECPATTACKSUBGROUP_H
#define EE_EECPATTACKSUBGROUP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UReferenceCounter.h"
#include "EECPAGTask.h"
#include "EECPILocation.h"
#include "EEAutoPathRequest.h"
#include "EECPASTargetUnit.h"
#include "Passable.h"

#include <deque>
#include <map>
#include <algorithm>
#include <vector>

class EEAIGraphPathGoalModifierBase;
class EECPAttackFormation;
class EECPAttackGroup;
class EECPAttackSubGroupUnit;
class EECPASGLand;
class EECPASGTransport;
class EECPIntelligencePlayerFile;
class EECPPersonnelRequest;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;
class EEUnitGoal;
class FSFile;

// EECPAttackSubGroup::mKind (our names)
enum {
    kSubGroupLand = 0,
    kSubGroupSea = 1,
    kSubGroupAir = 2,
    kSubGroupSeaTransport = 3,
    kSubGroupAirTransport = 4,
    kSubGroupHelicopter = 5,
    kSubGroupSubmarine = 6,
    kSubGroupHurricane = 7,             // each of these alone
    kSubGroupAntiMatterStorm = 8,
    kSubGroupNone = 100                 // for units that go in none
};

// EECPAttackSubGroup::mRole
enum {
    kRoleNone = 0,
    kRoleDefense = 1,
    kRoleAttack = 2
};

// EECPAttackSubGroup::mState (our names; docs/COMPUTERPLAYER.md has what leads
// from one to the next). A type of its own would be another comparison: they are
// numbers without a sign.
const U32 kGroupIdle = 0;                   // no task yet
const U32 kGroupAsks = 1000;                // for its units
const U32 kGroupGathers = 1001;
const U32 kGroupLeaves = 1002;              // is given up
const U32 kGroupSplits = 1006;
const U32 kGroupGoesAgain = 1022;           // to its task's place
const U32 kGroupGoes = 2001;                // to mUnknowncc
const U32 kGroupState2002 = 2002;
const U32 kGroupState2004 = 2004;
const U32 kGroupState2006 = 2006;
const U32 kGroupFights = 3000;
const U32 kGroupRetreats = 3004;
const U32 kGroupState4000 = 4000;
const U32 kGroupState4001 = 4001;
const U32 kGroupState5000 = 5000;
const U32 kGroupState6000 = 6000;
const U32 kGroupState6001 = 6001;
const U32 kGroupGuards = 6002;
const U32 kGroupState6003 = 6003;
const U32 kGroupState6005 = 6005;
const U32 kGroupFollows = 6006;             // its target
const U32 kGroupReturns = 6007;             // to where it gathered
const U32 kGroupPatrols = 6008;             // to another tile of what it guards
const U32 kGroupState8001 = 8001;
const U32 kGroupAttacks = 10000;            // goes to the place that it attacks
const U32 kGroupState10001 = 10001;
const U32 kGroupState10002 = 10002;
const U32 kGroupState10003 = 10003;

const U32 kUnitNoGroupState = 300000;       // EEComplexUnit::mUnknown324 without one

// what can lead from one state to another: EECPAttackSubGroup::FUN_0045e888 (our names)
enum {
    kGroupIfAlways = 0,
    kGroupIfHasUnits = 1000,                // or won't get any
    kGroupIfGathered = 1001,
    kGroupIfTaskGoesOn = 1002,
    kGroupIfHome = 1003,                    // or without units
    kGroupIfHasTargets = 1008,
    kGroupIfAnyUnit = 1013,
    kGroupIfAnyUnitToo = 1015,
    kGroupIfNotThere = 1018,                // not where its task is
    kGroupIfSplit = 1020,                   // it has its group split it
    kGroupIfNoneCame = 1021,                // it has asked for units, and none is there
    kGroupIfRetreats = 1023,
    kGroupIfTarget = 3003,                  // its task is to attack a unit, and there is one
    kGroupIfNever = 3004,
    kGroupIfGuards = 3007,
    kGroupIfReturns = 3009,                 // or without units
    kGroupIfTargetNear = 3010,
    kGroupIfAttackOver = 3011,
    kGroupIfDay = 10000,
    kGroupIfNotSeen = 10001,
    kGroupIfThere = 10004
};

// EECPAGTask::mUnknown28 (our names)
enum {
    kTaskGuard = 1,
    kTaskAttack = 2,                        // a place
    kTaskFor6000 = 3,
    kTaskFor6003 = 4,
    kTaskFor6005 = 5,
    kTaskAttackUnit = 7,
    kTaskReturn = 8,                        // to where it gathered
    kTaskGuardPlace = 10,
    kTaskGuardUnit = 11,
    kTaskKillUnit = 12
};

// (its RTTI's name) numbers about its units: sums, and how many of what
class EECPASGStats {
public:
    EECPASGStats() { FUN_004504c1(); }
    virtual ~EECPASGStats() {}

    void FUN_004504c1();                                        // nothing
    void FUN_004504fd(std::vector<EECPAttackSubGroupUnit *> &units);
    void FUN_00450554(EEComplexUnit *unit);                     // counts one

    float mAttack;                                  // 4
    float mRange;                                   // 8
    float mSpeed;                                   // c
    S32 mWorth;                                     // 10   of their mField_370
    S32 mAttacking;                                 // 14   those with an order to
    S32 mHitPoints;                                 // 18
    S32 mUnknown1c;                                 // 1c   priests
    S32 mUnknown20;                                 // 20   of the class 1
    S32 mUnknown24;                                 // 24   nothing counts these
    S32 mUnknown28;                                 // 28   of the class 216
    S32 mMostHitPoints;                             // 2c
    S32 mCount;                                     // 30
    S32 mUnknown34;                                 // 34
    S32 mUnknown38;                                 // 38
    S32 mUnknown3c;                                 // 3c   with mUnknown61f
    S32 mUnknown40;                                 // 40
    S32 mUnknown44;                                 // 44
};

ASSERT_SIZE(EECPASGStats, 0x48);

// (our name) the same about its targets
struct EECPASTargetStats {
    EECPASTargetStats() { FUN_00459437(); }

    void FUN_00459437()                                         // nothing
    {
        mAttack = 0.0f;
        mBuildings = 0;
        mWonders = 0;
        mUnknownc = 0;
        mUnknown10 = 0;
        mOnWater = 0;
        mHaveCalamity = false;
        mInAir = 0;
        mUnknown1c = 0;
        mUnknown20 = 0;
        mUnknown24 = 0;
        mSubmarines = 0;
    }
    void FUN_00459373(EEComplexUnit *unit, bool);               // counts one

    float mAttack;                                  // 0
    S32 mBuildings;                                 // 4
    S32 mWonders;                                   // 8
    S32 mUnknownc;                                  // c
    S32 mUnknown10;                                 // 10
    S32 mOnWater;                                   // 14
    S32 mInAir;                                     // 18
    S32 mUnknown1c;                                 // 1c   bombers and the like
    S32 mUnknown20;                                 // 20
    S32 mUnknown24;                                 // 24
    S32 mSubmarines;                                // 28
    bool mHaveCalamity;                             // 2c
};

ASSERT_SIZE(EECPASTargetStats, 0x30);

// what a way costs a group, by what's on it (our names)
enum {
    kWayCostCaution = 4,                // its mCaution
    kWayCosts = 15
};

// EECPAttackSubGroup::mSplit (our names)
enum {
    kSplitNot = 0,
    kSplitByUnknown64 = 2,              // those with 0.7 or more
    kSplitHalf = 3,
    kSplitBySpeed = 4,
    kSplitByArea = 7,                   // those on another continent, or in another path area
    kSplitByDistance = 9,
    kSplitNever = 10
};

// (our name) some of its units by the number of a continent or a path area
typedef std::map<U16, std::vector<EECPAttackSubGroupUnit *> *> SubGroupUnitsByArea;

class EECPAttackSubGroup : public UReferenceCounter {
public:
    // (our name) a part of its way: a subsector
    struct WayPart {
        WayPart() : mKind(0) {}

        U2DPoint<S32> mTile;            // its middle
        S32 mKind;
    };

    EECPAttackSubGroup(EECPAttackGroup *group, S32 kind);
    virtual ~EECPAttackSubGroup();
    virtual void FUN_0045973a(EEComplexUnit *unit);                 // it has a unit more
    // asks for its units; for some of a town if there's one
    virtual void FUN_00459980(std::vector<U32> &classes, std::vector<U32> &units, U16 area, S32 town);
    // whether they're where they gather, or have had their time
    virtual bool FUN_00459add();
    virtual bool FUN_00459aad();                                    // whether it has units, or won't get any
    virtual void FUN_00459b93(const EECPAGTask &task);              // it gets a task
    // goes to the nearest town of its or its allies'
    virtual void FUN_00459de3();
    // has one attack, from a tile unless it's 0, 0
    virtual void FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from);
    // a unit has no target any more
    virtual void FUN_0045a012(EECPAttackSubGroupUnit *unit);
    virtual void FUN_0045a01e(bool isOver);                         // its enemy is no more
    virtual U2DPoint<S32> FUN_0045a065(bool);                       // the middle of its units
    // another tile of the area that it guards; always false
    virtual bool FUN_0045a11d();
    virtual void FUN_0045a1b0();                                    // it's given up
    virtual void FUN_0045a2a7();                                    // gives up its search for a way
    virtual void FUN_0045a238();                                    // forgets its targets
    virtual float FUN_0045a2da();                                   // how much the anti-aircraft matters to it
    // where it is
    virtual bool FUN_0045a524(U2DPoint<S32> &tile, bool withLocked, bool isNow);
    // how many of its units are hurt and attacked: 1 for all
    virtual float FUN_0045abc1(EECPAttackSubGroup *other);
    virtual void FUN_0044e7cb(EECPILocation &place);                // where it is, to plan from
    virtual void FUN_0045ac36();                                    // whether one of it hits an area: mUnknown1e0
    virtual void FUN_0045ad2f();                                    // where all of its units can go: mPassable
    // what a way costs it
    virtual void FUN_0045b045(const U2DPoint<S32> &from, const U2DPoint<S32> &to, float *costs);
    virtual float FUN_0045b064();                                   // the same as 0045a2da for towers
    // gives some to another
    virtual bool FUN_0045b231(EECPAttackSubGroup *other, std::vector<EEComplexUnit *> &units);
    virtual S32 FUN_0045b1f7();                                     // how many of its units can be sent
    virtual S32 FUN_0045b1c9();                                     // how many targets it has
    virtual void FUN_0045b4fb();                                    // its units are free
    // how far another one is
    virtual float FUN_0045b752(EECPAttackSubGroup *other);
    // the same squared
    virtual float FUN_0045b7bc(EECPAttackSubGroup *other);
    // its units by the continents they're on
    virtual S32 FUN_0045b826(SubGroupUnitsByArea &units, bool onlyOutside);
    // by path areas
    virtual S32 FUN_0045b9bd(SubGroupUnitsByArea &units, bool onlyOutside);
    virtual void FUN_0045bb4c(bool isStateToo);                     // has its group split it
    // goes to its task's place unless it's within ten tiles
    virtual bool FUN_0045bbb7(bool isAlways);
    // starts to look for a way
    virtual EEAutoPathRequest *FUN_0045bc05(const U2DPoint<S32> &from, const U2DPoint<S32> &to, S32 limit, EEAIGraphPathGoalModifierBase *modifier);
    // the tile where it gathers
    virtual U2DPoint<S32> FUN_0045b1dc(EECPAttackSubGroup *other);
    virtual bool FUN_0045bc50(EEComplexUnit *unit);                 // whether a unit is one of it
    virtual void FUN_0045be53(U32 time);                            // looks for targets
    // those that are to leave it
    virtual void FUN_0045bfc9(std::vector<EEComplexUnit *> &units);
    virtual bool FUN_0045c48b();                                    // whether its enemy sees none of it
    virtual bool Slot9C();
    // the middle of some units
    virtual void FUN_0045c4fe(U2DPoint<S32> &tile, std::vector<EECPAttackSubGroupUnit *> &units);
    virtual S32 FUN_0045c92f();                                     // the sum of its units' mField_1ac
    virtual float SlotA8();                                         // how likely it gets a choke point to guard
    virtual float SlotAC();
    virtual float SlotB0();                                         // how likely it guards on any continent
    virtual float SlotB4();                                         // how likely it is given to a town
    virtual U16 FUN_0045c5f0();                                     // the continent that most of it is on
    virtual bool SlotBC();
    // whether all of its units have come to a stop
    virtual bool FUN_0045c762();
    virtual bool FUN_0045c815();                                    // whether it has no targets
    // whether it can go there
    virtual bool FUN_0045c8ba(const EECPILocation &place);
    // whether it is there
    virtual bool FUN_0045c821(const EECPILocation &place);
    // whether one is of the quarter that is nearest to breaking
    virtual bool FUN_0045c8c8(EEComplexUnit *unit);
    virtual U2DPoint<S32> FUN_0045c904();                           // where it is now
    virtual float FUN_0045c967();                                   // 1
    virtual bool FUN_0045c9ce();                                    // whether its task isn't at an end
    // a part of its units by speed
    virtual void FUN_0045ca47(std::vector<EECPAttackSubGroupUnit *> &units, bool areFastest, float part);
    // gives a unit an order; if not the goal is the caller's still
    virtual bool FUN_0045cbea(EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state);
    virtual void FUN_0045cc43(U32 state);                           // its units are in a state of its
    virtual void FUN_0045e6d1(U32 state, U32 time);                 // another state
    virtual bool FUN_0045eb9b(const EECPAGTask &task);              // whether it can do a task
    // what it has for the unit that another heals or attacks
    virtual EECPAttackSubGroupUnit *FUN_0045cf87(EEComplexUnit *unit);
    // loads it
    virtual S32 FUN_0045cfea(U32 major, U32 minor, FSFile &file);
    // sends it somewhere
    virtual void FUN_0045d53b(const EECPILocation &place);
    // sends one of it
    virtual void FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced);
    virtual void FUN_0045d624();
    virtual void FUN_0045eba5();                                    // lets go of its units
    // some units leave it
    virtual void FUN_0045d927(std::vector<EEComplexUnit *> &units);
    virtual S32 FUN_0045da13(U32 major, U32 minor);                 // after loading everything
    // saves it
    virtual S32 FUN_0045dc5c(U32 major, U32 minor, FSFile &file);
    virtual void Slot118(EEComplexUnit *unit);
    virtual void FUN_0045df96();                                    // goes back to where it gathered
    virtual bool FUN_0045e617();                                    // whether it isn't yet where its task is
    virtual bool FUN_0045e325();                                    // whether it retreats
    // a unit became another
    virtual bool FUN_0045edac(EEComplexUnit *old, EEComplexUnit *unit);
    virtual bool FUN_0045e888(U32 condition, U32 time);             // whether one of its states' conditions is so
    virtual bool FUN_0045ef36(EEComplexUnit *unit);                 // a unit is gone
    virtual bool FUN_0045f1a3(U32 time);                            // whether its task goes on
    virtual void Slot138(EEComplexUnit *unit);
    virtual void FUN_00459c62(U32 time);                            // goes to its task's place unless it's there
    virtual void Slot140();
    virtual bool FUN_0045ad9b();                                    // gathers where it is
    virtual float FUN_0045af8c();                                   // chooses how careful it is
    // its units are others: puts them in order and counts them
    virtual void FUN_0045aa2f();
    virtual void FUN_0045bcea(EECPILocation &place);                // goes to a place in its formation
    virtual bool FUN_0045bd56();                                    // takes the units that it asked for
    // adds the targets that are in an area
    virtual void Slot158(const U2DRectangle<S32> &area, U32 time) = 0;
    virtual void FUN_0045e672(U32 time);                            // goes to guard
    virtual void FUN_0045cc81();                                    // has its group give it up
    // counts for each target how many others are next to it
    virtual void FUN_0045eae7();
    virtual void FUN_0045eb89(U32 time);                            // its update
    virtual bool FUN_0045ccc3();                                    // has its group split it, or doesn't
    virtual void FUN_0045d347();                                    // goes to mUnknowncc
    // drops the targets that none of its units can attack
    virtual bool FUN_0045d45c();
    virtual void Slot178(U32 first, U32 second) = 0;
    virtual void FUN_0045d663();                                    // its search has found a way
    virtual void FUN_0045d7bb();                                    // counts everything anew
    virtual void Slot184();
    virtual bool FUN_0045d814(U32 unit);                            // a unit leaves it, by its id
    virtual void FUN_0045dc1c(U32 time);                            // goes to its task's place again
    virtual void FUN_0045ec4e(U32 time);                            // goes to where its target is
    virtual void FUN_0045e0ff(std::vector<WayPart> &way);            // this is its way
    virtual void Slot198();
    virtual void FUN_0045e148();                                    // where it can be: mUnknown20
    virtual bool Slot1A0(U32 time);
    virtual bool FUN_0045e25a(U32 time);                            // whether it can attack its task's place
    virtual bool FUN_0045e4f9(U32 time);                            // whether it can guard
    virtual bool Slot1AC(U32 time);
    virtual bool FUN_0045e59c(U32 time);                            // whether it can go to its target
    virtual bool Slot1B4(U32 time);
    virtual bool FUN_0045edf6(U32 time);                            // takes the state that its task is for
    virtual void FUN_0045f154(U32 time);                            // the update of its units
    virtual void FUN_0045ef78(U32 time);                            // drops the targets that are none any more
    virtual bool FUN_0045f234(U32 time);                            // whether an attack on a place goes on
    virtual bool Slot1C8(U32 time);
    virtual bool FUN_0045f4f5(U32 time);                            // a guard's task
    virtual bool Slot1D0(U32 time);
    virtual bool FUN_0045f6f5(U32 time);                            // one with a target
    virtual void FUN_0045f70e(U32 time);                            // when it's to go on: mUnknown1b0

    // whether mUnknown20 has it (our name)
    bool HasUse(S32 use) const { return std::find(mUnknown20.begin(), mUnknown20.end(), use) != mUnknown20.end(); }
    U32 FUN_00409870() const { return mUnits.size(); }
    EEComplexUnit *FUN_00409883(U32 index);                         // one of its units, NULL if there's none
    S32 FUN_0045bc8c(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups);   // adds itself if it has it
    EECPAttackSubGroupUnit *FUN_0045c44b(EEComplexUnit *unit);      // what it has for a unit, or NULL
    void FUN_0045c702(std::vector<EEComplexUnit *> &units);         // adds its units that can leave it

    void FUN_00459a68();                                            // counts its targets
    bool FUN_0044e57e() const;          // whether it has no way from its search: true without a search, too
    EECPAttackSubGroupUnit *FUN_004098ac(U32 index) const { return index < mUnits.size() ? mUnits[index] : NULL; }
    EEPlayer *FUN_004447b7() const                                  // whom it attacks
    {
        return (EEPlayer *)EEWorld::DAT_00918300.mPlayers[mTask.GetPlayerNumber()];
    }
    EECPIntelligencePlayerFile *FUN_0044e55f() const;               // what its player knows of him

    // (our names)
    S32 GetKind() const { return mKind; }
    S32 GetUnitCount() const { return mUnits.size(); }
    S32 GetNumber() const { return mNumber; }
    EECPAttackSubGroupUnit *&GetUnit(U32 index) { return mUnits[index]; }
    EECPASTargetUnit *&GetTarget(U32 index) { return mTargets[index]; }
    EECPASTargetUnit *&GetLesserTarget(U32 index) { return mLesserTargets[index]; }
    float GetCaution() const { return mCaution; }
    void SetCaution(float caution) { mCaution = caution; }

    std::map<U32, EEUnit *> mUnknown8;              // 8    nothing uses these two
    std::map<U32, EEUnit *> mUnknown14;             // 14
    std::vector<S32> mUnknown20;                    // 20   whether all of them can be on some kinds of tiles: 4, 3
    std::vector<EECPASTargetUnit *> mTargets;       // 30   (our names)
    std::vector<EECPASTargetUnit *> mLesserTargets; // 40
    std::vector<EECPAttackSubGroupUnit *> mUnits;   // 50
    std::deque<WayPart> mWay;                       // 60   (our name)
    U2DRectangle<S32> mBounds;                      // 74   where its units are (our name)
    EECPASGStats mStats;                            // 84
    EECPILocation mUnknowncc;                       // cc   where it goes now
    EECPILocation mUnknowne4;                       // e4   where it gathers
    EECPAGTask mTask;                               // fc   (our name)
    EECPASTargetStats mTargetStats;                 // 130
    Passable_0061e60c mPassable;                    // 160  what all its units can enter (our name)
    U2DPoint<S32> mUnknown178;                      // 178  where it was
    EEComputerPlayer *mPlayer;                      // 180
    EECPAttackFormation *mFormation;                // 184
    EECPPersonnelRequest *mUnknown188;              // 188  the units it asked for
    EECPAttackGroup *mGroup;                        // 18c
    EEComputerPlayer *mUnknown190;                  // 190  the same as mPlayer
    EEAutoPathRequest *mSearch;                     // 194  for a way (our name)
    S32 mReach;                                     // 198  how far around it looks for targets (our name)
    float mCaution;                              // 19c  how careful it is: 0.1 to 1 (our name)
    S32 mNumber;                                    // 1a0  its own (our name)
    // times (our names)
    U32 mNextTargets;                               // 1a4
    U32 mNextUpdate;                                // 1a8
    U32 mUnknown1ac;                                // 1ac
    U32 mUnknown1b0;                                // 1b0  3 to 22 s after 0045f70e
    U32 mNextFollow;                                // 1b4  it goes after its target again
    U32 mNextGo;                                    // 1b8  it goes to its task's place again
    U32 mNextGuard;                                 // 1bc  it thinks of another place to guard
    U32 mNextPlace;                                 // 1c0  it finds out where it is
    U32 mGatherUntil;                               // 1c4
    S32 mSplitCount;                                // 1c8  (our name)
    S32 mSplit;                                     // 1cc  how it's to be split: kSplit... (our name)
    U32 mState;                                     // 1d0
    S32 mKind;                                      // 1d4  kSubGroupLand and so on
    S32 mRole;                                      // 1d8  kRoleAttack and so on (our name)
    bool mUnknown1dc;                               // 1dc
    bool mUnknown1dd;                               // 1dd
    bool mUnknown1de;                               // 1de
    bool mUnknown1df;                               // 1df  its enemy is no more
    bool mUnknown1e0;                               // 1e0  one of it hits an area
    bool mUnknown1e1;                               // 1e1  it has none, or one that can attack aircraft
};

ASSERT_SIZE(EECPAttackSubGroup, 0x1e4);

// These are the names of their RTTI.

// Those that go over land.
class EECPASGLand : public EECPAttackSubGroup {
public:
    EECPASGLand(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGLand();
    virtual void Slot158(const U2DRectangle<S32> &area, U32 time);
    virtual void Slot178(U32 first, U32 second);
    virtual void Slot1DC();
    virtual void Slot1E0();
    virtual void Slot1E4();
    virtual void Slot1E8();
    virtual void Slot1EC();
    virtual void Slot1F0();
    virtual void Slot1F4(S32 &air, S32 &sea, S32 &onlyAir);    // the room it needs in transports
    virtual void Slot1F8();
    virtual void Slot1FC();
    virtual void Slot200();
    virtual void Slot204();
    virtual void Slot208();
    virtual void Slot20C();
    virtual void Slot210();
    virtual void Slot214();
    virtual void Slot218();
    virtual void Slot21C();
    virtual void Slot220();
    virtual void Slot224();
    virtual void Slot228();
    virtual void Slot22C();
    virtual void Slot230();
    virtual void Slot234();
    virtual void Slot238();
    virtual void Slot23C();
    virtual void Slot240();
    virtual void Slot244();
    virtual void Slot248();


    unsigned char mUnknown1e4[0x14];                // 1e4
    U2DPoint<S32> mUnknown1f8;                      // 1f8  the tile of a location
    unsigned char mUnknown200[0x10];                // 200
    U2DPoint<S32> mWhere;                           // 210  the tile of another (our name)
    unsigned char mUnknown218[0xc];                 // 218
    U2DPoint<S32> mEmbark;                          // 224  where it goes aboard, and ashore (our names)
    U2DPoint<S32> mLand;                            // 22c
    unsigned char mUnknown234[8];                   // 234
    EECPASGTransport *mTransport;                   // 23c  the group that takes it across, or NULL (our name)
    S32 mUnknown240;                                // 240
    unsigned char mUnknown244[4];                   // 244
    bool mUnknown248;                               // 248  it gets no transport by air
};

ASSERT_SIZE(EECPASGLand, 0x24c);

// Helicopters.
class EECPASGHelicopter : public EECPASGLand {
public:
    EECPASGHelicopter(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGHelicopter();
};

// Aircraft.
class EECPASGAir : public EECPAttackSubGroup {
public:
    EECPASGAir(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGAir();
    virtual void Slot158(const U2DRectangle<S32> &area, U32 time);
    virtual void Slot178(U32 first, U32 second);
    virtual void Slot1DC();
    virtual void Slot1E0();
    virtual void Slot1E4();
    // those it can fly to
    virtual void Slot1E8(const std::vector<EECPILocation> &places, std::vector<EECPILocation> &targets);
    virtual void Slot1EC();
    virtual void Slot1F0();
    virtual void Slot1F4();

};

ASSERT_SIZE(EECPASGAir, 0x1e4);

// Ships.
class EECPASGSea : public EECPAttackSubGroup {
public:
    EECPASGSea(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSea();
    virtual void Slot158(const U2DRectangle<S32> &area, U32 time);
    virtual void Slot178(U32 first, U32 second);
    virtual void Slot1DC();
    virtual void Slot1E0();
};

ASSERT_SIZE(EECPASGSea, 0x1e4);

// Submarines.
class EECPASGSubmarine : public EECPASGSea {
public:
    EECPASGSubmarine(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSubmarine();
    virtual void Slot1E4();

    U32 mUnknown1e4;                                // 1e4
};

ASSERT_SIZE(EECPASGSubmarine, 0x1e8);

// What those that take others across have in common.
class EECPASGTransport {
public:
    EECPASGTransport();
    virtual ~EECPASGTransport();
    virtual void TransportSlot4();
    virtual void TransportSlot8();
    virtual void TransportSlotC();
    virtual void TransportSlot10();
    virtual void TransportSlot14();
    virtual void TransportSlot18();
    virtual void TransportSlot1C();
    virtual void TransportSlot20(EECPASGLand *group);       // whom it takes
    virtual void TransportSlot24();

    unsigned char mUnknown4[0xc];                   // 4
};

ASSERT_SIZE(EECPASGTransport, 0x10);

class EECPASGAirTransport : public EECPASGAir, public EECPASGTransport {
public:
    EECPASGAirTransport(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGAirTransport();
    virtual void Slot1F8();
};

ASSERT_SIZE(EECPASGAirTransport, 0x1f4);

class EECPASGSeaTransport : public EECPASGSea, public EECPASGTransport {
public:
    EECPASGSeaTransport(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSeaTransport();
    virtual void Slot1E4();
};

ASSERT_SIZE(EECPASGSeaTransport, 0x1f4);

#endif
