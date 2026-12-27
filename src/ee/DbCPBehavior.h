// db\dbcpbehavior.dat: what each of the computer player's behaviours does. The
// name of the source file isn't known; it lies between EEColorTable's and
// EEDatabase's.
#ifndef EE_DBCPBEHAVIOR_H
#define EE_DBCPBEHAVIOR_H

#include "../common/Types.h"
#include "DbRows.h"

class FSFileSpec;

const U32 kCPBehaviorCount = 129;

// The table's class, of which there is one that nobody uses (vtable 0082c930).
class EEComputerPlayerBehaviorTable {
public:
    virtual ~EEComputerPlayerBehaviorTable() {}
};

S32 FUN_004d070e(FSFileSpec &file);             // reads the table

extern DbCPBehaviorRow DAT_008cfa80[kCPBehaviorCount];      // by the rows' index

#endif
