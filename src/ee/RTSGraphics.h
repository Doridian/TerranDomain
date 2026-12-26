// RTSGraphics: the thread that draws. It isn't decompiled yet: this is only what
// the physics needs of it.
#ifndef EE_RTSGRAPHICS_H
#define EE_RTSGRAPHICS_H

class TSEvent;

class RTSGraphics {
public:
    virtual void Slot00() = 0;

    unsigned char mUnknown4[0x20];
    TSEvent *mUnknown24;                            // 24 set after each tick
};

#endif
