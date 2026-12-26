#include "EEAIForest.h"

#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EmpireEarth.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitClassRows.h"

#include <map>

EEAIForest::EEAIForest()
{
    mTreeKind = 0;
    mTreeCounts[0] = 0;
    mTreeCounts[1] = 0;
    mTreeCounts[2] = 0;
    mUnknown78 = 0;
    mUnknown7c = 0;
    mContinent = 0;
    mNumber = 0;
}

bool EEAIForest::FUN_0042c935(const U2DPoint<S32> &tile, S32 distance, S32 count)
{
    U2DRectangle<S32> around;
    U2DPoint<S32> at;
    bool result = FUN_0040dd2e(tile);
    if (result) {
        around.SetTopLeft(tile);
        around.SetBottomRight(tile);
        around.FUN_0041da0d(distance, true);
        for (S32 i = count - 1; i >= 0; i--) {
            bool isFound = false;
            for (S32 tries = 10; tries >= 0 && !isFound; tries--) {
                S32 y = gPhysicsThread->FUN_005531c2(around.GetTop(), around.GetBottom());
                S32 x = gPhysicsThread->FUN_005531c2(around.GetLeft(), around.GetRight());
                at.SetXY(x, y);
                isFound = FUN_0040dd2e(at);
            }
            if (!isFound)
                at = tile;
            EEComplexUnit *eagle = EEUnitClass::DAT_009418a0[kEagle]->FUN_0061ed60(at.GetX(), at.GetY(), 0, false, false)->GetComplexUnit();
            if (eagle->mUnknown344 != true)
                eagle->mUnknown344 = true;
        }
    }
    return result;
}

S32 FUN_0042ca21(RTSTile *tile)
{
    S32 result = 0;
    if (tile != NULL && tile->mTerrainType != kTerrainDeepWater)
        for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
            EEUnitClass *unitClass = ((EEUnit *)at->mUnit)->mClass;
            if (unitClass->mField_198 == 3) {
                result = FUN_0042ca4f(unitClass);
                break;
            }
        }
    return result;
}

S32 FUN_0042ca4f(EEUnitClass *unitClass)
{
    switch (unitClass->mIndex) {
    case 238: case 239:
    case 337: case 338: case 339: case 340: case 341: case 342: case 343: case 344:
        return 1;
    case 345: case 346:
    case 350: case 351: case 352: case 353:
        return 3;
    default:
        return 2;
    }
}

void EEAIForest::FUN_0042ca9d()
{
    std::map<S32, S32> kinds;
    std::map<S32, S32>::iterator kind;
    // no code, but less is inlined after it (docs/DECOMPILING.md)
    kinds.size(), kinds.size(), kinds.size(), kinds.size(), kinds.size(), kinds.size(), kinds.size(), kinds.size();
    kinds.insert(std::pair<const S32, S32>(1, mTreeCounts[0]));
    kinds.insert(std::pair<const S32, S32>(2, mTreeCounts[1]));
    kinds.insert(std::pair<const S32, S32>(3, mTreeCounts[2]));
    for (kind = kinds.begin(); kind != kinds.end(); ++kind)
        if ((*kind).second > 0)
            mTreeKind = (*kind).first;
}

bool EEAIForest::FUN_004116bc(const U2DPoint<S32> &tile)
{
    RTSTile *place = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile);
    bool result = EEAIArea::FUN_004116bc(tile);
    if (result) {
        S32 kind = FUN_0042ca21(place);
        if (kind != 0)
            switch (kind) {
            case 1:
                mTreeCounts[0]--;
                break;
            case 2:
                mTreeCounts[1]--;
                break;
            case 3:
                mTreeCounts[2]--;
                break;
            }
    }
    return result;
}
