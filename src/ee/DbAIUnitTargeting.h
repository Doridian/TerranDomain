// db\dbaiunittargeting.dat: how much the computer's units weigh what they could
// attack. The name of the source file isn't known; it's the one before
// EEAnimal's.
#ifndef EE_DBAIUNITTARGETING_H
#define EE_DBAIUNITTARGETING_H

#include "../common/Types.h"

class FSFileSpec;

const U32 kAIUnitTargetingCount = 3;

struct AIUnitTargeting_008cfa28 {
    S32 mField_6c;
    S32 mField_70;
    S32 mField_74;
    S32 mField_78;
    S32 mField_7c;
    S32 mField_80;
    S32 mField_84;
    S32 mField_88;
    S32 mField_8c;
    S32 mField_9c;
};

// The table's class, of which there is one that nobody uses (vtable 0082c928).
class EEAIUnitTargetingTable {
public:
    virtual ~EEAIUnitTargetingTable() {}
};

S32 FUN_004cef72(FSFileSpec &file);             // reads the table
void FUN_004cf0a9();                            // frees it

extern AIUnitTargeting_008cfa28 **DAT_008cfa28;      // three; NULL without the table

#endif
