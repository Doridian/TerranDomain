// EEActiveGroup: the units that one order was given to, as long as they are at
// it. A unit has at most one (EEComplexUnit::mActiveGroup).
// "Units\EEActiveGroup.cpp" (the directory is from the files around it).
#ifndef EE_EEACTIVEGROUP_H
#define EE_EEACTIVEGROUP_H

#include "EEUnitClassUpgrade.h"
#include "../lle/GE3DPoint.h"
#include "EEComplexUnit.h"
#include "EEGroup.h"
#include "EEUnitClassUpgrade.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "EEUnitGoal.h"

class EESelectedGroup;

// Sorts units by their speed, the slowest first.
class EEAGIncreasingVelocityUnitSorter {
public:
    EEAGIncreasingVelocityUnitSorter() {}
    virtual ~EEAGIncreasingVelocityUnitSorter() {}

    bool operator()(EEComplexUnit *const &left, EEComplexUnit *const &right) const { return FUN_005db33d(left, right); }
    bool FUN_005db33d(EEComplexUnit *const &left, EEComplexUnit *const &right) const;
};

// Which units of a selection FUN_005dd18b takes. Those that share a kind can go
// the same way.
enum EEActiveGroupKind {
    kActiveAll,
    kActiveInAir,
    kActiveOnLand,                      // and those with Slot54
    kActiveOnWater,
    kActiveSubmerged,
#ifdef PORT
    kActiveInSpace                      // in The Art of Conquest
#else
    kActiveKindCount
#endif
};
#ifdef PORT
#define kActiveKindCount (IsConquest() ? kActiveInSpace + 1 : kActiveInSpace)
#endif

// An average of its units, the highest and the lowest.
struct EEActiveGroupValue {
    float mAverage;                     // but not more than mUnknownb0 times the lowest
    float mHighest;
    float mLowest;
};

class EEActiveGroup : public EEGroup {
public:
    EEActiveGroup(EEPlayer *player);
    virtual ~EEActiveGroup();
    virtual void FUN_005f62fd(EEComplexUnit *unit);
    virtual void FUN_005f6dfc();
    virtual void FUN_005f6e9e(EEComplexUnit *unit);
    virtual void FUN_005f912f();
    virtual bool FUN_005db4b8(std::vector<EEComplexUnit *> &units);     // asks for their ways to the goal
    virtual bool FUN_005db4ae() { return FUN_005db4b8(mUnits); }
    virtual void FUN_005db455(EEComplexUnit *unit, bool isLeaving);     // adds one, which leaves its group first
    virtual void FUN_005dce49();                                        // computes the numbers at 70

