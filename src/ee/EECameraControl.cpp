#include "EECameraControl.h"

#include "../lle/GE2DPoint.h"
#include "../lle/GEModel.h"
#include "../lle/GERectangle.h"
#include "../lle/GEViewport.h"
#include "../lle/UFloat.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../common/Look.h"
#endif

const float EECameraControl::DAT_0082c6ac = 800.0f;
const float EECameraControl::DAT_0082c6b0 = 0.785398185f;
const float EECameraControl::DAT_0082c6b4 = -0.523598790f;
const float EECameraControl::DAT_0082c6b8 = -40.0f;
const float EECameraControl::DAT_0082c6bc = -5.0f;
const float EECameraControl::DAT_0082c6c0 = -48.0f;
const float EECameraControl::DAT_0082c6c4 = 2.5f;
const float EECameraControl::DAT_0082c6c8 = 15.0f;
const float EECameraControl::DAT_0082c6cc = 15.0f;
const float EECameraControl::DAT_0082c6d0 = 0.1f;
const float EECameraControl::DAT_0082c6d4 = 0.4f;
const float EECameraControl::DAT_0082c6d8 = 10.0f;
const float EECameraControl::DAT_0082c6dc = 0.0174532924f;
const float EECameraControl::DAT_0082c6e0 = 0.785398185f;
const float EECameraControl::DAT_0082c6e4 = 0.1f;
const float EECameraControl::DAT_0082c6e8 = 0.0f;
const float EECameraControl::DAT_0082c6ec = -5.0f;
const float EECameraControl::DAT_0082c6f0 = 10.0f;
const float EECameraControl::DAT_0082c6f4 = 0.1f;
const float EECameraControl::DAT_0082c6f8 = 85.0f;
const float EECameraControl::DAT_0082c6fc = 85.0f;
const float EECameraControl::DAT_0082c700 = -20.5f;
const float EECameraControl::DAT_0082c704 = 35.0f;
const float EECameraControl::DAT_0082c708 = -42.0f;
const float EECameraControl::DAT_0082c70c = 58.0f;
extern const float DAT_0082c730 = -10000.0f;

float EECameraControl::DAT_0091328c = DAT_0082c6dc * 30.0f;
float EECameraControl::DAT_00913288 = DAT_0082c6dc * -5.0f;
float EECameraControl::DAT_00913284 = DAT_0082c6dc * -35.0f;
float EECameraControl::DAT_00913280 = DAT_0082c6dc * 0.0f;
float EECameraControl::DAT_0091327c = DAT_0082c6dc * -35.0f;
float EECameraControl::DAT_00913278 = DAT_0082c6dc * 25.0f;
float EECameraControl::DAT_00913274 = DAT_0082c6f8 - DAT_0082c6fc;

const float kHalfPi = 1.57079637f;

// (our name)
static inline double LengthSquared(double x, double y, double z)
{
    return x * x + y * y + z * z;
}

EECameraControl::EECameraControl()
{
    mUnknownd0 = NULL;
    mUnknownd4 = NULL;
    mUnknownc4 = GE3DPoint(-10000.0f, 0.0f, 0.0f);
    mWaypoint = -1;
    mMode = kCameraUsual;
    mProgress = 0.0f;
    mIsAtOnce = false;
    mUnknownfd = false;
    mSpeed = 0.0f;
    mIsOnItsWay = false;
    mZoom = 0.5f;
    mWaited = 0.0f;
    mUnknownf0 = 0.0f;
    mUnknownec = 0.0f;
}

EECameraControl::~EECameraControl()
{
}

void EECameraControl::FUN_0051cc0a()
{
    mWaypoints.clear();
    mIsOnItsWay = false;
    mWaited = 0.0f;
}

S32 EECameraControl::FUN_0051cc26(const EECameraWaypoint &waypoint)
{
    if (!mIsOnItsWay) {
        mWaypoints.push_back(waypoint);
        return 0;
    }
    return 5;
}

void EECameraControl::FUN_0051cc45(GETransformation &camera)
{
    GETerrainMesh &mesh = EEWorld::DAT_00918300.mMap->GetTerrainMesh();
    GEVector ahead(0.0f, DAT_00919470.GetFrontClippingDistance() + 1.0f, 0.0f);
    GEVector direction;
    float least = mMode != kCameraClose ? DAT_0082c6d4 : DAT_0082c6d0;
    GE3DPoint point(camera.GetX(), camera.GetY(), camera.GetZ());
    U32 x = UMFloorUnsigned(point.GetX());
    U32 y = UMFloorUnsigned(point.GetY());
    KEPT z = point.GetZ();

    if (mesh.GetIsValidTile(x, y)) {
        float ground = mesh.GetMeshZ(point.GetX(), point.GetY()) + least;
        if (ground > z)
            z = ground;
    } else if (point.GetZ() < least)
        z = least;
    camera.Apply(ahead, direction);
    point += direction;
    x = UMFloorUnsigned(point.GetX());
    y = UMFloorUnsigned(point.GetY());
    if (mesh.GetIsValidTile(x, y)) {
        float ground = mesh.GetMeshZ(point.GetX(), point.GetY());
        if (ground > z)
            z = ground + least;
    }
    if (mUnknownd0 == NULL && mUnknownd4 == NULL && !DAT_0091986c && !mIsOnItsWay && z < DAT_0082c6d4)
        z = DAT_0082c6d4;
    camera.SetZ(z);
}

