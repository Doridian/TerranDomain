#include "EEUCSeaAnimal.h"

#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const U32 kUnitDolphin = 661;               // it jumps
const float kHighest = -0.6f;
const float kJumping = -0.1f;

void EEUCSeaAnimal::FUN_00608392(GE3DPoint &point)
{
    EEUCSubmergedNaval::FUN_00608392(point);
}

void EEUCSeaAnimal::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    EEUCSubmergedNaval::FUN_0060839e(point, x, y);
}

// It swims up and down on its way
void EEUCSeaAnimal::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool)
{
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    float height = ((EEComplexUnit *)unit)->mModel.GetLocation().GetZ();
    float way;
    float target;
    bool isSurfacing = true;

    for (S32 i = path->size() - 1; i >= 0; i--) {
        float ground = mesh.GetMeshZ((*path)[i].GetX(), (*path)[i].GetY());
        if (mIndex != kUnitDolphin || i == 0 || isSurfacing || gPhysicsThread->mRandom.Generate() >= 0.35f) {
            target = gPhysicsThread->FUN_005531a8(0.1f, 0.81f) * ground;
            if (kHighest < target)
                target = kHighest;
        } else {
            isSurfacing = true;
            target = gPhysicsThread->FUN_005531a8(0.45f, 0.85f) * ground;
        }
        if (isSurfacing)
            isSurfacing = false;
        way = UMAbs(height - target);
        if (mIndex == kUnitDolphin) {
            float step = gPhysicsThread->FUN_005531a8(0.2f, 1.2f);
            if (height < target)
                height = height + step;
            else
                height = height - step;
            way = UMAbs(way - step);
            if (kJumping < height)
                height = kJumping;
        } else {
            float step = gPhysicsThread->FUN_005531a8(0.2f, 0.48f);
            if (height < target)
                height = height + step;
            else
                height = height - step;
            way = UMAbs(way - step);
            if (kHighest < height)
                height = kHighest;
        }
        if (height <= ground + 0.09f)
            height = ground + 0.09f;
        (*path)[i].SetZ(height);
    }
}

void EEUCSeaAnimal::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCSubmergedNaval::FUN_00604e69(unit);
}

void EEUCSeaAnimal::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}
