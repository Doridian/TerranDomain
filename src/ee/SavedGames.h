// Saving and loading games. It isn't decompiled yet: this is only what others
// need of it.
#ifndef EE_SAVEDGAMES_H
#define EE_SAVEDGAMES_H

#include "../common/Types.h"
#include "../lle/UString.h"

// saves the game under this name. 0 if that worked, otherwise DAT_00919ae8 says why
S32 FUN_00540aca(const UString &name, U32 time, bool unknown, UString text);
// loads the game of this name, with the same result
S32 FUN_00540a15(const UString &file, S32 unknown, bool unknown2, UString directory, bool startsGraphics);

#endif
