// Where a farm's field is. The numbers of its tiles are exact in a float on every map, which the
// emulator doesn't know: it finds a difference with tiles beyond 16777216.
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/ee/EEE3DFarm.h"
#undef protected
#undef private

DIFFTEST(FindFarm, "EEE3DFarm::FUN_004e6926")
{
    void (EEE3DFarm::*find)();
    static Made<EEE3DFarm> farm;
    static Made<EEUnit> unit;
    static Made<EEUnitClass> kind;

    t.Function(find);
    while (t.Case(3000)) {
        farm.Clear();
        unit.Clear();
        kind.Clear();
        farm->mUnit = unit;
        unit->mClass = kind;
        kind->mField_194 = t.Random(0, 12);
        unit->mTileX = t.OneIn(8) ? t.Random(-2000, 2000) : t.Random(0, 512);
        unit->mTileY = t.OneIn(8) ? t.Random(-2000, 2000) : t.Random(0, 512);
        (farm->*find)();
        t.Put(&farm->mArea, sizeof(farm->mArea));
        t.Put(&farm->mCenter, sizeof(farm->mCenter));
        t.Put(farm->mPointCount);
    }
}
