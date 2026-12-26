#include "EEEffect2D.h"

#include "../lle/FSFile.h"
#include "../lle/GETransformation.h"
#include "../lle/GEViewport.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EETile.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

#include <math.h>

UString EEEffect2D::DAT_008d2678("EEEffect2D Data");

EEEffect2D::~EEEffect2D()
{
    U32 count = mPictures.size();

    for (U32 i = 0; i < count; i++)
        mPictures[i].mGraphic->FUN_004d343b();
    if (mModel != NULL) {
        mModel->Dereference();
        mModel = NULL;
    }
}

S32 EEEffect2D::FUN_004f8512(List *lists)
{
    S32 result = EEEffect::FUN_004f8512(lists);

    if (result == keseOK) {
        GE3DPoint location(mLocation.GetX(), mLocation.GetY(), mLocation.GetZ());
        float radius = mRadius;
        GE3DPoint seen;
        GE3DPoint side;
        GE3DPoint normalized;
        S32 x = UMFloor(location.GetX());
        S32 y = UMFloor(location.GetY());
        bool isOrthographic = DAT_00919461;
        float w;
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);

        if (tile != NULL && (tile->FUN_0044e46e(EEWorld::DAT_00918300.GetOwnPlayer()) || DAT_0091986c)) {
            GEViewport &viewport = DAT_00919470;

            DAT_00919470.GetCameraInverse().Apply(location, seen);
            side.SetX(seen.GetX() + radius);
            side.SetY(seen.GetY());
            side.SetZ(seen.GetZ());
            if (!isOrthographic)
                viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
            else
                viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
            if (w != 0.0f && normalized.GetX() / w >= -1.0f) {
                side.SetX(seen.GetX() - radius);
                if (!isOrthographic)
                    viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
                else
                    viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
                if (w != 0.0f && normalized.GetX() / w <= 1.0f) {
                    side.SetX(seen.GetX());
                    side.SetZ(seen.GetZ() + radius);
                    if (!isOrthographic)
                        viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
                    else
                        viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
                    if (w != 0.0f && normalized.GetY() / w >= -DAT_00919470.GetYClippingPlane()) {
                        side.SetZ(seen.GetZ() - radius);
                        if (!isOrthographic)
                            viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
                        else
                            viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
                        if (w != 0.0f && normalized.GetY() / w <= DAT_00919470.GetYClippingPlane()) {
                            side.SetZ(seen.GetZ());
                            side.SetY(seen.GetY() + radius);
                            if (!isOrthographic)
                                viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
                            else
                                viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
                            if (w > 0.0f && normalized.GetZ() / w >= 0.0f) {
                                side.SetY(seen.GetY() - radius);
                                if (!isOrthographic)
                                    viewport.NormalizePerspectiveCameraPoint(side, normalized, w);
                                else
                                    viewport.NormalizeOrthographicCameraPoint(side, normalized, w);
                                if (w < 0.0f || w > 0.0f && normalized.GetZ() / w <= 1.0f) {
                                    return keseOK;
                                }
                            }
                        }
                    }
                }
            }
        }
        result = kEffectNotSeen;
    }
    return result;
}

