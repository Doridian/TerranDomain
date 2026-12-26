// EEContagionFunctor: what a calamity does to the units it has caught, and
// whom it gets to next. A calamity's class makes one for each that begins; an
// EEContagionHelper has it with the list of units.
#ifndef EE_EECONTAGIONFUNCTOR_H
#define EE_EECONTAGIONFUNCTOR_H

#include "../common/Types.h"
#include "EEUnit.h"
#include "EEUnitClass.h"

#include <vector>

class EECalamity;
class EEComplexUnit;

class EEContagionFunctor {
public:
    virtual ~EEContagionFunctor() {}
    virtual bool FUN_004b129c() { return true; }                // whether it spares the enemies of who has it
    virtual bool FUN_004a75f6(S32 classType, U32 unitClass) { return true; }     // whether a unit of a class gets it
    bool FUN_004aac7c(EEUnit *unit)                             // whether a unit does
    {
        bool result = false;
        S32 classType = unit->mClass->GetClassType();
        U32 unitClass = unit->mClass->GetIndex();
        if (FUN_004a75f6(classType, unitClass))
            result = true;
        return result;
    }
    virtual S32 Slot0c() { return 0; }                          // the set of units that do
    virtual float FUN_004a7428() { return 0.0f; }               // how far it spreads
    virtual float Slot14() { return 0.0f; }                     // the probability of it, in a second
    virtual U32 Slot18() { return 0; }                          // milliseconds from one time to the next
    virtual bool Slot1c() { return false; }                     // whether it finds its units itself (Slot20)
    virtual void Slot20(std::vector<EEComplexUnit *> &units) {}
    virtual void Slot24(float milliseconds, EECalamity *calamity) {}            // a tick, before those of the units
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity) {}           // a unit gets it
    virtual void Slot2c(EEComplexUnit *unit, EECalamity *calamity) {}           // and is rid of it
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity) = 0;     // a tick for one
};

#endif
