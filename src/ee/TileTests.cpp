#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "TileTests.h"

// Not compiled with optimization in the original
#pragma optimize("", off)
bool TileSorter::operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
{
    S32 distance = mFrom.DistanceToSquared(a);
    S32 thatDistance = mFrom.DistanceToSquared(b);
    bool result = distance < thatDistance;

    return result;
}
#pragma optimize("", on)
