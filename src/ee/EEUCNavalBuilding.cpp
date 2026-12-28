#include "EEUCNavalBuilding.h"

#include "../lle/GE3DLine.h"
#include "../lle/GEBoundingBox.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicEffect.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EEUGAttackUnit.h"
#include "EEUGExplore.h"
#include "EEUGLocation.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

const float kLeastDistance = 0.05f;         // it's there when it has no farther to go

void EEUCNavalBuilding::FUN_00608392(GE3DPoint &point)
{
    point.SetZ(0.0f);
}

// A carrier lets one of its planes start
bool EEUCNavalBuilding::FUN_00600a5c(EEComplexUnit *unit)
{
    bool result = false;
    U32 count = unit->FUN_0042e347();

    for (U32 i = 0; !result && i < count; i++) {
        EEComplexUnit *plane = At(unit->mUnknown6c, i);
        if (plane->mHitPoints == plane->mUpgrade->mHitPoints) {
            bool isWanted = false;
            if (plane->GetPlayer()->Slot74()) {
                if (plane->FUN_005f3473(1).size() > 0) {
                    EEUnitGoal *goal = At(plane->mGoalQueues, 1).FUN_005f3434();
                    if (dynamic_cast<EEUGAttackUnit *>(goal) == NULL && dynamic_cast<EEUGLocation *>(goal) == NULL
                        && dynamic_cast<EEUGExplore *>(goal) == NULL)
                        goal = NULL;
                    if (goal != NULL)
                        isWanted = true;
                }
                if (!isWanted && unit->FUN_005f3473(1).size() > 0) {
                    EEUnitGoal *goal = At(unit->mGoalQueues, 1).FUN_005f3434();
                    if (dynamic_cast<EEUGAttackUnit *>(goal) == NULL && dynamic_cast<EEUGLocation *>(goal) == NULL
                        && dynamic_cast<EEUGExplore *>(goal) == NULL)
                        goal = NULL;
                    if (goal != NULL)
                        isWanted = true;
                }
            }
            if (isWanted || unit->GetPlayer()->mComputerPlayer != NULL && plane->mCurrentGoal != NULL) {
                unit->SetUnknown294(plane->mUnitID);
                result = true;
            }
        }
    }
    return result;
}

// Whether all of it is under water
bool EEUCNavalBuilding::FUN_00606b3a(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GEBoundingBox box;
    GEBoundingBox placed;
    GETransformation place(true);
    GEPhysicalModel *shown = &unit->mModel;
    GEModel *model = shown->GetModel();

    unit->FUN_00616b0c(location);
    shown->GetLocation().Apply(model->GetInternalTransform(shown->GetFrame()), place);
    float scale = shown->GetScale();
    place.Scale(scale, scale, scale);
    place.SetPosition(location);
    box = model->GetBoundingBox(unit->mModel.GetFrame());
    box.Transform(place, placed);
    return placed.GetTopRightBack().GetZ() < 0.0f;
}

void EEUCNavalBuilding::FUN_0061ad41(EEComplexUnit *unit)
{
    EEUCBuilding::FUN_0061ad41(unit);
}

void EEUCNavalBuilding::FUN_0062113b(EEComplexUnit *unit)
{
    EEUCBuilding::FUN_0062113b(unit);
    unit->FUN_005eff65(true, false, true);
}

bool EEUCNavalBuilding::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    bool result = false;

    if (unit->mCollisionState != 8 && distance > kLeastDistance) {
        unit->FUN_005ec69d(location);
        if (unit->GetTileX() == UMFloor(location.GetX()) && unit->GetTileY() == UMFloor(location.GetY()))
            result = true;
    } else
        result = true;
    return result;
}

S32 EEUCNavalBuilding::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;

    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        isTrue = FUN_00606b3a(unit);
        break;
    case kTriggerAirplaneAvailableToLaunch:
        isTrue = FUN_00600a5c(unit);
        break;
    case kTriggerFighterHasGoal:
        isTrue = unit->FUN_005e154f(1) != NULL;
        break;
    default:
        result = EEUCBuilding::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

void EEUCNavalBuilding::FUN_00604e69(EEComplexUnit *unit)
{
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00625904(unit);
    EEUCBuilding::FUN_00604e69(unit);
}

void EEUCNavalBuilding::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

// The linker keeps one of all the functions with the same code: these are others' too
// Where the mouse is on the water
void EEUCNavalBuilding::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);

    line.SetStart(point);
    line.SolveForZ(0.0f, at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

EEUnit *EEUCNavalBuilding::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCNavalBuilding::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

bool EEUCNavalBuilding::Slot54()
{
    return false;
}
