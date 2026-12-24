// SESoundManager: only what others need of it so far. It isn't decompiled yet:
// its fields and most of its functions are missing (lle's exports).
#ifndef LLE_SESOUNDMANAGER_H
#define LLE_SESOUNDMANAGER_H

#include "LLEApi.h"

class UString;

class LLE_API SESoundManager {
public:
    // -1 if it can't
    U32 Load(const UString &name, U32, U32 category);
    U32 Play(U32 sound, float, float, float, bool, char *);
    S32 RegisterOneShotSound(U32 sound, U32 instance);
    S32 Unload(U32 sound);
};

#endif
