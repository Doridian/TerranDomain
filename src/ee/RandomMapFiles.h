// The list of the random maps' scripts, by name (EERandomMap.cpp).
#ifndef EE_RANDOMMAPFILES_H
#define EE_RANDOMMAPFILES_H

#include "../common/Types.h"

class UWideString;

U32 FUN_0066d5bc();                                         // how many
const UWideString &FUN_0066d5d7(U32 index);                 // the name that's shown for one
const UWideString &FUN_0066d5e9(const UWideString &name);   // the same by its name, or that if there's none with it
const UWideString &FUN_0066d650(U32 index);                 // one's name
const UWideString &FUN_0066d5d7(U32 index);                 // the name that the player reads
const UWideString &FUN_0066d5e9(const UWideString &file);   // the same by its name, which it is without
S32 FUN_0066d65e(const UWideString &name, S32 &index);      // keseOK if there's one with it

#endif
