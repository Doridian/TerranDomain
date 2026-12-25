// EECPAttackCommander: the groups that a computer player attacks with. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EECPATTACKCOMMANDER_H
#define EE_EECPATTACKCOMMANDER_H

#include "../common/Types.h"

class EEComplexUnit;
class EECPAttackSubGroupUnit;

// A group of a group: its members (EECPAttackSubGroup, as its RTTI has it).
class EECPAttackSubGroup {
public:
    EECPAttackSubGroupUnit *FUN_0045c44b(EEComplexUnit *unit);      // what it has for a unit, or NULL
};

class EECPAttackCommander {
public:
    EECPAttackSubGroup *FUN_0045125d(EEComplexUnit *unit);          // the group that a unit is in, or NULL
};

#endif
