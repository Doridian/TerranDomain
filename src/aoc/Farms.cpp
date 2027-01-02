#include "Farms.h"

#include "../common/Edition.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEPlayer.h"
#include "../ee/EETechTree.h"
#include "../ee/UnitClassRows.h"
#include "../lle/GETransformation.h"
#include "SpacePlaces.h"

// aoc:0063cea6
U32 GetFarmClass(EEPlayer *player)
{
    const S32 kRoboticFarming = 15036;
    EETechTreeNode *technology = IsConquest() ? player->mTechTree->FUN_004019a1(kRoboticFarming) : NULL;

    return technology != NULL && technology->mIsResearched ? kRoboticFarm : kFarm;
}

// aoc:0060ed25
float GetFarmYaw(S32 place, bool &isCorner)
{
    static const S32 kSides[9] = { 3, 0, 0, 3, 1, 2, 1, 1, 2 };

    isCorner = place == 0 || place == 2 || place == 6 || place == 8;
    return YawOfSide(kSides[place]);
}

// The end of aoc:00632c9f
void TurnFarm(EEUnit *farm, S32 place)
{
    bool isCorner;
    float yaw = GetFarmYaw(place, isCorner);
    EEComplexUnit *unit = farm->mComplexUnit;

    if (isCorner)
        unit->FUN_005efd6d(kAnimationFarmCorner, -1, false);
    GETransformation location(unit->mModel.GetLocation());
    location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    unit->mModel.SetLocation(location);         // only the model: it isn't on the map's lists before the next tick
}
