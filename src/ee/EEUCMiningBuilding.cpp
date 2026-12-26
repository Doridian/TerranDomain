#include "EEUCMiningBuilding.h"

#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"

EEUnit *EEUCMiningBuilding::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading,
                                         EEUnit *after)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 x = UMFloor(transformation.GetX());
    S32 y = UMFloor(transformation.GetY());
    S32 size = mField_194;
    bool isFound = false;
    EEUnit *result = EEUCBuilding::FUN_0061eb9d(transformation, player, isPreloading, after);

    // the resource it stands on
    for (S32 i = x; i < x + size && !isFound; i++) {
        for (S32 j = y; j < y + size && !isFound; j++) {
            RTSTile *tile = map->GetTile(i, j);
            if (tile != NULL) {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL && !isFound; node = node->mNext) {
                    EEUnit *unit = (EEUnit *)node->mUnit;
                    if (unit != NULL && result->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false)) {
                        result->mComplexUnit->FUN_005eff14(unit);
                        isFound = true;
                    }
                }
            }
        }
    }
    return result;
}

EEUnit *EEUCMiningBuilding::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    if (tile != NULL)
        location.SetPosition(x, y, tile->GetHeight());
    else
        location.SetPosition(x, y, 0.0f);
    return EEUCMiningBuilding::FUN_0061eb9d(location, player, isPreloading, after);
}

void EEUCMiningBuilding::FUN_0061ad41(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateGatherResource:
        unit->SetUnknown2b8(unit->mUpgrade->mTimes[2]);
        break;
    default:
        EEUCBuilding::FUN_0061ad41(unit);
        break;
    }
}

S32 EEUCMiningBuilding::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    EEUnit *resource = unit->mUnknown1fc;
    S32 result = 0;

    switch (trigger) {
    case kTriggerResourceDepleted:
        if (resource == NULL || !resource->mIsValid || resource->mResourceAmount <= 0)
            result = 1;
        break;
    default:
        result = EEUCBuilding::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCMiningBuilding::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCBuilding::FUN_00604e69(unit);
    if (unit->GetState() == kStateGatherResource) {
        S32 left = unit->mUnknown2b8;
        EEUnit *resource = unit->mUnknown1fc;
        U32 passed = gPhysicsThread->mTickMilliseconds;
        if (left > 0) {
            if (passed == 0)
                passed = 1;
            S32 now = left - passed;
            if (now < 0)
                now = 0;
            unit->SetUnknown2b8(now);
        }
        if (left == 0 && resource != NULL) {
            resource->FUN_0061724d(1);
            unit->GetPlayer()->FUN_0042f783(resource->mResource, 1);
            unit->SetUnknown2b8(unit->mUpgrade->mTimes[2]);
        }
    }
}
