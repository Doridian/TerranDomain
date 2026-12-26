// The units in a rectangle of tiles that pass a test. The original has this
// once for every kind of test, in the files that use it (ee:00488b73, 00488eb3,
// 006643a1, 006645b5 and eleven more): a template. The name is of the first.
#ifndef EE_UNITSINAREA_H
#define EE_UNITSINAREA_H

#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSRegionTable.h"

#include <vector>

// by their number, for what follows (our names)
struct UnitIDLess {
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const { return a->mUnitID < b->mUnitID; }
};

struct UnitIDEqual {
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const { return a->mUnitID == b->mUnitID; }
};

// sorts them by number and drops those that are there twice
void FUN_00411bd1(std::vector<EEComplexUnit *> &units, UnitIDLess, UnitIDEqual);

// (our name) a test for FUN_00488b73: every unit
struct IsAnyUnit {
    bool operator()(EEComplexUnit *) const { return true; }
};

// Adds them to units, and says how many are in it then. A unit larger than a
// tile can be in several of the map's regions: those are only there once if
// isUnique.
template <class Test>
S32 FUN_00488b73(const U2DRectangle<S32> &area, std::vector<EEComplexUnit *> &units, const Test &test, bool isUnique)
{
    U2DRectangle<S32> regions = EEWorld::DAT_00918300.GetMap()->mUnitRegions->FUN_00411b87(area);
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;

    // no code, but less is inlined after it (docs/DECOMPILING.md)
    units.size(), units.size(), units.size(), units.size();
    units.size(), units.size(), units.size(), units.size();

    S32 lastX = regions.GetBottomRight().GetX();
    S32 lastY = regions.GetBottomRight().GetY();
    bool isAnyLarge = false;

    for (S32 x = regions.GetTopLeft().GetX(); x <= lastX; x++)
        for (S32 y = regions.GetTopLeft().GetY(); y <= lastY; y++) {
            RTSRegion<EEComplexUnit *> *there = table->GetUnits(x, y);

            if (there != NULL) {
                S32 i = there->FUN_004a670a();

                while (--i >= 0) {
                    EEComplexUnit *unit = there->FUN_00492969(i);
                    S32 tileX = unit->mTileX;
                    S32 tileY = unit->mTileY;

                    if (tileX >= area.GetLeft() && tileX <= area.GetRight() && tileY >= area.GetTop()
                        && tileY <= area.GetBottom() && test(unit)) {
                        if (unit->mClass->mField_194 > 1)
                            isAnyLarge = true;
                        units.push_back(unit);
                    }
                }
            }
        }
    if (isUnique && isAnyLarge)
        FUN_00411bd1(units, UnitIDLess(), UnitIDEqual());
    return units.size();
}

#endif
