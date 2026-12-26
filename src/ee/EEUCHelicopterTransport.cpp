#define U2DPOINT_INLINE
#include "EEUCHelicopterTransport.h"

#include "../lle/GETransformation.h"
#include "../lle/SESoundManager.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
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

const float kHighest = 12.0f;

// dbterraintype's rows
const U32 kTerrainWater = 1;
const U32 kTerrain9 = 9;                    // nothing gets there

// It comes to them
void EEUCHelicopterTransport::FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container,
                                            U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt)
{
    U2DPoint<S32> from(container->mTileX, container->mTileY);

    FUN_00608d6b(units, from, containerAt);
    *unitsAt = *containerAt;
}

// How high it flies on its way to a place: over all that's between
float EEUCHelicopterTransport::FUN_00605655(EEComplexUnit *unit, GE3DPoint &point)
{
    std::vector<U2DPoint<S32> > tiles;
    float height = point.GetZ();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float lowest = mField_1d4;
    GE3DPoint from;
    unit->mModel.GetLocation().GetPosition(from);
    std::vector<U2DPoint<S32> >::iterator i;

    FUN_0063379d(UMFloor(from.GetX()), UMFloor(from.GetY()), UMFloor(point.GetX()), UMFloor(point.GetY()), tiles, true,
                 false);
    for (i = tiles.begin(); i != tiles.end(); ++i) {
        U32 x = i->GetX();
        U32 y = i->GetY();
        if (map->GetTile(x, y) != NULL) {
            GETerrainMesh &mesh = map->GetTerrainMesh();
            float ground;
            ground = mesh.GetZ(x, y) + lowest;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y) + lowest;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x, y + 1) + lowest;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y + 1) + lowest;
            if (ground > height)
                height = ground;
        }
    }
    if (height > kHighest)
        height = kHighest;
    return height;
}

void EEUCHelicopterTransport::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    EEUnitClass::FUN_0061e737(unit, sound, volume, pan, pitch);
    FUN_0062d22b(unit, sound, volume, pan, pitch);
}

bool EEUCHelicopterTransport::FUN_00601e40(EEUnit *container, EEUnit *unit)
{
    return true;
}

bool EEUCHelicopterTransport::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    bool result = false;

    if (tile != NULL) {
        if (tile->mTerrainType != kTerrainWater && tile->mTerrainType != kTerrain9
            && EEUCTransport::FUN_0060a15b(container, x, y))
            result = true;
        else
            result = false;
    }
    return result;
}

bool EEUCHelicopterTransport::FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle,
                                           GE3DPoint &location)
{
    return EEUCTransport::FUN_0060a00f(unit, container, middle, location);
}

void EEUCHelicopterTransport::FUN_0061ad41(EEComplexUnit *unit)
{
    float volume;
    float pan;
    float pitch;
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    EEUnitGoal *goal = unit->mCurrentGoal;
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    switch (unit->GetState()) {
    case kStateStop:
        unit->SetPhysicsAction(4);
        unit->FUN_005efd6d(13, -1, false);
        break;
    case kStatePrepareToMove:
        unit->SetPhysicsAction(6);
        unit->FUN_005e9770();
        goal->FUN_006283f8(unit, location);
        if (goal->mKind == kGoalExplore)
            location.SetZ(mField_1d4);
        FUN_00621277(unit, from, location, false);
        unit->FUN_005efd6d(13, -1, false);
        break;
    case kStateDying: {
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->FUN_005efd6d(13, -1, false);
        unit->FUN_005e9770();
        break;
    }
    case kStateIdle:
        EEUnitClass::FUN_0061ad41(unit);
        unit->FUN_005efd6d(13, -1, false);
        break;
    case kStateResourcesRotting:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCHelicopterTransport::FUN_0062113b(EEComplexUnit *unit)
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

S32 EEUCHelicopterTransport::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;

    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        isTrue = unit->mModel.GetLocation().GetZ() < unit->GetTile()->GetHeight();
        break;
    case kTriggerMovePreparationComplete:
        isTrue = (S32)unit->mWaypoints.size() > 0;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

S32 EEUCHelicopterTransport::FUN_0062462b(EEComplexUnit *unit)
{
    return EEUnitClass::FUN_0062462b(unit);
}

void EEUCHelicopterTransport::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCTransport::FUN_00604e69(unit);
    unit->FUN_005fe930();
}

void EEUCHelicopterTransport::FUN_00606844(EEComplexUnit *unit)
{
}

void EEUCHelicopterTransport::FUN_00621259(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(complexUnit, tile->mFirstUnit);
}

void EEUCHelicopterTransport::FUN_006225d3(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->FUN_00519fc1(complexUnit);
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCHelicopterTransport::Slot10()
{
    return true;
}
