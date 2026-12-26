// db\dbweapontohit.dat: how likely a weapon of one kind hits a target of
// another. The name of the source file isn't known; it lies between
// EEUnitBehavior's and EEWorldTable's.
#ifndef EE_DBWEAPONTOHIT_H
#define EE_DBWEAPONTOHIT_H

#include "../common/Types.h"
#include "DbFamily.h"
#include "EEUnitClass.h"

class FSFileSpec;

const U32 kWeaponKindCount = 6;                 // shock, arrow, pierce, gun, laser, missile

S32 FUN_004d6b8b(FSFileSpec &file);             // reads the table

extern float DAT_008d2050[kWeaponKindCount][kWeaponKindCount];      // from 0 to 1

// how much of an attack a unit is hurt by, before its armour (our name)
inline float GetDamageFactor(S32 weapon, S32 ammoType, EEUnitClass *unitClass, U32 player, U32 otherPlayer)
{
    float toHit = DAT_008d2050[unitClass->mField_bc][weapon];
    return DAT_00917de0.FUN_004d5f2c(ammoType, unitClass, player, otherPlayer) * toHit;
}

#endif