void EECameraControl::FUN_0051ce31()
{
    GE2DPoint top(DAT_00919470.GetXCenter(), DAT_00919470.GetHalfHeight() + DAT_00919470.GetYCenter());
    GE2DPoint middle(DAT_00919470.GetXCenter(), DAT_00919470.GetYCenter());
    GE2DPoint bottom(DAT_00919470.GetXCenter(), DAT_00919470.GetYCenter() - DAT_00919470.GetHalfHeight());

    float farthest;

    if (!DAT_00918ea8.mValues.mUnknown5b5) {
        farthest = FUN_0051d04a(middle, DAT_0082c6ec, DAT_0082c6f8);
        float distance = FUN_0051d04a(top, DAT_0082c6ec, DAT_0082c6f8);
        if (distance > farthest)
            farthest = distance;
        distance = FUN_0051d04a(bottom, DAT_0082c6ec, DAT_0082c6f8);
        if (distance > farthest)
            farthest = distance;
        if (farthest > DAT_0082c6f8)
            farthest = DAT_0082c6f8;

        float nearest = FUN_0051d04a(middle, DAT_0082c6f0, DAT_0082c6f4);
        distance = FUN_0051d04a(top, DAT_0082c6f0, DAT_0082c6f4);
        if (distance < nearest)
            nearest = distance;
        distance = FUN_0051d04a(bottom, DAT_0082c6f0, DAT_0082c6f4);
        if (distance < nearest)
            nearest = distance;
        if (nearest < DAT_0082c6f4)
            nearest = DAT_0082c6f4;
        if (nearest >= farthest && nearest != farthest)
            nearest = farthest;
        if (DAT_0091986c)
            nearest = DAT_0082c6f4;
        DAT_00919470.SetFrontClippingDistance(nearest);
        if (mMode == kCameraClose || DAT_0091986c || DAT_00918ea8.mValues.mUnknown5a6)
            farthest = DAT_0082c70c;
        else
            farthest = DAT_0082c704;
#ifdef PORT
        if (!DAT_0091986c && !DAT_009128c9)             // neither the editor nor a map's picture
            farthest = LookGetDistance(farthest);
#endif
        DAT_00919470.SetRearClippingDistance(farthest);
    } else {
        float nearest = DAT_0082c6f4;
        farthest = DAT_0082c6f8;
        DAT_00919470.SetFrontClippingDistance(nearest);
        DAT_00919470.SetRearClippingDistance(farthest);
    }
}

KEPT EECameraControl::FUN_0051d04a(const GE2DPoint &screen, float z, float farthest)
{
    GE3DPoint camera;
    GE3DPoint point;
    GE3DLine line;
    GE3DPlane plane;
    GEVector direction;
    float distance = farthest;
    bool isUpwards = true;
    float at;
    float limit;

    EEWorld::DAT_00918300.GetMap()->FUN_00512075(screen, line);
    direction = line.GetDirection();
    direction.Normalize();
    line.SetDirection(direction);
    camera.SetX(DAT_00919470.GetCamera().GetX());
    camera.SetY(DAT_00919470.GetCamera().GetY());
    camera.SetZ(DAT_00919470.GetCamera().GetZ());
    plane.Define(camera, direction);
    line.Intersects(plane, at);
    line.GetPointAt(at, point);
    line.SetStart(point);
    KEPT angle = UMArcCos(-direction.GetZ()) - kHalfPi;
    if (angle < 0.0f) {
        angle = -angle;
        isUpwards = false;
    } else if (angle <= DAT_00913278)
        angle = 0.0f;
    if (angle <= DAT_00913278) {
        at = angle / DAT_00913278;
        limit = DAT_00913274 * at + DAT_0082c6fc;
    } else
        limit = DAT_0082c6f8;
    if (!isUpwards && line.SolveForZ(z, at, point) && at > 0.0f)
        distance = point.DistanceTo(line.GetStart());
    if (distance > limit)
        distance = limit;
    return distance;
}

void EECameraControl::FUN_0051d1f4(const EECameraWaypoint &from, EECameraWaypoint &to)
{
    to = from;
}

void EECameraControl::FUN_0051d29c()
{
    mWaypoint++;
    if (mWaypoint < (S32)mWaypoints.size()) {
        FUN_0051e79c(mWaypoints[mWaypoint]);
        mIsOnItsWay = true;
    } else
        FUN_0051cc0a();
}

void EECameraControl::FUN_0051d2f2(GETransformation &camera, float progress)
{
    GE3DPoint place;
    GETransformation offset;
    GETransformation orientation(false);
    GETransformation turn(false);

    FUN_0051d46c(progress, place);
    offset.SetPosition(place);
    FUN_0051d528(progress, orientation);
    orientation.Apply(offset, camera);
    FUN_0051d56a(progress, place);
    camera.Translate(place.GetX(), place.GetY(), place.GetZ());
    FUN_0051cc45(camera);
    place = camera.GetPosition();
    camera.SetX(0.0f);
    camera.SetY(0.0f);
    camera.SetZ(0.0f);
    FUN_0051d4ca(progress, turn);
    float z = turn.GetElement(2, 1);
    float yaw = UMArcTan2(turn.GetElement(1, 0), turn.GetElement(0, 0));
    camera.Rotate(yaw, (KEPT)(UMArcCos(-z) - kHalfPi), 0.0f);
    camera.SetX(camera.GetX() + place.GetX());
    camera.SetY(camera.GetY() + place.GetY());
    camera.SetZ(camera.GetZ() + place.GetZ());
}

