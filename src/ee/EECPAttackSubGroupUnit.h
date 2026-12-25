// EECPAttackSubGroupUnit: what a computer player's group knows of a unit of
// it, and EECPASGUProphet, the same of one that casts calamities. They aren't
// decompiled yet: this is only what units need of them. The virtual functions'
// names are their places.
#ifndef EE_EECPATTACKSUBGROUPUNIT_H
#define EE_EECPATTACKSUBGROUPUNIT_H

#include "../common/Types.h"

class EECPAttackSubGroupUnit {
public:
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
};

class EECPASGUProphet : public EECPAttackSubGroupUnit {
public:
    virtual void Slot7c();
    virtual void Slot80();              // its unit is done with an order
};

#endif
