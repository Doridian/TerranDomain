#include "EEEffect3D.h"

#include "../lle/FSFile.h"
#include "../lle/GETransformation.h"
#include "../lle/GEViewport.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EETile.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

UString EEEffect3D::DAT_008d2690("EEEffect3D-Data");

S32 EEEffect3D::FUN_004f8512(List *lists)
{
    S32 result = EEEffect::FUN_004f8512(lists);

    if (result == keseOK) {
        GE3DPoint location(mTransformation.GetX(), mTransformation.GetY(), mTransformation.GetZ());
        float radius = mRadius;
        GE3DPoint seen;
        GE3DPoint side;
        GE3DPoint normalized;
        S32 x = UMFloor(location.GetX());
        S32 y = UMFloor(location.GetY());
        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
        float w;
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);

        if (tile != NULL && (FUN_004fac04(tile) == true || DAT_0091986c)) {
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

void EEEffect3D::FUN_004f8b6c()
{
    EEEffect::FUN_004f8b6c();
}

bool EEEffect3D::FUN_004fac04(RTSTile *tile)
{
    return tile->FUN_0044e46e(EEWorld::DAT_00918300.GetOwnPlayer());
}

void EEEffect3D::FUN_004fac1c(EEUnit *unit, EEGraphicEffect *effect)
{
    FUN_004f8cb7(unit, effect, false);
    FUN_004fac4c();
}

void EEEffect3D::FUN_004fac39()
{
    FUN_004f8cf8(false);
    FUN_004fac4c();
}

void EEEffect3D::FUN_004fac4c()
{
    mTransformation.MakeIdentity();
    mRadius = 0.0f;
}

S32 EEEffect3D::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    EEEffect::FUN_004f8d38(major, minor, file);
    result = mTransformation.Load(*file);
    if (result == keseOK)
        result = file->Read(mRadius);
    return result;
}

S32 EEEffect3D::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    EEEffect::FUN_004f97bc(major, minor, file);
    result = mTransformation.Save(*file);
    if (result == keseOK)
        result = file->Write(mRadius);
    return result;
}