void EECameraControl::FUN_0051d46c(float progress, GE3DPoint &offset)
{
    offset.SetX((mOffset.GetX() - mStartOffset.GetX()) * progress + mStartOffset.GetX());
    offset.SetY((mOffset.GetY() - mStartOffset.GetY()) * progress + mStartOffset.GetY());
    offset.SetZ((mOffset.GetZ() - mStartOffset.GetZ()) * progress + mStartOffset.GetZ());
}

void EECameraControl::FUN_0051d4ae(float progress, GEQuaternion &turn)
{
    mStartTurn.Slerp(mTurn, progress, turn);
}

void EECameraControl::FUN_0051d4ca(float progress, GETransformation &turn)
{
    GEQuaternion between;

    mStartTurn.Slerp(mTurn, progress, between);
    between.ConvertTo(turn);
}

void EECameraControl::FUN_0051d50c(float progress, GEQuaternion &orientation)
{
    mStartOrientation.Slerp(mOrientation, progress, orientation);
}

void EECameraControl::FUN_0051d528(float progress, GETransformation &orientation)
{
    GEQuaternion between;

    mStartOrientation.Slerp(mOrientation, progress, between);
    between.ConvertTo(orientation);
}

void EECameraControl::FUN_0051d56a(float progress, GE3DPoint &place)
{
    place.SetX((mPlace.GetX() - mStartPlace.GetX()) * progress + mStartPlace.GetX());
    place.SetY((mPlace.GetY() - mStartPlace.GetY()) * progress + mStartPlace.GetY());
    place.SetZ((mPlace.GetZ() - mStartPlace.GetZ()) * progress + mStartPlace.GetZ());
}

void EECameraControl::FUN_0051d5af(const GE3DLine &way, GE3DPoint &place)
{
    GETerrainMesh &mesh = EEWorld::DAT_00918300.mMap->GetTerrainMesh();
    GE3DPoint offset;
    float least = mMode != kCameraClose ? DAT_0082c6d4 : DAT_0082c6d0;

    way.GetPointAt(1.0f, place);
    FUN_0051d704(way, place);
    U32 x = URound(place.GetX());
    U32 y = URound(place.GetY());
    FUN_0051d46c(mProgress, offset);
    if (LengthSquared(offset.GetX(), offset.GetZ(), offset.GetY()) <= DAT_0082c6d8 * DAT_0082c6d8 || place.GetZ() < 0.0f) {
        y = UMFloorUnsigned(place.GetY());
        x = UMFloorUnsigned(place.GetX());
        if (mesh.GetIsValidPoint(x, y)) {
            place.SetZ(mesh.GetMeshZ(place.GetX(), place.GetY()) + least);
            return;
        }
    }
    place.SetZ(least);
}

void EECameraControl::FUN_0051d704(const GE3DLine &way, GE3DPoint &place)
{
    float nearest = 1.0f;
    float at;

    if (way.Intersects(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetFrontPlane(), at) && at >= 0.0f && at < 1.0f) {
        way.GetPointAt(at, place);
        nearest = at;
        place.SetX(place.GetX() + 0.0001f);
        place.SetY(place.GetY() - 0.0001f);
    }
    if (way.Intersects(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetBackPlane(), at) && at >= 0.0f && at < nearest) {
        way.GetPointAt(at, place);
        nearest = at;
        place.SetX(place.GetX() - 0.0001f);
        place.SetY(place.GetY() + 0.0001f);
    }
    if (way.Intersects(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetLeftPlane(), at) && at >= 0.0f && at < nearest) {
        way.GetPointAt(at, place);
        nearest = at;
        place.SetX(place.GetX() + 0.0001f);
        place.SetY(place.GetY() + 0.0001f);
    }
    if (way.Intersects(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetRightPlane(), at) && at >= 0.0f && at < nearest) {
        way.GetPointAt(at, place);
        place.SetX(place.GetX() - 0.0001f);
        place.SetY(place.GetY() - 0.0001f);
    }
}

void EECameraControl::FUN_0051d890(EEUnit *unit, GE3DPoint &place)
{
    GE3DPoint middle;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();

    if (complexUnit != NULL) {
        KEPT scale = complexUnit->mModel.GetScale();
        middle = complexUnit->mModel.GetModel()->GetCenterPoint();
        middle.SetX(middle.GetX() * scale);
        middle.SetY(middle.GetY() * scale);
        middle.SetZ(complexUnit->mModel.GetModel()->GetBoundingBox(0).GetHeight() * complexUnit->GetUpgrade()->GetUnknownf8()
                    * scale);
        complexUnit->mModel.GetLocation().Apply(middle, place);
    } else {
        place.SetX(unit->GetTileX() + 0.5f);
        place.SetY(unit->GetTileY() + 0.5f);
        place.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(place.GetX(), place.GetY()) + 0.3f);
    }
}