void EEEffect2D::FUN_004f9dfe(GE3DPoint &location, float &radius, float above)
{
    GE3DPoint there;
    mPictures.size();                               // for the inliner: it leaves vector's operator[] alone
    mPictures.size();
    mPictures.size();
    mPictures.size();
    mPictures.size();
    mPictures.size();
    mPictures.size();
    mPictures.size();
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    GE3DPoint middle = FUN_004f8464();
    float farthest = 0.0f;
    float size = 1.0f;
    EEUnitClassUpgrade *upgrade = mUnit->GetUpgrade();

    if (mUnit != NULL) {
        EEComplexUnit *unit = mUnit->GetComplexUnit();
        U32 animation = unit != NULL ? unit->mAnimation : 0;
        ModelPoints_00570597 *points = mUnit->FUN_006178fb()->FUN_004d291f(animation, mEffect->mField_6c);
        U32 y = UMFloorUnsigned(middle.GetY());
        U32 x = UMFloorUnsigned(middle.GetX());

        if (mesh.GetIsValidPoint(x, y)) {
            float z = mesh.GetMeshZ(middle.GetX(), middle.GetY());

            if (middle.GetZ() < z)
                middle.SetZ(z + above);
        }
        if (points != NULL && points->GetCount() != 0) {
            GETransformation transformation(false);
            float scale;
            U32 frame;

            if (unit != NULL) {
                transformation = unit->mModel.GetLocation();
                scale = unit->mModel.GetScale();
                frame = unit->mModel.GetFrame();
            } else {
                transformation.MakeIdentity();
                frame = 0;
                transformation.SetX(middle.GetX());
                transformation.SetY(middle.GetY());
                transformation.SetZ(middle.GetZ());
                scale = upgrade->mField_e8;
            }
            points->FUN_004daa16(transformation, scale);
            for (U32 i = 0; i < points->GetCount(); i++) {
                EEGraphicObject *graphic = FUN_004f8ca7();

                graphic->FUN_004d29bc();
                points->GetPoint(i)->FUN_004d4ec4(frame, transformation, there);
                mPictures.push_back(Picture_004fa864(there, graphic, i));

                float distance = middle.DistanceToSquared(there);

                if (distance > farthest)
                    farthest = distance;
            }
            size = (float)sqrt(farthest) + mEffect->GetField_7c();
        } else {
            EEGraphicObject *graphic = FUN_004f8ca7();

            graphic->FUN_004d29bc();
            mPictures.push_back(Picture_004fa864(middle, graphic, kNotOnAPoint));
            size = mEffect->GetField_7c();
        }
    }
    location = middle;
    radius = size;
}

void EEEffect2D::FUN_004f8b6c()
{
    U32 count = mPictures.size();

    for (U32 i = 0; i < count; i++)
        mPictures[i].mGraphic->FUN_004d343b();
    mPictures.clear();
    if (mModel != NULL) {
        mModel->Dereference();
        mModel = NULL;
    }
    EEEffect::FUN_004f8b6c();
}

void EEEffect2D::FUN_004fa0e9(EEUnit *unit, EEGraphicEffect *effect, GEModel *model, bool keepsUnit)
{
    FUN_004f8cb7(unit, effect, keepsUnit);
    FUN_004fa13b();
    mModel = model;
    if (mModel != NULL)
        mModel->Reference();
}

void EEEffect2D::FUN_004fa116(GEModel *model, bool keepsUnit)
{
    FUN_004f8cf8(keepsUnit);
    FUN_004fa13b();
    mModel = model;
    if (mModel != NULL)
        mModel->Reference();
}

void EEEffect2D::FUN_004fa13b()
{
    mPictures.clear();
    mLocation.SetX(0.0f);
    mLocation.SetY(0.0f);
    mLocation.SetZ(0.0f);
    mModel = NULL;
    mRadius = 0.0f;
}

S32 EEEffect2D::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    Picture_004fa864 picture;
    S32 count;
    S32 result;

    EEEffect::FUN_004f8d38(major, minor, file);
    result = mLocation.Load(*file);
    if (result == keseOK) {
        result = file->Read(mRadius);
        if (result == keseOK) {
            result = file->Read(count);
            if (result == keseOK) {
                for (S32 i = 0; i < count && result == keseOK; i++) {
                    result = picture.mLocation.Load(*file);
                    if (result == keseOK)
                        result = file->Read(picture.mPoint);
                    if (result == keseOK)
                        result = file->Read(picture.mFrame);
                    if (result == keseOK)
                        result = file->Read(picture.mUnknown1c);
                    if (result == keseOK)
                        result = file->Read(picture.mUnknown20);
                    if (result == keseOK) {
                        picture.mGraphic = FUN_004f8ca7();
                        result = picture.mGraphic->FUN_004d29bc();
                        if (result == keseOK)
                            mPictures.push_back(picture);
                    }
                }
            }
        }
    }
    return result;
}

S32 EEEffect2D::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    EEEffect::FUN_004f97bc(major, minor, file);
    result = mLocation.Save(*file);
    if (result == keseOK) {
        result = file->Write(mRadius);
        if (result == keseOK) {
            result = mPictures.size();
            result = file->Write(result);
            if (result == keseOK) {
                for (U32 i = 0; i < mPictures.size() && result == keseOK; i++) {
                    result = mPictures[i].mLocation.Save(*file);
                    if (result == keseOK)
                        result = file->Write(mPictures[i].mPoint);
                    if (result == keseOK)
                        result = file->Write(mPictures[i].mFrame);
                    if (result == keseOK)
                        result = file->Write(mPictures[i].mUnknown1c);
                    if (result == keseOK)
                        result = file->Write(mPictures[i].mUnknown20);
                }
            }
        }
    }
    return result;
}
