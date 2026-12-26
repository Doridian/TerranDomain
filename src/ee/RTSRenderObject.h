// RTSRenderObject: something the graphics thread draws in each frame, as the
// ground or the units (docs/GRAPHICS.md).
#ifndef EE_RTSRENDEROBJECT_H
#define EE_RTSRENDEROBJECT_H

#include "../common/StaticAssert.h"

class RTSRenderObject {
public:
    virtual void FUN_00506fb9() = 0;                // copies what it needs from the world, which is locked
    virtual void FUN_005067d4() = 0;                // before the scene
    virtual void FUN_00508390() = 0;                // draws
    virtual void FUN_0050dc3a() = 0;                // after the scene: text, on the surface itself
    virtual ~RTSRenderObject() {}
};

ASSERT_SIZE(RTSRenderObject, 4);

#endif
