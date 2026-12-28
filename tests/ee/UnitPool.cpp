// The pool of units: which of a chunk's are in use.
#include "../difftest/Difftest.h"

#include "../../src/ee/EEComplexUnit.h"
#include "../../src/lle/UMemoryPool.h"

#include <vector>

DIFFTEST(UnitsInUse, "UMemoryPoolChunk<EEComplexUnit>::FUN_005f284f")
{
    typedef UMemoryPoolChunk<EEComplexUnit> Chunk;
    struct Fields {                     // the chunk's own are private; no unit is looked at
        EEComplexUnit *mItems;
        U32 *mFree;
        U32 *mLastFree;
        U32 mCount;
    };
    void (Chunk::*find)(std::vector<EEComplexUnit *> &) const;

    t.Function(find);
    while (t.Case(20000)) {
        U32 free[40];
        U32 count = t.Random(1, 40);
        U32 i;

        for (i = 0; i < count; i++)
            free[i] = i;
        for (i = count - 1; i > 0; i--) {
            U32 other = t.Random(0, i);
            U32 index = free[i];

            free[i] = free[other];
            free[other] = index;
        }

        Fields fields = {(EEComplexUnit *)0x10000, free, free + t.Random(0, count) - 1, count};
        std::vector<EEComplexUnit *> units;

        for (i = t.Random(0, 2); i > 0; i--)
            units.push_back(NULL);
        (((const Chunk *)&fields)->*find)(units);
        t.Put(units.size());
        for (i = 0; i < units.size(); i++)
            t.Put((U32)units[i]);
    }
}
