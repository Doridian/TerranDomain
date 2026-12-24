// The list of the random maps' scripts, by name. It isn't decompiled yet: this
// is only what others need of it.
#ifndef EE_RANDOMMAPFILES_H
#define EE_RANDOMMAPFILES_H

#include "../common/Types.h"

class UWideString;

U32 FUN_0066d5bc();                                         // how many
const UWideString &FUN_0066d650(U32 index);                 // one's name
S32 FUN_0066d65e(const UWideString &name, S32 &index);      // keseOK if there's one with it

#endif
