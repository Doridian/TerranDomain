#include "EEE3DMarchingLine.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DLine.h"
#include "../lle/GELine.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEROUnits.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>

template <>
void U2DPoint<S32>::FUN_004ea51e(const U2DPoint<S32> &to, float width, std::vector<U2DPoint<S32> > &tiles) const;

EEE3DMarchingLine::EEE3DMarchingLine(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect)
    : EEEffect3D(NULL, effect, kEffectMarchingLine, false)
{
    mFrom = from;
    mTo = to;
    mFromUnit = NULL;
    mToUnit = NULL;
}

EEE3DMarchingLine::EEE3DMarchingLine() : EEEffect3D(kEffectMarchingLine)
{
    mFromUnit = NULL;
    mToUnit = NULL;
    FUN_004e9cd9();
}

EEE3DMarchingLine::~EEE3DMarchingLine()
{
    FUN_004ea048();
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
    if (mFromUnit != NULL)
        mFromUnit->FUN_004fcad3();
    if (mToUnit != NULL)
        mToUnit->FUN_004fcad3();
}

S32 EEE3DMarchingLine::FUN_004f8512(List *lists)
{
    S32 result = EEEffect::FUN_004f8512(lists);

    if (result == keseOK) {
        if (mFromUnit != NULL)
            mFromUnit->FUN_00616b0c(mDrawnFrom);
        else
            mDrawnFrom = mFrom;
        if (mToUnit != NULL)
            mToUnit->FUN_00616b0c(mDrawnTo);
        else
            mDrawnTo = mTo;
        EEWorld::DAT_00918300.mUnknown1c.GetPosition(mCamera);

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithTerrain][texture].push_back(this);
    }
    return result;
}

void EEE3DMarchingLine::FUN_004f8b6c()
{
    FUN_004ea048();
    EEEffect3D::FUN_004f8b6c();
}

void EEE3DMarchingLine::FUN_004e9cd9()
{
    mUnknowncc = 0.0f;
    mAge = 0.0f;
}

S32 EEE3DMarchingLine::Slot30()
{
    EEGraphicEffect *effect = mEffect;

    FUN_004e9cd9();
    mGraphic = effect->mGraphic;
    mGraphic->FUN_004d29bc();
    return keseOK;
}

void EEE3DMarchingLine::FUN_004e9d09(const GE3DPoint &from, const GE3DPoint &to)
{
    SPEND(4, EEGraphicEffect::DAT_008d1d40.size());
    std::vector<U2DPoint<S32> > regions;
    S32 fromY = UMFloor(from.GetY());
    S32 fromX = UMFloor(from.GetX());
    S32 toY = UMFloor(to.GetY());
    S32 toX = UMFloor(to.GetX());
    U2DPoint<S32> own;

    own.SetXY(mRegionX, mRegionY);

    U2DPoint<S32> start;
    U2DPoint<S32> end;
    EEEffectsTable *table = EEWorld::DAT_00918300.GetMap()->mEffectRegions;

    start = table->GetRegion(fromX, fromY);
    end = table->GetRegion(toX, toY);
    start.FUN_004ea51e(end, DAT_0082b9cc, regions);
    for (S32 i = regions.size() - 1; i >= 0; i--) {
        if (start.IsAt(regions[i]) || end.IsAt(regions[i]) || own.IsAt(regions[i]))
            continue;
        if (std::find(mRegions.begin(), mRegions.end(), regions[i]) == mRegions.end()) {
            mRegions.push_back(regions[i]);

            RTSRegion<EEEffect *> *region;
            EEEffect *self = this;

            region = table->FUN_00414c3e(regions[i]);
            if (region != NULL)
                region->FUN_004ea4f2(self);
        }
    }
}

S32 EEE3DMarchingLine::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        result = file->Read(mAge);
        if (result == keseOK) {
            result = file->Read(mUnknowncc);
            if (result == keseOK) {
                bool isAtUnit;
                U32 id;

                result = file->Read(isAtUnit);
                if (result == keseOK) {
                    if (isAtUnit) {
                        result = file->Read(id);
                        if (result != keseOK)
                            return result;
                        mFromUnitID = id;
                    }
                    result = file->Read(isAtUnit);
                    if (result == keseOK && isAtUnit) {
                        result = file->Read(id);
                        if (result == keseOK)
                            mToUnitID = id;
                    }
                }
            }
        }
    }
    return result;
}

void EEE3DMarchingLine::FUN_004ea048()
{
    if (EEWorld::DAT_00918300.GetMap() != NULL && EEWorld::DAT_00918300.GetMap()->mEffectRegions != NULL) {
        EEEffectsTable *table = EEWorld::DAT_00918300.GetMap()->mEffectRegions;

        for (S32 i = mRegions.size() - 1; i >= 0; i--) {
            EEEffect *self = this;
            RTSRegion<EEEffect *> *region = table->FUN_00414c3e(mRegions[i]);

            if (region != NULL)
                region->FUN_00625c84(self);
        }
    }
    mRegions.clear();
}

