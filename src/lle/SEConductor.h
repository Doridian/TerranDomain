// SEConductor: only what others need of it so far. It isn't decompiled yet:
// its fields and most of its functions are missing (lle's exports).
#ifndef LLE_SECONDUCTOR_H
#define LLE_SECONDUCTOR_H

#include "LLEApi.h"

class UWideString;

class LLE_API SEConductor {
public:
    // keseOK, or why it can't
    S32 LoadScore(const UWideString &name, S32 &score) { return LoadScore(name, score, false); }
    S32 UnloadScore(S32 score);

private:
    S32 LoadScore(const UWideString &name, S32 &score, bool);
};

#endif
