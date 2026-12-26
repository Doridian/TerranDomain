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

class EECPAttackSubGroup;
class EEComplexUnit;

class EECPAttackSubGroupUnit : public UReferenceCounter {
public:
    EECPAttackSubGroupUnit(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPAttackSubGroupUnit(EECPAttackSubGroup *group);
    virtual ~EECPAttackSubGroupUnit();
    virtual void Slot4();
    virtual void Slot8();
    virtual void Slotc();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1c();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Slot28();
    virtual void Slot2c();
    virtual void Slot30();
    virtual void Slot34();
    virtual void Slot38();
    virtual void Slot3c();
    virtual void Slot40();
    virtual void Slot44();
    virtual void Slot48();
    virtual void Slot4c();
    virtual void Slot50();
    virtual void Slot54();
    virtual void Slot58();
    virtual void Slot5c();
    virtual void Slot60();
    virtual void Slot64();
    virtual void Slot68();
    virtual void Slot6c();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();

    unsigned char mUnknown8[0x1c];                  // 8    two containers
    EECPILocation mUnknown24;                       // 24
    unsigned char mUnknown3c[8];                    // 3c
    EEComplexUnit *mUnit;                           // 44   (our names)
    EEComplexUnit *mTarget;                         // 48
    EECPAttackSubGroup *mGroup;                     // 4c
    unsigned char mUnknown50[0x34];                 // 50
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
