// EEDataPreLoading: the thread that loads models and sounds in the background. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEDATAPRELOADING_H
#define EE_EEDATAPRELOADING_H

#include "../common/Types.h"

class EEDataPreLoading {
public:
    void FUN_004cee7a(bool, bool);                      // loads a game
    S32 FUN_004cef0f();                                 // lets go of all, and waits until it has
    void FUN_004ceea3(U32 player, S32 technology);      // the same for what a technology makes
    void FUN_004ceed9(U32 player, S32 technology);
    void FUN_004ceebe(U32 player, U32 unitClass);       // it's to load the media of a class
    void FUN_004ceef4(U32 player, U32 unitClass);       // it's to let go of them
};

#endif
