#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "FartherTile.h"

// Not compiled with optimization in the original
#pragma optimize("", off)
bool Farther_0060f5ea::operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
{
    float leftDistance = mLocation.DistanceToSquared(U2DPoint<float>(left.GetX(), left.GetY()));
    float rightDistance = mLocation.DistanceToSquared(U2DPoint<float>(right.GetX(), right.GetY()));
    return leftDistance > rightDistance;
}
#pragma optimize("", on)
