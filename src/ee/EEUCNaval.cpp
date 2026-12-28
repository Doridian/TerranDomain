#include "EEUCNaval.h"

#include "../lle/GEBoundingBox.h"
#include "../lle/GE3DLine.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "../lle/SESoundManager.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

const float kLeastDistance = 0.05f;         // it's there when it has no farther to go
const U32 kUnitFish = 315;
const S32 kHitPointTime = 4000;             // ms until what rots of it is one less

EEUnit *EEUCNaval::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

void EEUCNaval::FUN_0061ad41(EEComplexUnit *unit)
{
    float volume;
    float pan;
    float pitch;

    switch (unit->GetState()) {
    case kStateDying: {
        if (mField_24c != NULL)
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_24c, 0, 0, 0, 0);
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->mAngularVelocity.Set(0.0f, 0.0f, 0.0f);
        unit->FUN_0054a55b(0.0f);
        unit->FUN_005efd6d(4, -1, false);
        unit->FUN_005e9770();
        break;
    }
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCNaval::FUN_0062113b(EEComplexUnit *unit)
{
    GETransformation location(unit->mModel.GetLocation());

    EEUnitClass::FUN_0062113b(unit);
    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    unit->FUN_005f043b(location, true);
    unit->SetResource(mField_198);
    if (unit->mResource != 0)
        unit->SetResourceAmount(mField_19c);
}

void EEUCNaval::FUN_00621259(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(complexUnit, tile->mFirstUnit);
}

bool EEUCNaval::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    bool result = false;

    if (unit->mCollisionState != 8 && distance > kLeastDistance) {
        U32 count = unit->mWaypoints.size();
        unit->FUN_005ec69d(location);
        location.SetZ(0.0f);
        if (unit->GetTileX() == UMFloor(location.GetX()) && unit->GetTileY() == UMFloor(location.GetY())) {
            // a big one that has farther to go needn't be there exactly
            if (count > 1 || unit->mUnknown244 >= 2.0f
                || unit->FUN_005f3473(0).size() > 1 && unit->mCurrentGoal != NULL
                       && unit->mCurrentGoal->mKind == kGoalLocation) {
                if (unit->mUnknown244 >= distance)
                    result = true;
                else
                    result = false;
            }
        }
    } else
        result = true;
    return result;
}

void EEUCNaval::FUN_006225d3(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->FUN_00519fc1(complexUnit);
}

S32 EEUCNaval::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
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
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCNaval::FUN_006067a4(EEComplexUnit *unit)
{
    unit->FUN_005fe930();
    switch (unit->GetState()) {
    case kStateResourcesRotting: {
        S32 passed = gPhysicsThread->mTickMilliseconds + unit->mRottingAwayTime;
        if (passed > kHitPointTime) {
            S32 amount = unit->mResourceAmount - passed / kHitPointTime;
            if (amount < 0)
                amount = 0;
            unit->SetResourceAmount(amount);
            passed = passed % kHitPointTime;
        }
        unit->SetRottingAwayTime(passed);
        break;
    }
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
}

void EEUCNaval::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

void EEUCNaval::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    if (mIndex == kUnitFish) {
        FUN_006067a4(unit);
        return;
    }
    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap) {
        mPhysicsModel->FUN_00549f82(unit);
        unit->FUN_0060086a();
    }
    unit->FUN_005fe930();
    FUN_00606844(unit);
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
    FUN_006048ab(unit);
}

// Where the mouse is on the water
void EEUCNaval::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);

    line.SetStart(point);
    line.SolveForZ(0.0f, at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

EEUnit *EEUCNaval::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

void EEUCNaval::FUN_00608392(GE3DPoint &point)
{
    if (point.GetZ() < 0.0f)
        point.SetZ(0.0f);
}

void EEUCNaval::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
{
    FUN_006291a0(unit, path, isSmoothed);
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCNaval::Slot10()
{
    return true;
}
