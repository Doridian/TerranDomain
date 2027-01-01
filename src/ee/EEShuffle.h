// The game's own way to shuffle a list.
#ifndef EE_EESHUFFLE_H
#define EE_EESHUFFLE_H

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../common/Types.h"

#include <vector>

// ee:0040cfc7: the order follows from seed alone. Two change places at a time, from both ends.
template <class T>
void FUN_0040cfc7(std::vector<T> &items, S32 seed)
{
    T old;

    if (items.size() > 1) {
        SPEND(1, items.size());
        S32 count = items.size();
        S32 last = count - 1;
        S32 at = seed % count;
        S32 other = count;

        for (; last > 0; last--) {
            if (last != at) {
                old = items[last];
                items[last] = items[at];
                items[at] = old;
            }
            other = other - at;
            last--;
            other--;
            if (last != other) {
                old = items[last];
                items[last] = items[other];
                items[other] = old;
            }
            at = (other * 2 + 1) % count;
            other = count;
        }
        if (last == 0 && at < count && at != 0) {
                old = items[0];
                items[0] = items[at];
                items[at] = old;
        }
    }
}

// The seed is meant to be any number, but the original's is 0 or 1: two orders in all
#ifdef PORT
#define SHUFFLE_SEED() ShuffleSeed(gPhysicsThread->mRandom.Generate())
inline S32 ShuffleSeed(float part) { return IsFixed(kFixListsAreShuffled) ? (S32)(part * 32767.0f) : URound(part); }
#else
#define SHUFFLE_SEED() URound(gPhysicsThread->mRandom.Generate())
#endif

#endif
