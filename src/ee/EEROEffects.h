// EEROEffects: lists the effects of a frame, and starts with a clear z-buffer.
// The others draw them (docs/GRAPHICS.md).
#ifndef EE_EEROEFFECTS_H
#define EE_EEROEFFECTS_H

#include "EERenderObject.h"

class EEROEffects : public EERenderObject {
public:
    EEROEffects();
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROEffects();
};

ASSERT_SIZE(EEROEffects, 4);

#endif
