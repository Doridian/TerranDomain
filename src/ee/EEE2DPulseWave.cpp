#include "EEE2DPulseWave.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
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

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DPulseWave::Slot30()
{
    SetRadius(mEffect->GetField_7c());
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mWidth = mEffect->mField_b4;
    return result;
}

S32 EEE2DPulseWave::Slot18()
{
    GETransformation transformation(false);
    U32 screen = DAT_00919428;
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

    float size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnWidth;

    transformation.SetOrientationYPR(EEWorld::DAT_00918300.mUnknownc4, 0.0f, 0.0f);
    transformation.SetX(mLocation.GetX());
    transformation.SetY(mLocation.GetY());
    transformation.SetZ(mLocation.GetZ() + 0.2f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    FUN_0050fb71(mLocation, fog, left);
    if (mDrawnAge >= 0.9f) {
        left = (1.0f - mDrawnAge) * left;
        left += left;
    }
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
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
    if (mUnit->mHitPoints <= 0)
        return kEffectIsOver;

    U32 duration = mEffect->mField_8c;

    mAge += gPhysicsThread->GetTickTime() / duration;
    if (mAge > 1.0f)
        return kEffectIsOver;

    GE3DPoint location(mUnit->GetComplexUnit()->mModel.GetLocation());

    mLocation = location;
    FUN_004f984d(location);
    if (mIsShrinking) {
        float width = mWidth - mEffect->mField_ac;

        mWidth = width > mEffect->mField_b0 ? width : mEffect->mField_b0;
        mIsShrinking = mWidth != mEffect->mField_b0;
    } else if (mUnit->mHitPoints < mHitPoints) {
        mIsShrinking = true;
        mWidth = mEffect->mField_b4;
    } else {
        float width = mEffect->mField_ac + mWidth;

        mWidth = width < mEffect->mField_b4 ? width : mEffect->mField_b4;
    }
    mHitPoints = mUnit->mHitPoints;
    return keseOK;
}
