// EEAIContinent: land, or water, that hangs together. It isn't decompiled yet:
// this is only what units need of it.
#ifndef EE_EEAICONTINENT_H
#define EE_EEAICONTINENT_H

class EEAIContinent {
public:
    unsigned char mUnknown0[0xd8];
    bool mIsWater;                              // d8
    U16 mNumber;                                // da
};

#endif
