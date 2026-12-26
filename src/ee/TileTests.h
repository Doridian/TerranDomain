// What the computer player's classes sort tiles and look for units by. The
// original has each of them once for all files (ee:00469251).
#ifndef EE_TILETESTS_H
#define EE_TILETESTS_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEUnit.h"

// (our name) the tiles nearest to one first
struct TileSorter {
    TileSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
    {
        return mFrom.DistanceToSquared(a) < mFrom.DistanceToSquared(b);
    }

    U2DPoint<S32> mFrom;
};

// (our name) the units not farther from a tile than so much, squared
struct IsWithinDistance {
    IsWithinDistance(S32 x, S32 y, float distance) : mFrom(x, y), mDistance(distance) {}
    IsWithinDistance(const U2DPoint<S32> &from, float distance) : mFrom(from), mDistance(distance) {}
    bool operator()(EEUnit *unit) const         // ee:00469251
    {
        return U2DPoint<S32>(unit->GetTileX(), unit->GetTileY()).DistanceToSquared(mFrom) <= mDistance;
    }

    U2DPoint<S32> mFrom;
    float mDistance;
};

#endif
