// EECPAttackSubGroupUnit: what a computer player's group knows of a unit of
// it, a state machine that gives it its orders, and what each kind of unit has
// of its own. The classes' names are the RTTI's.
#ifndef EE_EECPATTACKSUBGROUPUNIT_H
#define EE_EECPATTACKSUBGROUPUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "EECPILocation.h"
#include "EEComplexUnit.h"
#include <map>

class EECPAttackSubGroup;
class EECPASTargetUnit;
class EEComplexUnit;
class EEUnitClass;
class FSFile;

// what a unit of a group likes to attack
class EECPAttackSubGroupUnitPrejudice {
public:
    EECPAttackSubGroupUnitPrejudice() : mUnknown4(0), mUnknown8(0), mUnknownc(0) {}
    EECPAttackSubGroupUnitPrejudice(const EECPAttackSubGroupUnitPrejudice &other)
    {
        mUnknown4 = other.mUnknown4;
        mUnknown8 = other.mUnknown8;
        mUnknownc = other.mUnknownc;
    }
    virtual ~EECPAttackSubGroupUnitPrejudice() {}
    bool FUN_00461518(EEUnitClass *unitClass) const;    // whether it likes a class


    S32 mUnknown4;                                  // 4    a unit's class
    S32 mUnknown8;                                  // 8    or those with a mField_224
    S32 mUnknownc;                                  // c    or a family
};

ASSERT_SIZE(EECPAttackSubGroupUnitPrejudice, 0x10);


// (our name) what's in a map that nothing uses: only its size is known
struct Unused_004644c9 {
    S32 mUnknown0;
    S32 mUnknown4;
    S32 mUnknown8;
};