void EECameraControl::FUN_0051d95f(EEUnit *unit, GETransformation &orientation)
{
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    float pitch = FUN_0051da2d(mZoom, mMode);

    if (complexUnit != NULL && !unit->GetClass()->mField_1a0) {
        GETransformation location(false);
        location = complexUnit->mModel.GetLocation();
        location.SetX(0.0f);
        location.SetY(0.0f);
        location.SetZ(0.0f);
        location.Rotate(mUnknownec, mUnknownf0, 0.0f);
        GETransformation down;
        down.SetOrientationYPR(0.0f, pitch, 0.0f);
        location.Apply(down, orientation);
    } else
        mOrientation.ConvertTo(orientation);
}

KEPT EECameraControl::FUN_0051da2d(float zoom, U32 mode)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    KEPT pitch = 0.0f;

#ifdef PORT
    if (zoom > 1.0f)            // further away it looks down as at 1
        zoom = 1.0f;
#endif
    if (mode == kCameraUsual) {
        KEPT at = 1.0f - (KEPT)pow(1.0f - zoom, 1.0);
        pitch = (DAT_00913284 - DAT_00913288) * at + DAT_00913288;
    } else if (mode == kCamera1) {
        KEPT at = 1.0f - (KEPT)pow(1.0f - zoom, 0.3);
        pitch = (DAT_00913284 - DAT_00913288) * at + DAT_00913288;
    } else if (mode == kCameraKeepsOrientation) {
        EEWorld::DAT_00918300.mUnknown1c.Apply(ahead, direction);
        pitch = UMArcCos(-direction.GetZ()) - kHalfPi;
    } else if (mode == kCameraClose) {
        KEPT at = 1.0f - (KEPT)pow(1.0f - UMAbs(zoom), 0.5);
        pitch = (DAT_0091327c - DAT_00913280) * at + DAT_00913280;
        if (zoom < 0.0f)
            pitch = -pitch;
    }
    return pitch;
}

void EECameraControl::FUN_0051db3b()
{
    if (!mIsOnItsWay) {
        FUN_0051ee2e();
        FUN_0051ee45();
        mWaypoint = -1;
        FUN_0051d29c();
    }
}

void EECameraControl::FUN_0051db63(const GE3DPoint &angles)
{
    GETransformation yaw;
    GETransformation pitch;
    EECameraWaypoint waypoint;
    GETransformation now(false);
    GETransformation pitched(false);

    if (!mIsOnItsWay) {
        mTurn.ConvertTo(now);
        yaw.SetOrientationYPR(angles.GetX(), 0.0f, 0.0f);
        pitch.SetOrientationYPR(0.0f, angles.GetY(), 0.0f);
        now.Apply(pitch, pitched);
        yaw.Apply(pitched, waypoint.mTurn);
        mOrientation.ConvertTo(waypoint.mOrientation);
        waypoint.mWait = 0.0f;
        waypoint.mOffset = mOffset;
        waypoint.mSpeed = 1.0f;
        waypoint.mPlace = mPlace;
        waypoint.mIsAtOnce = mIsAtOnce;
        FUN_0051e79c(waypoint);
    }
}

void EECameraControl::FUN_0051dcbe(const GE3DPoint &angles)
{
    GETransformation yaw;
    GETransformation pitch;
    EECameraWaypoint waypoint;
    GETransformation now(false);
    GETransformation pitched(false);

    if (!mIsOnItsWay) {
        mOrientation.ConvertTo(now);
        yaw.SetOrientationYPR(angles.GetX(), 0.0f, 0.0f);
        pitch.SetOrientationYPR(0.0f, angles.GetY(), 0.0f);
        now.Apply(pitch, pitched);
        yaw.Apply(pitched, waypoint.mOrientation);
        mTurn.ConvertTo(waypoint.mTurn);
        waypoint.mWait = 0.0f;
        waypoint.mOffset = mOffset;
        waypoint.mSpeed = 1.0f;
        waypoint.mPlace = mPlace;
        waypoint.mIsAtOnce = mIsAtOnce;
        FUN_0051e79c(waypoint);
    }
}

