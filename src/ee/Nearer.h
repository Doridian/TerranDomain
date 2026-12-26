// The order of tiles by their distance from one, for std::sort: the sorts of
// ee:004ae039, which EECCVolcano and EEPlayer have
#ifndef EE_NEARER_H
#define EE_NEARER_H

#include "../lle/U2DPoint.h"

struct Nearer_004ae039 {
    Nearer_004ae039(S32 x, S32 y) { mTile.SetXY(x, y); }
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
    {
        return mTile.DistanceToSquared(left) < mTile.DistanceToSquared(right);
    }

    U2DPoint<S32> mTile;
};

#endif
