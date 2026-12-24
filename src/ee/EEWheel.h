// EEWheel: a part of a model that turns as the unit moves.
#ifndef EE_EEWHEEL_H
#define EE_EEWHEEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class GEModel;

class EEWheel {
public:
    EEWheel(GEModel *model);
    EEWheel(const EEWheel &other);
    virtual ~EEWheel();

    static bool FUN_0062890f(GEModel *model);       // whether its name makes it one

private:
    GEModel *mModel;
    float mRadius;
    float mAngle;                                   // from -pi to pi
};

ASSERT_SIZE(EEWheel, 0x10);

#endif