void EECameraControl::FUN_0051ddd7(EEUnit *unit, GE3DPoint at, bool staysAtUnit, float seconds, EEUnit *targetUnit,
                                   GE3DPoint target, bool followsTarget, float zoom, float yaw, float pitch)
{
    GEVector direction;
    GE3DPoint to = target;
    EEUnit *from = unit;
    EEUnit *toUnit = targetUnit;
    bool isLooking = false;
    EECameraWaypoint waypoint;

    if (from == NULL || from->mHitPoints <= 0 || from->GetTileX() == kOffTheMap || from->GetTileY() == kOffTheMap)
        from = NULL;
    if (toUnit == NULL || toUnit->mHitPoints <= 0 || toUnit->GetTileX() == kOffTheMap
        || toUnit->GetTileY() == kOffTheMap)
        toUnit = NULL;
    if (mIsOnItsWay)
        return;
    mUnknownec = yaw;
    mUnknownf0 = pitch;
    waypoint.mOffset = mOffset;
    waypoint.mPlace = mPlace;
    to.SetX(-10000.0f);
    mOrientation.ConvertTo(waypoint.mOrientation);
    if (zoom >= -1.0f) {
        KEPT part = zoom;
        if (part < 0.0f)
            part = 0.0f;
        KEPT farthest = mMode == kCameraClose || DAT_0091986c || DAT_00918ea8.mValues.mUnknown5a6 ? DAT_0082c708 : DAT_0082c700;
        KEPT nearest = mMode == kCameraClose || DAT_0091986c ? DAT_0082c6e8 : DAT_0082c6e4;
        part = (farthest - nearest) * part + nearest;
        waypoint.mOffset.SetY(part);
    }

    if (from != NULL) {
        if (mUnknownd0 != NULL)
            FUN_0051ee2e();
        if (zoom >= -1.0f)
            mZoom = zoom;
        if (from->GetComplexUnit() != NULL) {
            EEUnit *other = from->GetComplexUnit()->mUnknown1d8;
            if (other != NULL)
                from = other;
        }
        if (from != NULL && from->GetTileX() != kOffTheMap && from->GetTileY() != kOffTheMap) {
            if (staysAtUnit) {
                from->Reference();
                mUnknownd0 = from;
            }
            FUN_0051d890(from, waypoint.mPlace);
            if (mMode == kCameraClose || DAT_0091986c)
                waypoint.mPlace.SetZ((KEPT)(waypoint.mOffset.GetY() * -0.1f) + waypoint.mPlace.GetZ());
        }
    } else if (at.GetX() != -10000.0f) {
        if (mUnknownd0 != NULL)
            FUN_0051ee2e();
        waypoint.mPlace = at;
    }

    if (toUnit != NULL) {
        if (mUnknownd4 != NULL)
            FUN_0051ee45();
        if (zoom >= -1.0f)
            mZoom = zoom;
        if (toUnit->GetComplexUnit() != NULL && toUnit->GetComplexUnit()->mUnknown1d8 != NULL)
            toUnit = toUnit->GetComplexUnit()->mUnknown1d8;
        if (toUnit != NULL && toUnit->GetTileX() != kOffTheMap && toUnit->GetTileY() != kOffTheMap) {
            if (followsTarget) {
                if (mUnknownd4 != toUnit) {
                    toUnit->Reference();
                    mUnknownd4 = toUnit;
                }
                mUnknownfd = true;
            } else
                mUnknownfd = false;
            FUN_0051d890(toUnit, to);
        }
    } else if (target.GetX() != -10000.0f) {
        if (mUnknownd4 != NULL)
            FUN_0051ee45();
        to = target;
        if (followsTarget)
            mUnknownc4 = target;
    }

    if (to.GetX() != -10000.0f) {
        if (from != NULL && from == toUnit)
            FUN_0051d95f(toUnit, waypoint.mOrientation);
        else if (at.GetX() != -10000.0f && target.GetX() != -10000.0f) {
            if (mMode != kCameraKeepsOrientation && zoom >= -1.0f) {
                if (mMode == kCameraClose || DAT_0091986c)
                    waypoint.mPlace.SetZ((KEPT)(waypoint.mOffset.GetY() * -0.1f) + waypoint.mPlace.GetZ());
                mZoom = zoom;
                KEPT down = FUN_0051da2d(zoom, mMode);
                waypoint.mOrientation.SetOrientationYPR(DAT_0082c6e0, down, 0.0f);
                isLooking = true;
            }
        } else
            isLooking = true;
    } else if (mMode != kCameraKeepsOrientation && zoom >= -1.0f) {
        KEPT down = FUN_0051da2d(zoom, mMode);
        if (mUnknownec == 0.0f)
            waypoint.mOrientation.SetOrientationYPR(DAT_0082c6e0, down, 0.0f);
        else
            waypoint.mOrientation.SetOrientationYPR(EEWorld::DAT_00918300.mUnknownc4, down, 0.0f);
    }
    waypoint.mTurn.MakeIdentity();
    waypoint.mWait = 0.0f;
    waypoint.mSpeed = seconds != 0.0f ? 1.0f / seconds : 0.0f;
    if (seconds == 0.0f)
        waypoint.mIsAtOnce = true;
    else
        waypoint.mIsAtOnce = false;
    FUN_0051e79c(waypoint);
    if (isLooking) {
        GETransformation camera(false);
        camera = mCamera;
        waypoint.mPlace.ComputeVectorTo(to, direction);
        direction.Normalize();
        waypoint.mOrientation.SetOrientationYPR(UMArcTan2(-direction.GetX(), direction.GetY()),
                                                (KEPT)(UMArcCos(-direction.GetZ()) - kHalfPi), 0.0f);
        FUN_0051e79c(waypoint);
    }
}

