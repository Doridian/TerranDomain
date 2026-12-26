// EEROWater: draws the water, which one sees the ground through, and the effects
// on it (docs/GRAPHICS.md).
#ifndef EE_EEROWATER_H
#define EE_EEROWATER_H

#include "EERenderObject.h"

class EEROWater : public EERenderObject {
public:
    EEROWater();
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROWater();
};

ASSERT_SIZE(EEROWater, 4);

#endif