    void FUN_005dd18b(EESelectedGroup *source, S32 order, EEActiveGroupKind kind);  // takes over a selection's units
    void FUN_005dd27c();                                                // empties their queues of what to build
    void FUN_005dd2aa();                                                // it's done
    bool FUN_005dd2d8(EEComplexUnit *unit, EEActiveGroupKind kind);     // whether a unit is of a kind
    void FUN_005dd436(EEUnitGoal *goal, bool unknownb5);
    void FUN_004c00c2()                                                 // deletes the goal
    {
        delete mGoal;
        mGoal = NULL;
    }
    void FUN_005dfd39(EEAGIncreasingVelocityUnitSorter sorter);
    EEComplexUnit *GetRandomUnit() const                            // NULL if there's none
    {
        return FUN_0055d82a() > 0 ? FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, FUN_0055d82a() - 1)) : NULL;
    }
    void FUN_005dd463();                                                // gives the goal to its units
    void FUN_005db641();                                                // the same for one that is a place

    bool GetUnknownb5() const { return mUnknownb5; }

    // what they all go by, or the unit's own
    KEPT FUN_005dd355(EEComplexUnit *unit);                            // speed
    KEPT FUN_005dd373(EEComplexUnit *unit);                            // acceleration
    KEPT FUN_005dd391(EEComplexUnit *unit);                            // angular velocity
    KEPT FUN_005dd3b2(EEComplexUnit *unit);                            // angular acceleration
    KEPT FUN_005dd3d3(EEComplexUnit *unit);                            // 1 / speed
    KEPT FUN_005dd3f4(EEComplexUnit *unit);                            // 1 / acceleration
    KEPT FUN_005dd415(EEComplexUnit *unit);                            // 1 / angular acceleration

    // each takes out the units that can't do something
    void FUN_005de44a();                                                // and the citizens
    void FUN_005de49c();                                                // who can't attack
    void FUN_005de545(EEComplexUnit *target, S32 x, S32 y);             // who can't attack it: they go there
    void FUN_005de7cb();                                                // without mField_3af
    void FUN_005de807();                                                // who isn't a citizen
    void FUN_005de859(EEComplexUnit *unit);                             // the same: the others go to it
    void FUN_005deb70(S32 x, S32 y);                                    // the same: the others go there
    void FUN_005dee09();                                                // who can't move
    void FUN_005dee6a(S32 x, S32 y);                                    // no transport: they go there

    bool FUN_005df185(const GE3DPoint &location);                       // whether a unit has its place there
    bool FUN_005df23d(const GE3DPoint &location);                       // the same, in that region of the map
    void FUN_005df33d(EEComplexUnit *unit, const GE3DPoint &location);  // its place

    std::map<U32, GE3DPoint> mLocations;                        // 3c  where each unit goes, by its id
    std::vector<GE3DPoint> mUnknown48;                          // 48
    std::vector<GE3DPoint> mUnknown58;                          // 58
    EEUnitGoal *mGoal;                                          // 68
    U32 mUnknown6c;                                             // 6c  5000; what the message that gave the order sets
    EEActiveGroupValue mSpeed;                                  // 70
    EEActiveGroupValue mAcceleration;                           // 7c
    EEActiveGroupValue mMaxAngularVelocity;                     // 88
    EEActiveGroupValue mAngularAcceleration;                    // 94
    float mPerSpeed;                                            // a0  1 / mSpeed.mAverage, or 0
    float mPerAcceleration;                                     // a4
    float mPerMaxAngularVelocity;                               // a8
    float mPerAngularAcceleration;                              // ac
    float mUnknownb0;                                           // b0  field_0 of dbworld's row 49
    bool mUnknownb4;                                            // b4  it's done
    bool mUnknownb5;                                            // b5
    bool mUnknownb6;                                            // b6  the units go by the group's speed
};

ASSERT_SIZE(EEActiveGroup, 0xb8);

// EEGraphicEffects, their numbers: what shows an order at its place
enum {
    kEffectMove = 184,
    kEffectAttack,
    kEffectPatrol,
    kEffectUnload
};

// shows an order's effect for a group, on the ground or at the unit it's about
void FUN_004b12a2(EEGroup *group, EEUnit *target, U32 player, U32 effect, U32 queue);

inline void EEComplexUnit::FUN_005e15a6(EEActiveGroup *group)
{
    if (mActiveGroup != group) {
        if (mActiveGroup != NULL)
            mActiveGroup->Dereference();
        mActiveGroup = group;
        mActiveGroup->Reference();
    }
}

inline void EEComplexUnit::ClearActiveGroup()
{
    if (mActiveGroup != NULL)
        mActiveGroup->Dereference();
    mActiveGroup = NULL;
}

inline KEPT EEComplexUnit::FUN_0046123f()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd355(this);
    return mUpgrade->GetSpeed();
}

inline KEPT EEComplexUnit::FUN_0054a4ca()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd373(this);
    return mUpgrade->GetAcceleration();
}

inline KEPT EEComplexUnit::FUN_0054a4e7()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd391(this);
    return mUpgrade->GetMaxAngularVelocity();
}

inline KEPT EEComplexUnit::FUN_0054a504()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd3b2(this);
    return mUpgrade->GetAngularAcceleration();
}

inline KEPT EEComplexUnit::FUN_0054a521()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd3f4(this);
    return mUpgrade->GetPerAcceleration();
}

inline KEPT EEComplexUnit::FUN_0054a53e()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd415(this);
    return mUpgrade->GetPerAngularAcceleration();
}

inline KEPT EEComplexUnit::FUN_00626391()
{
    if (mActiveGroup != NULL)
        return mActiveGroup->FUN_005dd3d3(this);
    return mUpgrade->GetPerSpeed();
}

inline void EEComplexUnit::FUN_0054a55b(float velocity)
{
    SetVelocity(velocity);
    mUnknown21c = velocity > mUpgrade->GetUnknownbc() ? velocity : mUpgrade->GetUnknownbc();
}

#endif