void EECameraControl::FUN_0051e2e6(float x, float y)
{
    GE2DPoint top(DAT_00919470.GetXCenter(), DAT_00919470.GetYCenter() + DAT_00919470.GetHalfHeight());
    GE3DPoint ground;
    GE3DPoint place;
    GE3DPoint offset;
    GE3DLine line;
    KEPT scale = mZoom + 0.5f;
    GEVector way(scale * x, scale * y, 0.0f);
    GEVector direction;
    EECameraWaypoint waypoint;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float least = mMode != kCameraClose ? DAT_0082c6d4 : DAT_0082c6d0;
    float length = sqrt(x * x + y * y);
    float pitch = FUN_0051da2d(mZoom, mMode);
    float at;

    if (mIsOnItsWay)
        return;
    FUN_0051ee2e();
    FUN_0051ee45();
    mUnknownec = 0.0f;
    mUnknownf0 = 0.0f;
    if (!EEWorld::DAT_00918300.mUnknownba0 && mMode == kCameraClose) {
        FUN_0051ee01(kCameraUsual);
        FUN_0051e790();
    }
    mCamera.Apply(way, direction);
    if (direction.GetX() == 0.0f && direction.GetY() == 0.0f) {
        // it looks straight down
        way.SetZ(y);
        way.SetY(0.0f);
        mCamera.Apply(way, direction);
        if (direction.GetX() == 0.0f && direction.GetY() == 0.0f) {
            way.SetY(y);
            way.SetX(0.0f);
            way.SetZ(x);
            mCamera.Apply(way, direction);
        }
    }
    direction.SetZ(0.0f);
    direction.Normalize();
    direction.SetX(direction.GetX() * length);
    direction.SetY(direction.GetY() * length);
    FUN_0051d56a(mProgress, place);
    line.SetStart(place);
    line.SetDirection(direction);
    FUN_0051d5af(line, place);
    FUN_0051d46c(mProgress, offset);
    if (LengthSquared(offset.GetX(), offset.GetZ(), offset.GetY()) <= DAT_0082c6d8 * DAT_0082c6d8) {
        EEWorld::DAT_00918300.GetMap()->FUN_00512075(top, line);
        if (EEWorld::DAT_00918300.GetMap()->FUN_005189ac(line, ground, true) != NULL) {
            ground.SetZ(ground.GetZ() + least);
            if (place.GetZ() < ground.GetZ())
                place.SetZ(ground.GetZ());
        }
    }
    if (map != NULL) {
        GETerrainMesh &mesh = map->GetTerrainMesh();
        if (mesh.GetLeftPlane().IsPointOnOrBelowPlane(place)) {
            line.Define(place, mesh.GetLeftPlane().GetNormal());
            if (line.Intersects(mesh.GetLeftPlane(), at))
                line.GetPointAt(at, place);
        } else if (mesh.GetRightPlane().IsPointOnOrBelowPlane(place)) {
            line.Define(place, mesh.GetRightPlane().GetNormal());
            if (line.Intersects(mesh.GetRightPlane(), at))
                line.GetPointAt(at, place);
        }
        if (mesh.GetFrontPlane().IsPointOnOrBelowPlane(place)) {
            line.Define(place, mesh.GetFrontPlane().GetNormal());
            if (line.Intersects(mesh.GetFrontPlane(), at))
                line.GetPointAt(at, place);
        } else if (mesh.GetBackPlane().IsPointOnOrBelowPlane(place)) {
            line.Define(place, mesh.GetBackPlane().GetNormal());
            if (line.Intersects(mesh.GetBackPlane(), at))
                line.GetPointAt(at, place);
        }
    }
    waypoint.mPlace = place;
    if (mMode != kCameraKeepsOrientation) {
        waypoint.mOrientation.SetOrientationYPR(DAT_0082c6e0, pitch, 0.0f);
        mIsAtOnce = true;
    } else
        mOrientation.ConvertTo(waypoint.mOrientation);
    mTurn.ConvertTo(waypoint.mTurn);
    waypoint.mWait = 0.0f;
    waypoint.mOffset = mOffset;
    waypoint.mSpeed = 1.0f;
    waypoint.mIsAtOnce = mIsAtOnce;
    FUN_0051e79c(waypoint);
    mStartPlace.SetX(mPlace.GetX());
    mStartPlace.SetY(mPlace.GetY());
}

void EECameraControl::FUN_0051e790()
{
    FUN_0051f2f3(1.0f);
}

void EECameraControl::FUN_0051e79c(const EECameraWaypoint &waypoint)
{
    EECameraWaypoint to;
    float speed = 0.0f;
    KEPT usual = DAT_0082c6cc;
    bool isAtUnit = mUnknownd0 != NULL && mUnknownd0->GetComplexUnit() != NULL && !EEWorld::DAT_00918300.mUnknownba0;

    FUN_0051d1f4(waypoint, to);
    FUN_0051ebb0();
    mTurn.ConvertFrom(to.mTurn);
    mOrientation.ConvertFrom(to.mOrientation);
    mOffset = to.mOffset;
    mPlace = to.mPlace;
    mWait = to.mWait;
    mIsAtOnce = to.mIsAtOnce;

    KEPT distance = mStartOffset.DistanceTo(mOffset);
    if (distance > 0.001f)
        speed = DAT_0082c6c8 * to.mSpeed / distance;
    else
        mStartOffset = mOffset;
    distance = mStartPlace.DistanceTo(mPlace);
    if (distance > 0.001f || isAtUnit) {
        if (isAtUnit) {
            usual = mUnknownd0->GetComplexUnit()->GetVelocity() * EEWorld::DAT_00918300.GetGameSpeed();
            if (usual < DAT_0082c6cc)
                usual = DAT_0082c6cc;
        }
        distance = to.mSpeed * usual / distance;
        if (distance > 0.0f && distance < speed || speed == 0.0f || isAtUnit)
            speed = distance;
    } else
        mStartPlace = mPlace;
    if (!isAtUnit && (speed == 0.0f || 1.0f / speed < 1.0f / (DAT_0082c6c4 * to.mSpeed)))
        speed = DAT_0082c6c4 * to.mSpeed;
    mProgress = 0.0f;
    mSpeed = speed;
    mWaited = 0.0f;
}

