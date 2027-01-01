#include "EEAMiniMap.h"

#include "../lle/GE3DLine.h"
#include "../lle/GERectangle.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../../port/Comforts.h"
#include "../common/Look.h"
#endif

GETransformation EEAMiniMap::DAT_008cf4a0;

void EEAMiniMap::FUN_0040164c()
{
    switch (mKind) {
    case kLook:
        FUN_0040373e();
        break;
    case kOrder:
        FUN_00403542();
        break;
    }
}

void EEAMiniMap::FUN_00403542()
{
    GE2DPoint center;
    NEMessage *message = NULL;
    GE2DPoint point;
    GE3DPoint outside;
    GERectangle rectangle;
    bool isQueued = mIsQueued;
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    bool isNotForced = mIsNotForced;
    S32 x;
    S32 y;

    selection->FUN_005f6377(rectangle);
    rectangle.GetCenter(center);
    DAT_008cf4a0.Apply(mPoint, point);
    x = (S32)point.GetX();
    y = (S32)point.GetY();
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) == NULL) {
        outside.SetX(point.GetX());
        outside.SetY(point.GetY());
        outside.SetZ(0.0f);
        EEWorld::DAT_00918300.GetMap()->GetClosestTile(outside, x, y);
    }
    KEPT wayX = -(point.GetX() - center.GetX());
    KEPT wayY = point.GetY() - center.GetY();
    float yaw = UMArcTan2(wayX, wayY);
    U32 count = selection->FUN_0055d82a();
    if (selection->FUN_005f65eb(2) == count && selection->mUnknown38 == 0x10) {
        message = new EEMSetRallyGoal(selection->FUN_004039d7()->GetUnitID(), GE2DPoint(x + 0.5f, y + 0.5f), kNoUnit,
                                      isQueued);
        DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
#ifdef PORT
        ComfortsSetRallyOfOthers(*selection->FUN_004039d7(), GE2DPoint(x + 0.5f, y + 0.5f), kNoUnit, isQueued);
#endif
    } else {
        message = new EEMPathTo(x + 0.5f, y + 0.5f, !isNotForced, true, yaw, isQueued, false);
        DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
    }
}

void EEAMiniMap::FUN_0040373e()
{
    GE2DPoint point;
    GE3DPoint location;
    GE3DPoint outside;
    GE3DLine line;
    float at;
    S32 x;
    S32 y;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    DAT_008cf4a0.Apply(mPoint, point);
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(point.GetX()), UMFloor(point.GetY())) == NULL) {
        outside = GE3DPoint(point.GetX(), point.GetY(), 0.0f);
        EEWorld::DAT_00918300.GetMap()->GetClosestTile(outside, x, y);
        point.SetX((KEPT)x);
        point.SetY((KEPT)y);
    }
    location.SetX(point.GetX() + 0.5f);
    location.SetY(point.GetY() + 0.5f);
    location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(point.GetX(), point.GetY()));
    if (map != NULL) {
        if (map->GetTerrainMesh().GetLeftPlane().IsPointOnOrBelowPlane(location)) {
            line.Define(location, map->GetTerrainMesh().GetLeftPlane().GetNormal());
            if (line.Intersects(map->GetTerrainMesh().GetLeftPlane(), at))
                line.GetPointAt(at, location);
        } else if (map->GetTerrainMesh().GetRightPlane().IsPointOnOrBelowPlane(location)) {
            line.Define(location, map->GetTerrainMesh().GetRightPlane().GetNormal());
            if (line.Intersects(map->GetTerrainMesh().GetRightPlane(), at))
                line.GetPointAt(at, location);
        }
        if (map->GetTerrainMesh().GetFrontPlane().IsPointOnOrBelowPlane(location)) {
            line.Define(location, map->GetTerrainMesh().GetFrontPlane().GetNormal());
            if (line.Intersects(map->GetTerrainMesh().GetFrontPlane(), at))
                line.GetPointAt(at, location);
        } else if (map->GetTerrainMesh().GetBackPlane().IsPointOnOrBelowPlane(location)) {
            line.Define(location, map->GetTerrainMesh().GetBackPlane().GetNormal());
            if (line.Intersects(map->GetTerrainMesh().GetBackPlane(), at))
                line.GetPointAt(at, location);
        }
    }
    EEWorld::DAT_00918300.GetCamera().FUN_0051ec85(location, false, true);
    EEWorld::DAT_00918300.GetCamera().FUN_0051f2f3(EEWorld::DAT_00918300.GetCamera().GetZoom());
    EEWorld::DAT_00918300.GetCamera().FUN_0051ee1d();
}
