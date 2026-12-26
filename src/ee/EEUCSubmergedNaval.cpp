#include "EEUCSubmergedNaval.h"

#include "../lle/GEBoundingBox.h"
#include "../lle/GE3DLine.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/SESoundManager.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EESoundObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

const float kLeastDistance = 0.05f;         // it's there when it has no farther to go

// Not under the ground
void EEUCSubmergedNaval::FUN_00608392(GE3DPoint &point)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float ground = map->GetTerrainMesh().GetMeshZ(point.GetX(), point.GetY());

    if (ground >= point.GetZ())
        point.SetZ(ground);
}

// Where the mouse is on what's as deep as it is, or on the ground if that's higher
void EEUCSubmergedNaval::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float height = -mField_1d4;
    line.SetStart(point);
    line.SolveForZ(height, at, location);
    map->FUN_004c0201(location, ground);
    if (ground.GetZ() > height)
        line.SolveForZ(ground.GetZ(), at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

EEUnit *EEUCSubmergedNaval::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading,
                                         EEUnit *after)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GETransformation place(transformation);

    place.GetPosition(location);
    FUN_00608392(location);
    place.SetPosition(location);
    EEUnit *unit = EEUnitClass::FUN_0061eb9d(place, player, isPreloading, after);
    FUN_0062a476(unit->mComplexUnit, location);
    unit->mComplexUnit->FUN_005f033a(location, true);
    return unit;
}

EEUnit *EEUCSubmergedNaval::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GETransformation place(true);

    location.SetXYZ(x, y, EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(x, y));
    FUN_00608392(location);
    place.SetPosition(location);
    place.SetOrientationYPR(kPi, 0.0f, 0.0f);
    place.SetElement(3, 0, 0.0f);
    place.SetElement(3, 1, 0.0f);
    place.SetElement(3, 2, 0.0f);
    place.SetElement(3, 3, 1.0f);
    EEUnit *unit = EEUnitClass::FUN_0061eb9d(place, player, isPreloading, after);
    FUN_0062a476(unit->mComplexUnit, location);
    unit->mComplexUnit->FUN_005f033a(location, true);
    return unit;
}

void EEUCSubmergedNaval::FUN_0061ad41(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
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

void EEUCSubmergedNaval::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
}

void EEUCSubmergedNaval::FUN_00621259(EEUnit *unit)
{
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(complexUnit, tile->mFirstUnit);
}

bool EEUCSubmergedNaval::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    if (unit->mCollisionState == 8)
        return true;
    U32 count = unit->mWaypoints.size();
    unit->FUN_005ec69d(location);
    if (unit->GetTileX() == UMFloor(location.GetX()) && unit->GetTileY() == UMFloor(location.GetY())
        && (count > 1
            || unit->FUN_005f3473(0).size() > 1 && unit->mCurrentGoal != NULL
                   && unit->mCurrentGoal->mKind == kGoalLocation)) {
        if (unit->mUnknown244 >= distance)
            return true;
        else
            return false;
    } else if (distance <= kLeastDistance)
        return true;
    else
        return false;
}

void EEUCSubmergedNaval::FUN_006225d3(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->FUN_00519fc1(complexUnit);
}

S32 EEUCSubmergedNaval::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    S32 result = 0;

    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        unit->FUN_00616b0c(location);
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
        if (location.GetZ() < ground.GetZ())
            result = 1;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCSubmergedNaval::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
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

void EEUCSubmergedNaval::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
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

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCSubmergedNaval::Slot10()
{
    return true;
}

S32 EEUCSubmergedNaval::FUN_0062462b(EEComplexUnit *unit)
{
    return EEUnitClass::FUN_0062462b(unit);
}