class EECPAttackSubGroupUnit : public UReferenceCounter {
public:
    EECPAttackSubGroupUnit(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPAttackSubGroupUnit(EECPAttackSubGroup *group);
    virtual ~EECPAttackSubGroupUnit();
    virtual void FUN_00461827();                                    // attacks what it attacks already
    virtual KEPT FUN_00461854(EECPASTargetUnit *target);           // how good a target is, 0 for none
    virtual EEComplexUnit *FUN_00461ec5(bool isAny);                // the best in reach of a calamity of its
    // the best target, and where to attack it from
    virtual EECPASTargetUnit *FUN_004620df(bool isAny, U2DPoint<S32> &from);
    virtual bool FUN_0046286f();                                    // takes the best one: whether it has a target
    virtual S32 Slot18() { return 0; }
    virtual void FUN_00462981();                                    // gets away, or goes on
    virtual void FUN_00463340();                                    // chooses what it's like
    virtual S32 FUN_00463173(EECPASTargetUnit *target);             // what's in favour of a target
    virtual void FUN_00463688(S32 state, U32 time);                 // another state
    virtual bool FUN_00463b0d(EECPASTargetUnit *target);            // whether it can attack one
    virtual bool FUN_00463b77();                                    // whether it's hurt and one of the targets attacks it
    virtual bool FUN_00463d1f(EECPASTargetUnit *target);
    // loads it
    virtual S32 FUN_00463d6d(U32 major, U32 minor, FSFile &file);
    // goes to where a unit is, or where it's going
    virtual void FUN_00463eac(EEComplexUnit *unit, bool isPeaceful, bool isAhead);
    virtual S32 FUN_00463fae(U32 major, U32 minor);                 // after loading everything
    // saves it
    virtual S32 FUN_00464088(U32 major, U32 minor, FSFile &file);
    virtual void Slot48() {}
    virtual bool FUN_00464207();                                    // whether its target is dead, or can't be seen
    virtual bool FUN_0046428a(S32 condition, U32 time);             // whether one of its states' conditions is so
    virtual bool FUN_0046438b(float distance);                      // whether the one it follows is farther away
    virtual bool FUN_0046441c();                                    // whether its target is still one, and it goes for it
    virtual KEPT FUN_00461ebc(EECPASTargetUnit *target);           // 1
    virtual KEPT FUN_00461768(EECPASTargetUnit *target);
    virtual KEPT FUN_004617c3(EECPASTargetUnit *target);           // how hurt it is
    virtual KEPT FUN_004617ec(EECPASTargetUnit *target);           // what it's worth
    virtual void FUN_004637de(U32 time);                            // its update
    virtual bool FUN_00463beb();                                    // whether an enemy's calamity can reach it
    virtual bool Slot74() { return false; }
    virtual void FUN_00464417();

    EEComplexUnit *GetUnit() const { return mUnit; }        // (our name)
    EECPAttackSubGroup *GetGroup() const { return mGroup; }         // (our name)
    EEComplexUnit *FUN_0040986c() const;                    // the same, not inline
    KEPT GetUnknown64() const { return mUnknown64; }
    KEPT FUN_00464f8a(EECPASTargetUnit *target);   // how likely it is to hit it
    void FUN_00464072();                            // lets go of its group
    // whether it can't be sent anywhere
    bool FUN_004447a1() const;
    void FUN_00406d8f();                            // it has no target any more
    void SetTarget(EEComplexUnit *target)           // (our name)
    {
        FUN_00406d8f();
        mTarget = target;
        mTarget->Reference();
    }
    void FUN_0046136f(EEComplexUnit *unit)          // its unit is another one now
    {
        if (mUnit != NULL)
            mUnit->FUN_004fcad3();
        mUnit = unit;
        mUnit->Reference();
    }

    std::map<U32, Unused_004644c9> mUnknown8;       // 8    nothing uses it
    std::vector<EECPAttackSubGroupUnitPrejudice> mUnknown14;    // 14   what it likes to attack
    EECPILocation mUnknown24;                       // 24
    U2DPoint<S32> mUnknown3c;                       // 3c
    EEComplexUnit *mUnit;                           // 44   (our names)
    EEComplexUnit *mTarget;                         // 48
    EECPAttackSubGroup *mGroup;                     // 4c
    EECPAttackSubGroupUnit *mUnknown50;             // 50   another one that it goes to
    S32 mKind;                                      // 54   kSubGroupUnitAny and so on
    S32 mState;                                     // 58   (our name)
    S32 mUnknown5c;                                 // 5c   how its last look for a target went: 2, there's one; 1, none
    float mUnknown60;                               // 60   what it's like, 0 to 1 each
    float mUnknown64;                               // 64   those of 0.7 and more may be split off
    float mUnknown68;                               // 68
    float mUnknown6c;                               // 6c
    U32 mNextUpdate;                                // 70   (our name)
    S32 mUnknown74;                                 // 74   -1 or 1
    U32 mUnknown78;                                 // 78   a time
    U32 mUnknown7c;                                 // 7c   how important it is
    bool mUnknown80;                                // 80   it's of the quarter that's nearest to breaking
    bool mUnknown81;                                // 81
    bool mUnknown82;                                // 82   its enemy is no more
};

ASSERT_SIZE(EECPAttackSubGroupUnit, 0x84);

// (our name) one of these with nothing of its own but its functions
#define UNIT_OF_SUBGROUP(name, base) \
class name : public base { \
public: \
    name(EEComplexUnit *unit, EECPAttackSubGroup *group); \
    name(EECPAttackSubGroup *group); \
    virtual ~name(); \
}

class EECPASGUAirBomber : public EECPAttackSubGroupUnit {
public:
    EECPASGUAirBomber(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUAirBomber(EECPAttackSubGroup *group);
    virtual ~EECPASGUAirBomber();
    virtual bool FUN_0046286f();
    virtual void FUN_00462981();
    virtual bool FUN_00463d1f(EECPASTargetUnit *target);
    virtual bool FUN_0046441c();
    virtual void FUN_004637de(U32 time);
};

class EECPASGUAircraftCarrier : public EECPAttackSubGroupUnit {
public:
    EECPASGUAircraftCarrier(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUAircraftCarrier(EECPAttackSubGroup *group);
    virtual ~EECPASGUAircraftCarrier();
    virtual bool FUN_0046286f();
};

class EECPASGUAirFighter : public EECPAttackSubGroupUnit {
public:
    EECPASGUAirFighter(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUAirFighter(EECPAttackSubGroup *group);
    virtual ~EECPASGUAirFighter();
    virtual void FUN_00462981();
    virtual bool FUN_00463d1f(EECPASTargetUnit *target);
    virtual bool FUN_0046441c();
    virtual void FUN_004637de(U32 time);
};

UNIT_OF_SUBGROUP(EECPASGUHelicopter, EECPAttackSubGroupUnit);

class EECPASGUTransport : public EECPAttackSubGroupUnit {
public:
    EECPASGUTransport(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUTransport(EECPAttackSubGroup *group);
    virtual ~EECPASGUTransport();
    virtual bool FUN_0046286f();
    virtual void FUN_00463688(S32 state, U32 time);
    virtual bool FUN_00463b0d(EECPASTargetUnit *target);
    virtual bool FUN_00463b77();
    virtual bool FUN_0046428a(S32 condition, U32 time);
    virtual void FUN_004637de(U32 time);
};

class EECPASGUSea : public EECPAttackSubGroupUnit {
public:
    EECPASGUSea(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUSea(EECPAttackSubGroup *group);
    virtual ~EECPASGUSea();
    virtual void FUN_004637de(U32 time);
};

class EECPASGUPriest : public EECPAttackSubGroupUnit {
public:
    EECPASGUPriest(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUPriest(EECPAttackSubGroup *group);
    virtual ~EECPASGUPriest();
    virtual EECPASTargetUnit *FUN_004620df(bool isAny, U2DPoint<S32> &from);
    virtual bool FUN_0046286f();
    virtual bool FUN_00463b0d(EECPASTargetUnit *target);
    virtual KEPT FUN_004617c3(EECPASTargetUnit *target);
};

class EECPASGUMechPriest : public EECPASGUPriest {
public:
    EECPASGUMechPriest(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUMechPriest(EECPAttackSubGroup *group);
    virtual ~EECPASGUMechPriest();
    virtual void FUN_004637de(U32 time);
};

class EECPASGUProphetCalamityAnalyzerBase;
class EEUGCastCalamity;

// Prophets: what they can cast is judged by an analyzer each.
class EECPASGUProphet : public EECPAttackSubGroupUnit {
public:
    EECPASGUProphet(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUProphet(EECPAttackSubGroup *group);
    virtual ~EECPASGUProphet();
    virtual bool FUN_0046286f();                    // casts the best calamity: whether it does
    virtual void FUN_00462981();
    virtual void FUN_00463688(S32 state, U32 time);
    virtual bool FUN_00463b0d(EECPASTargetUnit *target);
    virtual bool FUN_0046428a(S32 condition, U32 time);
    virtual void FUN_004637de(U32 time);
    virtual bool Slot74();                          // whether it had better get away
    virtual bool Slot7c(EEUGCastCalamity *goal);    // whether what it's about to cast can be cast still
    virtual void Slot80();                          // its unit is done with an order: goes away from there
    // makes the analyzer for a calamity, or NULL
    virtual EECPASGUProphetCalamityAnalyzerBase *Slot84(S32 technology, U32 calamity);
    virtual void Slot88();                          // makes one for each it can cast

    void FUN_0040bc0b();                            // deletes them

    std::vector<EECPASGUProphetCalamityAnalyzerBase *> mAnalyzers;  // 84  (our name)
};

ASSERT_SIZE(EECPASGUProphet, 0x94);

// Heroes: prophets that fight as well.
class EECPASGUHero : public EECPASGUProphet {
public:
    EECPASGUHero(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUHero(EECPAttackSubGroup *group);
    virtual ~EECPASGUHero();
    virtual bool FUN_0046286f();
    virtual void FUN_00463688(S32 state, U32 time);
    virtual bool FUN_00463b77();
    virtual bool FUN_0046428a(S32 condition, U32 time);
    virtual void FUN_004637de(U32 time);
    virtual bool Slot74();
};

// The cybers with powers of the last epochs.
class EECPASGUMechProphet : public EECPASGUProphet {
public:
    EECPASGUMechProphet(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUMechProphet(EECPAttackSubGroup *group);
    virtual ~EECPASGUMechProphet();
    virtual bool FUN_0046286f();
    virtual void FUN_00463688(S32 state, U32 time);
    virtual bool FUN_0046428a(S32 condition, U32 time);
    virtual void FUN_004637de(U32 time);
    virtual EECPASGUProphetCalamityAnalyzerBase *Slot84(S32 technology, U32 calamity);
};

// which of these is made for a unit; saved games have it (our names)
enum {
    kSubGroupUnitAny = 0,
    kSubGroupUnitBomber = 1,
    kSubGroupUnitCarrier = 2,
    kSubGroupUnitFighter = 3,
    kSubGroupUnitTransport = 4,
    kSubGroupUnitSea = 5,
    kSubGroupUnitPriest = 6,
    kSubGroupUnitMechPriest = 7,
    kSubGroupUnitProphet = 8,
    kSubGroupUnitHero = 9,
    kSubGroupUnitMechProphet = 10,
    kSubGroupUnitHelicopter = 11
#ifdef PORT
    , kSubGroupUnitSpace = 12           // The Art of Conquest's
    , kSubGroupUnitSpaceCarrier = 13
#endif
};

// make one: of the kind that's right for a unit, or of one kind. Without a unit it's to be loaded
EECPAttackSubGroupUnit *FUN_00455331(EEComplexUnit *unit, EECPAttackSubGroup *group, bool isLoaded);
EECPAttackSubGroupUnit *FUN_00455442(EEComplexUnit *unit, EECPAttackSubGroup *group, S32 kind);

#endif
