// EEAreaEffect: what a unit does to those around it. It isn't decompiled yet:
// this is only what units need of it, without its virtual functions.
#ifndef EE_EEAREAEFFECT_H
#define EE_EEAREAEFFECT_H

#include "../lle/UReferenceCounter.h"

class EEAreaEffect : public UReferenceCounter {
public:
    float GetReach() const { return mUnknown2c; }

    unsigned char mUnknown8[0x24];
    float mUnknown2c;                   // 2c  how far it reaches, in tiles
};

#endif