void EECameraControl::FUN_0051e988(const GE3DPoint &offset, bool isAtOnce)
{
    EECameraWaypoint waypoint;

    if (!mIsOnItsWay) {
        FUN_0051ee2e();
        FUN_0051ee45();
        waypoint.mOffset = offset;
        mTurn.ConvertTo(waypoint.mTurn);
        mOrientation.ConvertTo(waypoint.mOrientation);
        waypoint.mWait = 0.0f;
        waypoint.mPlace = mPlace;
        waypoint.mSpeed = 1.0f;
        waypoint.mIsAtOnce = mIsAtOnce;
        FUN_0051e79c(waypoint);
        if (isAtOnce)
            mStartOffset = mOffset;
    }
}

void EECameraControl::FUN_0051ea3e(const GETransformation &turn, bool isAtOnce)
{
    EECameraWaypoint waypoint;

    if (!mIsOnItsWay) {
        FUN_0051ee2e();
        FUN_0051ee45();
        waypoint.mTurn = turn;
        mOrientation.ConvertTo(waypoint.mOrientation);
        waypoint.mWait = 0.0f;
        waypoint.mOffset = mOffset;
        waypoint.mSpeed = 1.0f;
        waypoint.mPlace = mPlace;
        waypoint.mIsAtOnce = mIsAtOnce;
        FUN_0051e79c(waypoint);
        if (isAtOnce)
            mStartTurn = mTurn;
    }
}

void EECameraControl::FUN_0051eaf7(const GETransformation &orientation, bool isAtOnce)
{
    EECameraWaypoint waypoint;

    if (!mIsOnItsWay) {
        FUN_0051ee2e();
        FUN_0051ee45();
        waypoint.mOrientation = orientation;
        mTurn.ConvertTo(waypoint.mTurn);
        waypoint.mWait = 0.0f;
        waypoint.mOffset = mOffset;
        waypoint.mSpeed = 1.0f;
        waypoint.mPlace = mPlace;
        waypoint.mIsAtOnce = mIsAtOnce;
        FUN_0051e79c(waypoint);
        if (isAtOnce)
            mStartOrientation = mOrientation;
    }
}

void EECameraControl::FUN_0051ebb0()
{
    GE3DPoint point;
    GEQuaternion quaternion;

    FUN_0051d4ae(mProgress, quaternion);
    mStartTurn = quaternion;
    FUN_0051d50c(mProgress, quaternion);
    mStartOrientation = quaternion;
    FUN_0051d46c(mProgress, point);
    mStartOffset = point;
    FUN_0051d56a(mProgress, point);
    mStartPlace = point;
}

void EECameraControl::FUN_0051ec85(const GE3DPoint &where, bool isAtOnce, bool isOnGround)
{
    GE3DPoint place = where;
    EECameraWaypoint waypoint;
    GETerrainMesh &mesh = EEWorld::DAT_00918300.mMap->GetTerrainMesh();
    float least = mMode != kCameraClose ? DAT_0082c6d4 : DAT_0082c6d0;

    if (mIsOnItsWay)
        return;
    FUN_0051ee2e();
    FUN_0051ee45();
    U32 x = UMFloorUnsigned(place.GetX());
    U32 y = UMFloorUnsigned(place.GetY());
    if (!DAT_00918ea8.mValues.mUnknown5b5 && isOnGround) {
        if (mesh.GetIsValidTile(x, y)) {
            place.SetZ(mesh.GetMeshZ(place.GetX(), place.GetY()) + least);
            if (place.GetZ() < 0.0f && !DAT_0091986c)
                place.SetZ(least);
        } else
            place.SetZ(least);
    }
    waypoint.mPlace = place;
    mTurn.ConvertTo(waypoint.mTurn);
    mOrientation.ConvertTo(waypoint.mOrientation);
    waypoint.mWait = 0.0f;
    waypoint.mOffset = mOffset;
    waypoint.mSpeed = 1.0f;
    waypoint.mIsAtOnce = mIsAtOnce;
    FUN_0051e79c(waypoint);
    if (isAtOnce)
        mStartPlace = mPlace;
}

void EECameraControl::FUN_0051ee01(U32 mode)
{
    mMode = mode;
    FUN_0051f2f3(mZoom);
}

void EECameraControl::FUN_0051ee1d()
{
    if (!mIsOnItsWay)
        mIsAtOnce = true;
}

void EECameraControl::FUN_0051ee2e()
{
    if (mUnknownd0 != NULL) {
        mUnknownd0->FUN_004fcad3();
        mUnknownd0 = NULL;
    }
}

