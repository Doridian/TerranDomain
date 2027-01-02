#include "EEUCSpaceship.h"

#include "../ee/EEAIContinent.h"
#include "../ee/EEAIContinentManager.h"
#include "../ee/EEAirTrafficControl.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEMap.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EESoundObject.h"
#include "../ee/EEUnitGoal.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitFunctions.h"
#include "../lle/GE3DLine.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"

static const S32 kNoAnimation = 13;
static const S32 kAnimationDeath = 4;
static const float kNoFacing = -10000.0f;

// It explodes: nothing in space falls or sinks
static void Explode(EEUnitClass *unitClass, EEComplexUnit *unit, S32 animation)
{
    EESoundObject *sound = unit->mUpgrade->mField_164;
    if (sound != NULL) {
        float volume;
        float pan;
        float pitch;
        unitClass->FUN_0061e737(unit, sound, &volume, &pan, &pitch);
        gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
    }
    if (unitClass->GetField_24c() != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, unitClass->GetField_24c(), NULL, 0, 0, 0);
    unit->SetPhysicsAction(2);
    unit->FUN_005efd6d(animation, -1, false);
    unit->FUN_005e9770();
}

void EEUCSpaceship::FUN_0061ad41(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateIdle:
        EEUnitClass::FUN_0061ad41(unit);
        unit->FUN_005efd6d(kNoAnimation, -1, false);
        break;
    case kStateDying:
        Explode(this, unit, kNoAnimation);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

S32 EEUCSpaceship::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        return 1;
    case kTriggerMovePreparationComplete:
        return !unit->mWaypoints.empty();
    default:
        return EEUnitClass::FUN_0061b677(unit, trigger);
    }
}

void EEUCSpaceship::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap) {
        mPhysicsModel->FUN_00549f82(unit);
        unit->FUN_0060086a();
    }
    unit->FUN_005fe930();
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    unit->RechargePower();
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        unit->SetRottingAwayTime(left < 0 ? 0 : left);
        break;
    }
    }
    if (REGENERATION(unit, this) != 0)
        FUN_00625b47(unit);
    FUN_006048ab(unit);
}

void EEUCSpaceBuilding::FUN_00608392(GE3DPoint &point)
{
    point.SetZ(mField_1d4);
}

void EEUCSpaceBuilding::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);

    line.SetStart(point);
    line.SolveForZ(mField_1d4, at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

EEUnit *EEUCSpaceBuilding::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, mField_1d4);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCSpaceBuilding::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetZ(mField_1d4);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

KEPT EEUCSpaceTransport::FUN_00605655(EEComplexUnit *unit, GE3DPoint &point)
{
    return EEUCHelicopter::GetHeightFor(unit, point, mField_1d4);
}

void EEUCSpaceTransport::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    EEUnitClass::FUN_0061e737(unit, sound, volume, pan, pitch);
    FUN_0062d22b(unit, sound, volume, pan, pitch);
}

void EEUCSpaceTransport::FUN_0062113b(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GETransformation place(unit->mModel.GetLocation());

    EEUCTransport::FUN_0062113b(unit);
    place.GetPosition(location);
    float height = FUN_00605655(unit, location);
    place.SetZ(height);
    unit->FUN_005f043b(place, true);
    unit->SetCruiseAltitude(height);
}

S32 EEUCSpaceTransport::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        return 1;
    case kTriggerMovePreparationComplete:
        return !unit->mWaypoints.empty();
    default:
        return EEUnitClass::FUN_0061b677(unit, trigger);
    }
}

bool EEUCSpaceTransport::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    if (tile == NULL || tile->mTerrainType == kTerrainDeepWater || tile->mTerrainType == kTerrainCliff
        || tile->mTerrainType == kTerrainSpace)
        return false;
    EEAIContinent *from = DAT_00917bc8.FUN_0041c537(container->GetTileX(), container->GetTileY());
    EEAIContinent *to = DAT_00917bc8.FUN_0041c537(x, y);
    if (from == NULL || to == NULL || !EEUCTransport::FUN_0060a15b(container, x, y))
        return false;
    if (from->mKind == kContinentLand)
        return FUN_00607751(from->GetNumber(), to->GetNumber());
    if (from->mKind == kContinentSpace)
        return DAT_00917bc8.IsConnected(from, to);
    return true;
}

void EEUCPlanetSpaceship::FUN_0061ad41(EEComplexUnit *unit)
{
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());

    switch (unit->GetState()) {
    case kStateCircle:
        unit->SetPhysicsAction(0);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        if (!unit->mWaypoints.empty())
            unit->FUN_005e9770();
        unit->SetPhysicsOrder(gPhysicsThread->FUN_004446a5() < 0.5f ? 0 : 1);
        unit->SetCruiseAltitude(FUN_00605655(unit, from));
        unit->mUnknown214 = kNoFacing;
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind != kGoalExplore)
            unit->FUN_005eae25(0);
        break;
    case kStateHoldingPattern: {
        EEAirTrafficControl *control = unit->GetPlayer()->GetAirTrafficControl(mField_344);
        unit->SetPhysicsAction(3);
        if (unit->mUnknown1d4 == NULL) {
            if (control->FUN_005fe9c0() > 0)
                unit->FUN_005f0755(control->FUN_005fe9ae(0));
            else
                unit->FUN_00616c31(true, false, false);
            if (unit->mUnknown1d4 == NULL)
                break;
        }
        unit->FUN_005e9770();
        GE3DPoint location(unit->mUnknown1d4->GetTileX() + 1.5f, unit->mUnknown1d4->GetTileY() + 1.5f, mField_1d4);
        FUN_00621277(unit, from, location, true);
        unit->SetUnknown335(false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    }
    case kStateCircleAirtrafficController:
        unit->SetPhysicsAction(3);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        break;
    case kStateDying:
        Explode(this, unit, kAnimationDeath);
        break;
    default:
        EEUCAirplane::FUN_0061ad41(unit);
        break;
    }
}

void EEUCBuildingPriest::FUN_0061ad41(EEComplexUnit *unit)
{
    U32 state = unit->GetState();

    if (state == kStateSearchForSecondaryTarget || state == kStateTrackEnemyUnit || state == kStateDying
        || state == kStateResourcesRotting || state == 8000 || (state >= 13000 && state <= 13002))
        EEUCBuilding::FUN_0061ad41(unit);
    else
        EEUCBuildingAsPriest::FUN_0061ad41(unit);
}

S32 EEUCBuildingPriest::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    switch (trigger) {
    case kTriggerEnemyUnitConverted:
    case kTriggerGoalIsConversion:
    case kTriggerConvertGoalStillValid:
    case kTriggerHasEnoughManaForConversion:
    case kTriggerAttackerIsLegalConversionTarget:
        return EEUCBuildingAsPriest::FUN_0061b677(unit, trigger);
    default:
        return EEUCBuilding::FUN_0061b677(unit, trigger);
    }
}

void EEUCBuildingPriest::FUN_00604e69(EEComplexUnit *unit)
{
    if (!unit->FUN_005f3487() || unit->mHitPoints <= 0 || unit->mCurrentPhysicsAction == 2)
        EEUCBuildingAsPriest::FUN_00604e69(unit);
}
