#include "EEUCNavalCitizen.h"

#include "../lle/GE3DLine.h"
#include "../lle/GEBoundingBox.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"

void EEUCNavalCitizen::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
{
    std::vector<GE3DPoint> points;
    S32 count = path->size();
    S32 step = URound(GetInnerCollisionSphere());

    if (isSmoothed == true) {
        points.reserve(path->size());
        if (step <= 0)
            step = 1;
        for (S32 i = 0; i < count; i++) {
            if (i == count - 1 || i == 0 || i % step == 0)
                points.push_back((*path)[i]);
        }
        *path = points;
    }
}

void EEUCNavalCitizen::FUN_0061ad41(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateDying:
        EEUCBasicCitizen::FUN_0061ad41(unit);
        break;
    default:
        EEUCBasicCitizen::FUN_0061ad41(unit);
        break;
    }
}

S32 EEUCNavalCitizen::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GEBoundingBox box;
    GEBoundingBox placed;
    GETransformation place(true);
    GEPhysicalModel *shown = &unit->mModel;
    GEModel *model = shown->GetModel();
    S32 result = 0;

    switch (trigger) {
    case kTriggerDyingAnimationFinished: {
        // when all of it is under water
        unit->FUN_00616b0c(location);
        shown->GetLocation().Apply(model->GetInternalTransform(shown->GetFrame()), place);
        float scale = shown->GetScale();
        place.Scale(scale, scale, scale);
        place.SetPosition(location);
        box = model->GetBoundingBox(unit->mModel.GetFrame());
        box.Transform(place, placed);
        if (placed.GetTopRightBack().GetZ() < 0.0f)
            result = 1;
        break;
    }
    default:
        result = EEUCBasicCitizen::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCNavalCitizen::FUN_00604e69(EEComplexUnit *unit)
{
    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    FUN_00625842(unit);
    FUN_0062462b(unit);
    FUN_00625904(unit);
    if (unit->GetState() == kStateUnitRotting) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
    }
    EEUCBasicCitizen::FUN_00604e69(unit);
}

// The linker keeps one of all the functions with the same code: these are others' too
void EEUCNavalCitizen::FUN_00608392(GE3DPoint &point)
{
    if (point.GetZ() < 0.0f)
        point.SetZ(0.0f);
}

// Where the mouse is on the water
void EEUCNavalCitizen::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);

    line.SetStart(point);
    line.SolveForZ(0.0f, at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

EEUnit *EEUCNavalCitizen::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCNavalCitizen::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}