void EECameraControl::FUN_0051ee45()
{
    if (mUnknownd4 != NULL) {
        mUnknownd4->FUN_004fcad3();
        mUnknownd4 = NULL;
    }
    mUnknownfd = false;
    mUnknownc4.SetX(-10000.0f);
}

void EECameraControl::FUN_0051ee75(float seconds)
{
    GE3DPoint point;
    GE3DPoint none(-10000.0f, 0.0f, 0.0f);
    GETransformation orientation;
    GETransformation offset;
    GERectangle rectangle(-1.0f, -1.0f, 1.0f, 1.0f);
    EECameraWaypoint waypoint;

    if (mUnknownd0 != NULL
        && (mUnknownd0->mHitPoints <= 0 || mUnknownd0->GetTileX() == kOffTheMap || mUnknownd0->GetTileY() == kOffTheMap
            || mMode != kCameraClose && mUnknownd0->GetPlayer() != EEWorld::DAT_00918300.GetOwnPlayer()
                && !FUN_0051f96f(mUnknownd0)))
        FUN_0051ee2e();
    if (mUnknownd4 != NULL
        && (mUnknownd4->mHitPoints <= 0 || mUnknownd4->GetTileX() == kOffTheMap || mUnknownd4->GetTileY() == kOffTheMap
            || mMode != kCameraClose && mUnknownd4->GetPlayer() != EEWorld::DAT_00918300.GetOwnPlayer()
                && !FUN_0051f96f(mUnknownd4)))
        FUN_0051ee45();
    if (mUnknownd0 != NULL || mUnknownd4 != NULL || mUnknownc4.GetX() != -10000.0f)
        FUN_0051ddd7(mUnknownd0, none, mUnknownd0 != NULL, mIsAtOnce ? 0.0f : 1.0f, mUnknownd4, mUnknownc4,
                     mUnknownc4.GetX() != -10000.0f || mUnknownd4 != NULL, -1.1f, mUnknownec, mUnknownf0);
    if (EEWorld::DAT_00918300.mMap == NULL)
        return;
    if (mProgress == 1.0f && !mIsAtOnce) {
        if (mIsOnItsWay) {
            if (mWaited >= mWait)
                FUN_0051d29c();
            else
                mWaited += seconds;
        }
        return;
    }
    if (!mIsAtOnce) {
        mProgress += seconds * mSpeed;
        if (mProgress > 1.0f)
            mProgress = 1.0f;
    } else {
        mProgress = 1.0f;
        mIsAtOnce = false;
    }

    if (!DAT_00918ea8.mValues.mUnknown5b5)
        FUN_0051d2f2(mCamera, mProgress);
    else {
        point.SetX(0.0f);
        point.SetY(DAT_0082c6b8);
        point.SetZ(0.0f);
        offset.SetX(0.0f);
        offset.SetY(point.GetY());
        offset.SetZ(0.0f);
        orientation.SetOrientationYPR(DAT_0082c6b0, DAT_0082c6b4, 0.0f);
        orientation.Apply(offset, mCamera);
        FUN_0051d56a(mProgress, point);
        mCamera.Translate(point.GetX(), point.GetY(), point.GetZ());
        FUN_0051d46c(mProgress, point);
        KEPT scale = (-point.GetY() - -DAT_0082c6bc) / (-DAT_0082c6c0 - -DAT_0082c6bc);
        if (scale < 0.5f)
            scale = 1.0f - (0.5f - scale);
        else
            scale += scale;
        KEPT half = DAT_0082c6ac * scale * 0.00841793790f;
        rectangle.SetLeft(-half);
        rectangle.SetTop(-half);
        rectangle.SetRight(half);
        rectangle.SetBottom(half);
        DAT_00919470.SetOrthographicRectangle(rectangle);
    }
    EEWorld::DAT_00918300.FUN_0053b945(mCamera);
#ifdef PORT
    DAT_00919470.SetFieldOfView(LookGetFieldOfView(DAT_0091328c));
#else
    DAT_00919470.SetFieldOfView(DAT_0091328c);
#endif
    FUN_0051ce31();
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
}

void EECameraControl::FUN_0051f23f(EEUnit *unit, bool follows, float seconds, float yaw, float pitch)
{
    GE3DPoint none(-10000.0f, 0.0f, 0.0f);

    if (unit == NULL || unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer() || FUN_0051f96f(unit)) {
        FUN_0051ee2e();
        FUN_0051ee45();
        mUnknownec = yaw;
        mUnknownf0 = pitch;
        FUN_0051ddd7(unit, none, true, seconds, follows ? unit : NULL, none, follows, mZoom, yaw, pitch);
    }
}

void EECameraControl::FUN_0051f2f3(float zoom)
{
    GE3DPoint none(-10000.0f, 0.0f, 0.0f);
    EECameraWaypoint waypoint;

    if (!mIsOnItsWay) {
        mZoom = zoom;
        FUN_0051ddd7(mUnknownd0, none, mUnknownd0 != NULL, 0.3f, mUnknownd4, mUnknownc4,
                     mUnknownc4.GetX() != -10000.0f || mUnknownd4 != NULL, zoom, mUnknownec, mUnknownf0);
    }
}

bool FUN_0051f96f(EEUnit *unit)
{
    return FUN_00631b64(unit, EEWorld::DAT_00918300.GetOwnPlayer(), true);
}
