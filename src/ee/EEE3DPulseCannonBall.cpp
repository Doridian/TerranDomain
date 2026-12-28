#include "EEE3DPulseCannonBall.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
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
#include "UnitAIWords.h"

UString EEE3DPulseCannonBall::DAT_008d2508("EEE3DPulseCannonBall-Data");

EEE3DPulseCannonBall::EEE3DPulseCannonBall(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 kind, S32)
    : EEEffect3D(unit, effect, kind, false)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    GE3DPoint start;
    GETransformation transformation;
    GETransformation unitTransformation(unit->GetComplexUnit()->mModel.GetLocation());
    GEVector direction;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    EEGraphicObject *mounts = unit->FUN_006178fb();
    ModelPoints_00570597 *points = mounts->mWeaponMounts[animation];
    float scale = unit->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    mProgress = 0.0f;
    mGraphic = NULL;
    mDrawnProgress = 0.0f;
    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(unitTransformation, scale);
        if (graphic->GetTurretCount() > 0) {
            GETransformation turn(false);
            U32 turret;

            turn.MakeIdentity();
            if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
                turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
            points->GetPoint(weapon)->FUN_004d4f4b(frame, unitTransformation, turn, start);
        } else {
            points->GetConstPoint(weapon)->FUN_004d4ec4(frame, unitTransformation, start);
        }
    } else {
        const GE3DPoint &middle = unit->FUN_006178fb()->mAttackPoint;

        unitTransformation.Apply(middle, start);
    }
    direction.SetX(target.GetX() - start.GetX());
    direction.SetY(target.GetY() - start.GetY());
    direction.SetZ(target.GetZ() - start.GetZ());
    mPath.SetStart(start);
    mPath.SetDirection(direction);
    direction.Normalize();

    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    float pitch = UMArcCos(-direction.GetZ()) - kPi / 2.0f;

    transformation.SetPosition(start);
    transformation.SetOrientationYPR(yaw, pitch, 0.0f);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    mSpeed = (U32)mEffect->GetField_8c() * 0.00001f / mPath.GetDirection().GetMagnitude();
    mSize = 1.0f;
    mOtherSize = 0.1f;
}

EEE3DPulseCannonBall::EEE3DPulseCannonBall(U32 kind) : EEEffect3D(kind)
{
}

EEE3DPulseCannonBall::~EEE3DPulseCannonBall()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DPulseCannonBall::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnProgress = mProgress;
        mDrawnSize = mSize;
        mDrawnOtherSize = mOtherSize;
        mTransformation.GetPosition(mDrawnLocation);

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DPulseCannonBall::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DPulseCannonBall::Slot18()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    GETransformation transformation = mTransformation;
    GETransformation otherTransformation = transformation;
    U32 screen = DAT_00919428;
    GEModel *model = mGraphic->mModel;
    GEModel *other = mGraphic->mModels[1];
    GEMaterial *material = model->GetMaterial(0);
    GEMaterial *otherMaterial = other->GetMaterial(0);
    float size = mEffect->GetField_7c();
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    rasterizer = DAT_00919794;

    U32 fog = rasterizer->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();
    material->SetTexture(mGraphic->mTextures[0], screen);
    FUN_0050fb71(mDrawnLocation, fog, left);
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size * mDrawnSize);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    model->PrepareTransforms();
    DAT_00919794->Draw(model, screen, 1.0f, DAT_00919461);
    otherTransformation.SetPosition(mDrawnLocation);
    other->SetGraphicsPostModelTransform(otherTransformation);
    other->SetGraphicsScale(size * mDrawnOtherSize);
    otherMaterial->SetTexture(mGraphic->mTextures[0], screen);
    other->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(other, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DPulseCannonBall::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mProgress);

    if (result == keseOK) {
        result = file->Read(mSpeed);
        if (result == keseOK) {
            result = mPath.Load(*file);
            if (result == keseOK) {
                result = file->Read(mSize);
                if (result == keseOK)
                    result = file->Read(mOtherSize);
            }
        }
    }
    return result;
}

S32 EEE3DPulseCannonBall::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mProgress);

    if (result == keseOK) {
        result = file->Write(mSpeed);
        if (result == keseOK) {
            result = mPath.Save(*file);
            if (result == keseOK) {
                result = file->Write(mSize);
                if (result == keseOK)
                    result = file->Write(mOtherSize);
            }
        }
    }
    return result;
}

S32 EEE3DPulseCannonBall::Slot4c()
{
    GETransformation transformation(mTransformation);
    GE3DPoint location;
    S32 result = keseOK;

    mProgress += gPhysicsThread->GetTickTime() * mSpeed;
    if (mProgress <= 1.0f) {
        mPath.GetPointAt(mProgress, location);
        transformation.SetPosition(location);
        SetTransformation(transformation);
        if (mProgress > 0.9f) {
            mSize = 1.25f;
        } else if (mProgress > 0.8f) {
            mSize = 1.0f;
        } else if (mProgress > 0.7f) {
            mSize = 1.25f;
        } else if (mProgress > 0.6f) {
            mSize = 1.0f;
        } else if (mProgress > 0.5f) {
            mSize = 1.25f;
        } else if (mProgress > 0.4f) {
            mSize = 1.0f;
        } else if (mProgress > 0.3f) {
            mSize = 1.25f;
        } else if (mProgress > 0.2f) {
            mSize = 1.0f;
        } else if (mProgress > 0.1f) {
            mSize = 1.25f;
            mOtherSize = 0.1f;
        }
    } else if (mProgress < 1.5f) {
        if (mProgress > 1.4f) {
            mSize = 32.0f;
            mOtherSize = 0.1f;
        } else if (mProgress > 1.3f) {
            mSize = 16.0f;
            mOtherSize = 0.5f;
        } else if (mProgress > 1.2f) {
            mSize = 8.0f;
            mOtherSize = 1.0f;
        } else if (mProgress > 1.1f) {
            mSize = 4.0f;
            mOtherSize = 1.5f;
        } else {
            mSize = 2.0f;
            mOtherSize = 2.0f;
        }
    } else {
        result = kEffectIsOver;
    }
    return result;
}
