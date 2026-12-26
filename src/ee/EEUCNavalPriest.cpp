#include "EEUCNavalPriest.h"

#include "../lle/GEBoundingBox.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEPhysicsModel.h"
#include "UnitAIWords.h"

EEUCNavalPriest::EEUCNavalPriest(DbObjectRow &row)
    : EEUCBasicPriest(row, EEPhysicsModel::Get(kPhysicsModelNaval))
{
}

void EEUCNavalPriest::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
{
    std::vector<GE3DPoint> points;
    S32 count = path->size();
    S32 step = URound(GetInnerCollisionSphere());

    if (isSmoothed == true) {
        points.reserve(path->size());
        for (S32 i = 0; i < count; i++) {
            if (i == count - 1 || i == 0 || i % step == 0)
                points.push_back((*path)[i]);
        }
        *path = points;
    }
}

S32 EEUCNavalPriest::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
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
        result = EEUCBasicPriest::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCNavalPriest::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCBasicPriest::FUN_00604e69(unit);
}

// The linker keeps one of all the functions with the same code: these are others' too
EEUnit *EEUCNavalPriest::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCNavalPriest::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}
