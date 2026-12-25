// The order that EEUGGather sorts tiles in.
#ifndef EE_FARTHERTILE_H
#define EE_FARTHERTILE_H

#include "../lle/U2DPoint.h"

class EEComplexUnit;

// The tiles in the order of how far they are from where a unit is: the
// farthest first
struct Farther_0060f5ea {
    Farther_0060f5ea(EEComplexUnit *unit, const U2DPoint<S32> &tile);
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const;

    U2DPoint<float> mLocation;
    U2DPoint<S32> mTile;
    U16 mUnknown10;
    EEComplexUnit *mUnit;
};

#endif
