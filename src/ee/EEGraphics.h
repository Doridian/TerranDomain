// EEGraphics: the thread that draws the game. It isn't decompiled yet: this is
// only what the world needs of it.
#ifndef EE_EEGRAPHICS_H
#define EE_EEGRAPHICS_H

#include "RTSGraphics.h"

class EEGraphics : public RTSGraphics {
public:
    // posts a message to the thread each
    void FUN_004ffd4f();                        // 503
    void FUN_004ffd92();                        // 504
};

#endif
