// EECPAttackSubGroupUnit: what a computer player's group knows of a unit of
// it, a state machine that gives it its orders, and what each kind of unit has
// of its own. They aren't decompiled yet: this is only what units and groups
// need of them. The virtual functions' names are their places, the classes'
// the RTTI's.
#ifndef EE_EECPATTACKSUBGROUPUNIT_H
#define EE_EECPATTACKSUBGROUPUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "EECPILocation.h"
#include "EEComplexUnit.h"

class EECPAttackSubGroup;
class EECPASTargetUnit;
class EEComplexUnit;
class FSFile;

class EECPAttackSubGroupUnit : public UReferenceCounter {
public:
    EECPAttackSubGroupUnit(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPAttackSubGroupUnit(EECPAttackSubGroup *group);
    virtual ~EECPAttackSubGroupUnit();
    virtual void FUN_00461827();                                    // attacks what it attacks already
    virtual float FUN_00461854(EECPASTargetUnit *target);           // how good a target is, 0 for none
    virtual EEComplexUnit *FUN_00461ec5(bool isAny);                // the best in reach of a calamity of its
    // the best target, and where to attack it from
    virtual EECPASTargetUnit *FUN_004620df(bool isAny, U2DPoint<S32> &from);
    virtual bool FUN_0046286f();                                    // takes the best one: whether it has a target
    virtual bool Slot18();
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
    virtual void Slot48();
    virtual bool FUN_00464207();                                    // whether its target is dead, or can't be seen
    virtual bool FUN_0046428a(S32 condition, U32 time);             // whether one of its states' conditions is so
    virtual bool FUN_0046438b(float distance);                      // whether the one it follows is farther away
    virtual bool FUN_0046441c();                                    // whether it's done with its target
    virtual float FUN_00461ebc(EECPASTargetUnit *target);           // 1
    virtual float FUN_00461768(EECPASTargetUnit *target);
    virtual float FUN_004617c3(EECPASTargetUnit *target);           // how hurt it is
    virtual float FUN_004617ec(EECPASTargetUnit *target);           // what it's worth
    virtual void FUN_004637de(U32 time);                            // its update
    virtual bool FUN_00463beb();                                    // whether an enemy's calamity can reach it
    virtual bool Slot74();
    virtual void FUN_00464417();

    EEComplexUnit *GetUnit() const { return mUnit; }        // (our name)
    float GetUnknown64() const { return mUnknown64; }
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

    unsigned char mUnknown8[0xc];                   // 8    a container
    unsigned char mUnknown14[0x10];                 // 14   a vector of 16 bytes
    EECPILocation mUnknown24;                       // 24
    U2DPoint<S32> mUnknown3c;                       // 3c
    EEComplexUnit *mUnit;                           // 44   (our names)
    EEComplexUnit *mTarget;                         // 48
    EECPAttackSubGroup *mGroup;                     // 4c
    EECPAttackSubGroupUnit *mUnknown50;             // 50   another one that it goes to
    S32 mKind;                                      // 54   kSubGroupUnitAny and so on
    S32 mState;                                     // 58   (our name)
    S32 mUnknown5c;                                 // 5c   how its last look for a target went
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

UNIT_OF_SUBGROUP(EECPASGUAirBomber, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUAircraftCarrier, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUAirFighter, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUHelicopter, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUTransport, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUSea, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUPriest, EECPAttackSubGroupUnit);
UNIT_OF_SUBGROUP(EECPASGUMechPriest, EECPASGUPriest);

class EECPASGUProphet : public EECPAttackSubGroupUnit {
public:
    EECPASGUProphet(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUProphet(EECPAttackSubGroup *group);
    virtual ~EECPASGUProphet();
    virtual void Slot7c();
    virtual void Slot80();              // its unit is done with an order
    virtual void Slot84();
    virtual void Slot88();

    unsigned char mUnknown84[0x10];                 // 84
};

ASSERT_SIZE(EECPASGUProphet, 0x94);

UNIT_OF_SUBGROUP(EECPASGUHero, EECPASGUProphet);
UNIT_OF_SUBGROUP(EECPASGUMechProphet, EECPASGUProphet);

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
};

// make one: of the kind that's right for a unit, or of one kind. Without a unit it's to be loaded
EECPAttackSubGroupUnit *FUN_00455331(EEComplexUnit *unit, EECPAttackSubGroup *group, bool isLoaded);
EECPAttackSubGroupUnit *FUN_00455442(EEComplexUnit *unit, EECPAttackSubGroup *group, S32 kind);

#endif
