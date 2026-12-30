#include "EEE2DLinearProjectile.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

UString EEE2DLinearProjectile::DAT_008d21a0("EEE2DLinearProjectile-Data");

EEE2DLinearProjectile::EEE2DLinearProjectile(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectLinearProjectile, false)
{
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint point;
    GETransformation transformation = unit->GetComplexUnit()->mModel.GetLocation();
    GETransformation targetTransformation = target->GetComplexUnit()->mModel.GetLocation();
    GEVector direction;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    EEGraphicObject *mounts = unit->FUN_006178fb();
    ModelPoints_00570597 *points = mounts->mWeaponMounts[complexUnit->mAnimation];
    float scale = unit->GetComplexUnit()->mModel.GetScale();
    float targetScale = target->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    mGraphic = NULL;
    mProgress = 0.0f;
    mDrawnProgress = 0.0f;
    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(transformation, scale);
        if (graphic->FUN_0040dd91() > 0) {
            GETransformation turn(false);
            U32 turret;

            turn.MakeIdentity();
            if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
                turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
            points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, start);
        } else {
            points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, start);
        }
        points->FUN_004daa16(targetTransformation, targetScale);
    } else {
        const GE3DPoint &middle = unit->FUN_006178fb()->mAttackPoint;

        transformation.Apply(middle, start);
    }
    point = target->FUN_006178fb()->mAttackPoint;
    targetTransformation.Apply(point, end);
    direction.SetX(end.GetX() - start.GetX());
    direction.SetY(end.GetY() - start.GetY());
    direction.SetZ(end.GetZ() - start.GetZ());
    mPath.SetStart(start);
    mPath.SetDirection(direction);
    direction.Normalize();
    FUN_004d8e4f(start);
}

EEE2DLinearProjectile::EEE2DLinearProjectile(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectLinearProjectile, false)
{
    GE3DPoint start;
    GETransformation transformation = unit->GetComplexUnit()->mModel.GetLocation();
    GEVector direction;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    EEGraphicObject *mounts = unit->FUN_006178fb();
    ModelPoints_00570597 *points = mounts->mWeaponMounts[animation];
    float scale = unit->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    mGraphic = NULL;
    mProgress = 0.0f;
    mDrawnProgress = 0.0f;
    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(transformation, scale);
        if (graphic->FUN_0040dd91() > 0) {
            GETransformation turn(false);
            U32 turret;

            turn.MakeIdentity();
            if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
                turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
            points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, start);
        } else {
            points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, start);
        }
    } else {
        const GE3DPoint &middle = unit->FUN_006178fb()->mAttackPoint;

        transformation.Apply(middle, start);
    }
    direction.SetX(target.GetX() - start.GetX());
    direction.SetY(target.GetY() - start.GetY());
    direction.SetZ(target.GetZ() - start.GetZ());
    mPath.SetStart(start);
    mPath.SetDirection(direction);
    direction.Normalize();
    FUN_004d8e4f(start);
}

EEE2DLinearProjectile::EEE2DLinearProjectile() : EEEffect2D(DAT_008d2668, kEffectLinearProjectile, false)
{
}

EEE2DLinearProjectile::~EEE2DLinearProjectile()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DLinearProjectile::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnProgress = mProgress;
        mDrawnFrame = mFrame;
        mDrawnLocation = mLocation;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DLinearProjectile::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mFrame = mGraphic->mFirstFrames[0];
    mTime = 0.0f;
    mDrawnFrame = 0;
    SetRadius(mEffect->GetField_7c());
    mSpeed = (float)((U32)mEffect->mField_8c * 0.00001f) / mPath.GetDirection().GetMagnitude();
    return result;
}

S32 EEE2DLinearProjectile::Slot18()
{
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();

    GETexture *texture = mGraphic->mTextures[0];

    texture->SetFrame(mDrawnFrame);
    material->SetTexture(texture, screen);

    const GE3DPoint &point = mDrawnLocation;

    FUN_0050fb71(point, fog, left);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DLinearProjectile::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mProgress);

    if (result == keseOK) {
        result = file->Read(mSpeed);
        if (result == keseOK) {
            result = mPath.Load(*file);
            if (result == keseOK) {
                result = file->Read(mTime);
                if (result == keseOK) {
                    result = file->Read(mFrame);
                    if (result == keseOK)
                        result = mPath.Load(*file);
                }
            }
        }
    }
    return result;
}

S32 EEE2DLinearProjectile::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mProgress);

    if (result == keseOK) {
        result = file->Write(mSpeed);
        if (result == keseOK) {
            result = mPath.Save(*file);
            if (result == keseOK) {
                result = file->Write(mTime);
                if (result == keseOK) {
                    result = file->Write(mFrame);
                    if (result == keseOK)
                        result = mPath.Save(*file);
                }
            }
        }
    }
    return result;
}

S32 EEE2DLinearProjectile::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint location;
    S32 frame = mFrame;
    U32 frameTime = mGraphic->mField_84[0];
    U32 frameCount = mGraphic->mFrameCounts[0];
    float &theTime = mTime;
    KEPT time = theTime;

    KEPT progress = gPhysicsThread->GetTickTime() * mSpeed + mProgress;
    mProgress = progress;
    if (progress <= 1.0f) {
        U32 newFrame = frame;

        KEPT newTime = gPhysicsThread->GetTickTime() + time;

        if (newTime >= frameTime) {
            newFrame = URound(newTime / frameTime);
            newTime = (float)newTime - newFrame * frameTime;
            newFrame = (newFrame + frame) % frameCount;
        }
        mFrame = newFrame;
        mTime = newTime;
        mPath.GetPointAt(mProgress, location);
        FUN_004d8e4f(location);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