S32 EEE3DMarchingLine::Slot10()
{
    SPEND(1, EEGraphicEffect::DAT_008d1d40.size());
    GELine line;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GE2DPoint start;
    GE2DPoint end;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    EEROUnits::FUN_0050dd81(mDrawnFrom, start);
    EEROUnits::FUN_0050dd81(mDrawnTo, end);
    line.SetStartPoint(start);
    line.SetEndPoint(end);
    line.SetOpacityPerVertex(1.0f, 0.3f);

    U32 fog = DAT_00919794->GetFog(screen);
    U32 zBuffer = DAT_00919794->GetZBuffer(screen);
    U32 zCompare = DAT_00919794->GetZCompare(screen);

    DAT_00919794->SetFog(0, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetZCompare(1, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    EERenderObject::FUN_0050496b();

    S32 result = DAT_00919794->Draw(&line, screen);

    DAT_00919794->SetFog(fog, screen);
    DAT_00919794->SetZBuffer(zBuffer, screen);
    DAT_00919794->SetZCompare(zCompare, screen);
    return result;
}

void EEE3DMarchingLine::FUN_004f984d(const GE3DPoint &location)
{
    FUN_004ea048();
    EEEffect3D::FUN_004f984d(location);
    FUN_004e9d09(location, mTo);
}

void EEE3DMarchingLine::FUN_004f9927(const GETransformation &transformation)
{
    GE3DPoint location(transformation.GetX(), transformation.GetY(), transformation.GetZ());

    FUN_004ea048();
    EEEffect3D::FUN_004f9927(transformation);
    FUN_004e9d09(location, mTo);
}

bool EEE3DMarchingLine::FUN_004ea2dc(const GE3DPoint &from)
{
    bool result = false;

    if (mFromUnit == NULL) {
        mFrom = from;
        result = true;
    }
    return result;
}

bool EEE3DMarchingLine::FUN_004ea305(const GE3DPoint &to)
{
    bool result = false;

    if (mToUnit == NULL) {
        mTo = to;
        result = true;
    }
    return result;
}

S32 EEE3DMarchingLine::FUN_004f9733()
{
    EEGraphicEffect *effect = mEffect;
    S32 result = EEEffect3D::FUN_004f9733();

    if (result == keseOK) {
        if (mFromUnitID > 0)
            mFromUnit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(mFromUnitID);
        if (mToUnitID > 0)
            mToUnit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(mToUnitID);
        mGraphic = effect->mGraphic;
        mGraphic->FUN_004d29bc();
    }
    return result;
}

S32 EEE3DMarchingLine::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(minor, major, file);

    if (result == keseOK) {
        result = file->Write(mAge);
        if (result == keseOK) {
            result = file->Write(mUnknowncc);
            if (result == keseOK) {
                bool isAtUnit = mFromUnit != NULL;

                result = file->Write(isAtUnit);
                if (result == keseOK) {
                    if (isAtUnit)
                        file->Write(mFromUnit->GetUnitID());
                    isAtUnit = mToUnit != NULL;
                    result = file->Write(isAtUnit);
                    if (result == keseOK && isAtUnit)
                        result = file->Write(mToUnit->GetUnitID());
                }
            }
        }
    }
    return result;
}

void EEE3DMarchingLine::FUN_004f9a02(EEUnit *unit, EEUnit *other)
{
    EEEffect3D::FUN_004f9a02(unit, other);
    if (unit == mFromUnit) {
        mFromUnit->FUN_004fcad3();
        mFromUnit = other;
        other->Reference();
    }
    if (unit == mToUnit) {
        mToUnit->FUN_004fcad3();
        mToUnit = other;
        other->Reference();
    }
}

S32 EEE3DMarchingLine::Slot4c()
{
    S32 result = keseOK;
    U32 duration = mEffect->mField_8c;

    KEPT age = gPhysicsThread->GetTickTime() + mAge;
    mAge = age;
    if (age >= duration && duration != 0)
        result = kEffectIsOver;
    return result;
}

const float EEE3DMarchingLine::DAT_0082b9cc = 1.0f;

template <>
void U2DPoint<S32>::FUN_004ea51e(const U2DPoint<S32> &to, float width, std::vector<U2DPoint<S32> > &tiles) const
{
    GE3DPoint start((KEPT)mX, (KEPT)mY, 0.0f);
    U2DPoint<S32> tile;
    S32 lastX = 0;
    S32 lastY = 0;
    GE3DPoint end((KEPT)to.mX, (KEPT)to.mY, 0.0f);
    GE3DPoint point;
    GE3DLine line;
    GEVector direction(0.0f, 0.0f, 0.0f);
    float distance = 0.0f;
    float length;

    tiles.clear();
    if (!to.IsAt(*this)) {
        direction.SetX((KEPT)to.mX - (KEPT)mX);
        direction.SetY((KEPT)to.mY - (KEPT)mY);
        direction.Normalize();
        direction.SetX(direction.GetX() * width);
        direction.SetY(direction.GetY() * width);
        line.SetStart(start);
        line.SetDirection(direction);
        if (!line.SolveForX(end.GetX(), length))
            line.SolveForY(end.GetY(), length);
        while (distance < length) {
            line.GetPointAt(distance, point);
            tile.SetXY((S32)point.GetX(), (S32)point.GetY());
            if (lastX != tile.GetX() || lastY != tile.GetY() || tiles.size() == 0)
                tiles.push_back(tile);
            distance += width;
            lastX = tile.GetX();
            lastY = tile.GetY();
        }
    }
    tiles.push_back(to);
}
