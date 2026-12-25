// Passable_0061e60c: what kinds of tiles something can enter. Named by the function
// that fills it for a unit (EEUnitClass); its own name isn't known.
#ifndef EE_PASSABLE_H
#define EE_PASSABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <string.h>

const U32 kPassableCount = 17;

struct Passable_0061e60c {
    Passable_0061e60c() { Clear(); }
    Passable_0061e60c(const Passable_0061e60c &other)
    {
        memcpy(mIsPassable, other.mIsPassable, sizeof(mIsPassable));
        mUnknown0 = 0;
    }
    Passable_0061e60c &operator=(const Passable_0061e60c &other)
    {
        memcpy(mIsPassable, other.mIsPassable, sizeof(mIsPassable));
        mUnknown0 = other.mUnknown0;
        return *this;
    }

    void Clear() { memset(mIsPassable, false, sizeof(mIsPassable)); mUnknown0 = 0; }
    void SetAll() { memset(mIsPassable, true, sizeof(mIsPassable)); }
    bool IsSame(const Passable_0061e60c &other) const
    {
        return memcmp(mIsPassable, other.mIsPassable, sizeof(mIsPassable)) == 0;
    }
    void FUN_0044e4ba(const Passable_0061e60c &other);      // leaves what both can enter

    U32 mUnknown0;
    bool mIsPassable[kPassableCount];                       // 4  by the kind of tile
};

ASSERT_SIZE(Passable_0061e60c, 0x18);

#endif
