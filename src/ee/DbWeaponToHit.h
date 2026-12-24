// db\dbweapontohit.dat: how likely a weapon of one kind hits a target of
// another. The name of the source file isn't known; it lies between
// EEUnitBehavior's and EEWorldTable's.
#ifndef EE_DBWEAPONTOHIT_H
#define EE_DBWEAPONTOHIT_H

#include "../common/Types.h"

class FSFileSpec;

const U32 kWeaponKindCount = 6;                 // shock, arrow, pierce, gun, laser, missile

S32 FUN_004d6b8b(FSFileSpec &file);             // reads the table

extern float DAT_008d2050[kWeaponKindCount][kWeaponKindCount];      // from 0 to 1

#endif
