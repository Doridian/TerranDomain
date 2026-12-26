#include "EESEAPaintMoutains.h"

#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"

#include <algorithm>
#include <vector>

EESEAPaintMoutains::EESEAPaintMoutains()
{
}

// Path points come first, as in EESEADeleteUnit (our name)
struct MountainsPathPointsFirst {
    bool operator()(EEUnit *left, EEUnit *right) const
    {
        return left->GetClass()->mIndex == kUnitPathPoint && right->GetClass()->mIndex != kUnitPathPoint;
    }
};

void EESEAPaintMoutains::FUN_0040164c()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEPaintBox box;
    std::vector<EEUnit *> units;
    EEUnit *unit;

    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    while (!mBoxes.empty()) {
        box = mBoxes.back();
        mBoxes.pop_back();
        units.clear();
        for (S32 y = box.mTop; y >= box.mBottom; y--) {
            for (S32 x = box.mLeft; x <= box.mRight; x++) {
                RTSTile *tile = map->FUN_004039ac(x, y);
                if (tile != NULL) {
                    for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                        unit = (EEUnit *)at->mUnit;
                        if (unit->mLink != NULL) {
                            for (;;) {
                                EEUnit *whole = unit->GetComplexUnit()->GetUnknown1cc();
                                if (whole == NULL)
                                    break;
                                unit = whole;
                            }
                        }
                        units.push_back(unit);
                        unit->Reference();
                    }
                }
            }
        }
        std::sort(units.begin(), units.end(), MountainsPathPointsFirst());
        for (U32 i = 0; i < units.size(); i++) {
            if (units[i]->GetClass()->GetClassType() == kClassResource)
                units[i]->SetResourceAmount(0);
            units.begin()[i]->FUN_00616c31(false, false, false);
            units[i]->GetPlayer()->FUN_0055fd76(units[i], false);
            units.begin()[i]->FUN_004fcad3();
        }
        DAT_009428a8->FUN_00515ac4(box.mLeft, box.mRight, box.mTop, box.mBottom);
    }
}

bool EESEAPaintMoutains::FUN_00598362(S32 left, S32 top, S32 right, S32 bottom)
{
    EEPaintBox box;
    box.mLeft = left;
    box.mTop = top;
    box.mRight = right;
    box.mBottom = bottom;
    mBoxes.push_back(box);
    return true;
}
