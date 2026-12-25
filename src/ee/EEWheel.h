// EEWheel: a wheel of a unit's model, which turns with the way the unit goes.
#ifndef EE_EEWHEEL_H
#define EE_EEWHEEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class GEModel;

class EEWheel {
public:
    EEWheel(const EEWheel *from);
    virtual ~EEWheel();

    GEModel *mModel;                    // 4
    float mUnknown8;                    // 8
    float mAngle;                       // c
};

ASSERT_SIZE(EEWheel, 0x10);

#endif
