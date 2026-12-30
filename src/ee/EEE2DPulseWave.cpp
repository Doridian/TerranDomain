#define GE3DPOINT_ASSIGN_IMPORTED
#include "EEE2DPulseWave.h"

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

UString EEE2DPulseWave::DAT_008d2278("EEE2DPulseWave-Data");

EEE2DPulseWave::EEE2DPulseWave(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2664, kEffectPulseWave, false), mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f), mIsShrinking(false)
{
    mWidth = 0.0f;
}

EEE2DPulseWave::EEE2DPulseWave() : EEEffect2D(DAT_008d2664, kEffectPulseWave, false)
{
}

EEE2DPulseWave::~EEE2DPulseWave()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DPulseWave::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnWidth = mWidth;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DPulseWave::Slot30()
{
    SetRadius(mEffect->GetField_7c());
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mWidth = mEffect->GetField_b4();
    return result;
}

S32 EEE2DPulseWave::Slot18()
{
    GETransformation transformation = false;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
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

    material->SetTexture(texture, screen);

    KEPT count = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnWidth;
    float size = count;

    transformation.SetOrientationYPR(EEWorld::DAT_00918300.GetUnknownc4(), 0.0f, 0.0f);
    const GE3DPoint &point = mLocation;

    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
    transformation.SetZ(transformation.GetZ() + 0.2f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    FUN_0050fb71(point, fog, left);
    if (mDrawnAge < 0.9f) {
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    } else {
        KEPT faded = (1.0f - mDrawnAge) * left;

        DAT_00919794->SetAmbientColor(GEColor(faded + faded, faded + faded, faded + faded), screen);
    }
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DPulseWave::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mAge);

    if (result == keseOK) {
        result = file->Read(mWidth);
        if (result == keseOK) {
            result = file->Read(mHitPoints);
            if (result == keseOK)
                result = file->Read(mIsShrinking);
        }
    }
    return result;
}

S32 EEE2DPulseWave::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAge);

    if (result == keseOK) {
        result = file->Write(mWidth);
        if (result == keseOK) {
            result = file->Write(mHitPoints);
            if (result == keseOK)
                result = file->Write(mIsShrinking);
        }
    }
    return result;
}

S32 EEE2DPulseWave::Slot4c()
{
    S32 result = keseOK;

    if (mUnit->mHitPoints > 0) {
        U32 duration = mEffect->GetField_8c();

        KEPT age = gPhysicsThread->GetTickTime() / duration + mAge;
        mAge = age;
        if (age <= 1.0f) {
            GE3DPoint location(mUnit->GetComplexUnit()->mModel.GetLocation());

            FUN_004d8e4f(location);
            if (mIsShrinking) {
                KEPT width = mWidth - mEffect->GetField_ac();

                KEPT newWidth = mEffect->GetField_b0() > width ? mEffect->GetField_b0() : width;
                mWidth = newWidth;
                mIsShrinking = newWidth != mEffect->GetField_b0();
            } else if (mHitPoints > mUnit->mHitPoints) {
                mWidth = mEffect->GetField_b4();
                mIsShrinking = true;
            } else {
                KEPT width = mWidth + mEffect->GetField_ac();

                mWidth = mEffect->GetField_b4() < width ? mEffect->GetField_b4() : width;
            }
            mHitPoints = mUnit->mHitPoints;
        } else {
            result = kEffectIsOver;
        }
    } else {
        result = kEffectIsOver;
    }
    return result;
}
