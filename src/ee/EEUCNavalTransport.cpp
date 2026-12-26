#define U2DPOINT_INLINE

#include "EEUCNavalTransport.h"

#include "../lle/GE3DLine.h"
#include "../lle/GEBoundingBox.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEGoalQueueContainer.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

// dbterraintype's rows
const U32 kTerrainWater = 1;
const U32 kTerrain9 = 9;                    // nothing gets there

const float kLeastDistance = 0.05f;         // it's there when it has no farther to go

void EEUCNavalTransport::FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt,
                                      U2DPoint<S32> *unitsAt)
{
    U2DPoint<S32> nearest(0, 0);
    U2DPoint<S32> from(container->mTileX, container->mTileY);
    U16 area = DAT_00917bc8.FUN_00412f4c((*units->begin())->GetTileX(), (*units->begin())->GetTileY());
    U16 containersArea = DAT_00917bc8.FUN_00412f4c(container->GetTileX(), container->GetTileY());

    FUN_00608d6b(units, from, &nearest);
    if (area == containersArea)
        EEUCTransport::FUN_00608e30(units, container, containerAt, unitsAt);
    else {
        FUN_00609869(container, container->GetTilePoint(), (*units->begin())->GetTilePoint(),
                     container->GetTilePoint(), true, *containerAt);
        from.SetXY(containerAt->GetX(), containerAt->GetY());
        FUN_00609523(container, from, (*units->begin())->GetTilePoint(), *unitsAt);
    }
    FUN_00608e7f(container, *units->begin(), *containerAt, *unitsAt);
}

void EEUCNavalTransport::FUN_00608e52(EEUnit *container, const U2DPoint<S32> *toward, U2DPoint<S32> *containerAt,
                                      U2DPoint<S32> *unitsAt, U2DPoint<S32> *place)
{
    std::vector<EEUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    float most = GetField_3a8() * GetField_3a8();
    EEComplexUnit *transport = (EEComplexUnit *)container;

    FUN_00609869(container, container->GetTilePoint(), *toward, *toward, true, *containerAt);
    FUN_00609523(container, *containerAt, *toward, *unitsAt);
    if (containerAt->FUN_0041210d(*toward) < most
        && FUN_006092f3(NULL, transport->GetPassenger(0), containerAt, unitsAt, toward)) {
        if (FUN_006092f3(NULL, transport->GetPassenger(0), containerAt, unitsAt, toward))
            *place = *toward;
        else
            *place = *unitsAt;
    } else {
        // as far on the way there as they get out
        FUN_0063379d(unitsAt->GetX(), unitsAt->GetY(), toward->GetX(), toward->GetY(), tiles, true, false);
        std::vector<U2DPoint<S32> >::iterator i;
        for (i = tiles.begin(); i != tiles.end(); ++i) {
            float distance = containerAt->FUN_0041210d(*i);
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(*i);
            if (&*i == NULL || distance > most || FUN_00629759(container->GetPlayer(), GetIndex(), tile, false, units)
                || !FUN_006092f3(NULL, transport->GetPassenger(0), containerAt, unitsAt, &*i))
                break;
        }
        if (i != tiles.begin() && tiles.size() > 0)
            --i;
        if (i != tiles.end())
            *place = *i;
        else
            *place = *unitsAt;
    }
}

bool EEUCNavalTransport::FUN_00609095(EEUnit *container, EEUnit *unit)
{
    bool result = false;

    if (container->GetTileX() != kOffTheMap && unit->GetTileX() != kOffTheMap) {
        U16 from = DAT_00917bc8.FUN_00412f4c(container->GetTileX(), container->GetTileY());
        U16 to = DAT_00917bc8.FUN_00412f4c(unit->GetTileX(), unit->GetTileY());
        if (EEUCTransport::FUN_00609095(container, unit) && FUN_00607751(from, to))
            result = true;
        else
            result = false;
    }
    return result;
}

bool EEUCNavalTransport::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    bool result = false;

    if (tile != NULL) {
        if (tile->mTerrainType == kTerrainWater || tile->mTerrainType == kTerrain9)
            return false;
        else {
            EEAIContinent *from = DAT_00917bc8.FUN_0041c537(container->GetTileX(), container->GetTileY());
            EEAIContinent *to = DAT_00917bc8.FUN_0041c537(x, y);
            if (from == NULL || to == NULL)
                return false;
            result = EEUCTransport::FUN_0060a15b(container, x, y);
            if (result) {
                if (from->mKind == 1)
                    result = FUN_00607751(from->GetNumber(), to->GetNumber());
                else if (from->mKind == 2)
                    result = DAT_00917bc8.IsConnected(from, to);
            }
        }
    }
    return result;
}

// Straight, or over one other
bool EEUCNavalTransport::FUN_00607751(U16 from, U16 to)
{
    std::vector<U16> continents;
    bool result = from == to;

    if (!result && from != 0 && to != 0) {
        DAT_00917bc8.FUN_0042559f(continents, from);
        for (S32 i = continents.size() - 1; i >= 0 && !result; i--) {
            EEAIContinent *continent = DAT_00917bc8.GetContinent(continents[i]);
            if (continent != NULL
                && (continents[i] == to
                    || continent->mKind != 3
                           && DAT_00917bc8.IsConnected(to, continents[i])))
                result = true;
            else
                result = false;
        }
    }
    return result;
}

bool EEUCNavalTransport::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    bool result = false;

    if (unit->mCollisionState != 8) {
        U32 count = unit->mWaypoints.size();
        unit->FUN_005ec69d(location);
        if (unit->GetTileX() == UMFloor(location.GetX()) && unit->GetTileY() == UMFloor(location.GetY())
            && (count > 1
                || unit->FUN_005f3473(0).size() > 1 && unit->mCurrentGoal != NULL
                       && unit->mCurrentGoal->mKind == kGoalLocation)) {
            if (unit->mUnknown244 >= distance)
                result = true;
            else
                result = false;
        } else if (distance <= kLeastDistance)
            result = true;
    } else
        result = true;
    return result;
}

bool EEUCNavalTransport::FUN_00601e40(EEUnit *container, EEUnit *unit)
{
    return true;
}

bool EEUCNavalTransport::FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle,
                                      GE3DPoint &location)
{
    return EEUCTransport::FUN_0060a00f(unit, container, middle, location);
}

void EEUCNavalTransport::FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y)
{
    EEUCTransport::FUN_0060a2ed(container, x, y);
}

void EEUCNavalTransport::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCTransport::FUN_00604e69(unit);
}

// The linker keeps one of all the functions with the same code: these are others' too
void EEUCNavalTransport::FUN_00608392(GE3DPoint &point)
{
    if (point.GetZ() < 0.0f)
        point.SetZ(0.0f);
}

// Where the mouse is on the water
void EEUCNavalTransport::FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y)
{
    float at;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DLine line(EEWorld::DAT_00918300.mUnknown5c);

    line.SetStart(point);
    line.SolveForZ(0.0f, at, location);
    *x = UMFloor(location.GetX());
    *y = UMFloor(location.GetY());
}

void EEUCNavalTransport::FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
{
    FUN_006291a0(unit, path, isSmoothed);
}

EEUnit *EEUCNavalTransport::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location;

    location.SetPosition(x, y, 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCNavalTransport::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location(transformation);

    location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

void EEUCNavalTransport::FUN_00621259(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(complexUnit, tile->mFirstUnit);
}

void EEUCNavalTransport::FUN_006225d3(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->FUN_00519fc1(complexUnit);
}

S32 EEUCNavalTransport::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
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
