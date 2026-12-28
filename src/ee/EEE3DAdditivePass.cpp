#include "EEE3DAdditivePass.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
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

UString EEE3DAdditivePass::DAT_008d2338("EEE3DAdditivePass-Data");

EEE3DAdditivePass::EEE3DAdditivePass(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectAdditivePass, false)
{
    mDrawnScale = 0.0f;
    mGraphic = NULL;
    mUnitGraphic = NULL;
    mScale = 0.0f;
    mDrawnFrame = 0;
    mDrawnAnimation = 0;
}

EEE3DAdditivePass::EEE3DAdditivePass() : EEEffect3D(kEffectAdditivePass)
{
}

EEE3DAdditivePass::~EEE3DAdditivePass()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    if (mUnitGraphic != NULL)
        mUnitGraphic->FUN_004d343b();
}

S32 EEE3DAdditivePass::FUN_004f8512(List *lists)
{
    EEUnit *unit = mUnit;
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnTransformation = mTransformation;
        mDrawnFrame = unit->GetComplexUnit()->mModel.GetFrame();
        mDrawnAnimation = unit->GetComplexUnit()->GetAnimation();
        mDrawnScale = mScale;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE3DAdditivePass::Slot30()
{
    EEUnit *unit = mUnit;

    mGraphic = FUN_004f8ca7();
    mUnitGraphic = unit->FUN_006178fb();
    mGraphic->FUN_004d29bc();

    S32 result = mUnitGraphic->FUN_004d29bc();

    mScale = unit->mUpgrade->GetField_e8();
    SetTransformation(unit->GetComplexUnit()->mModel.GetLocation());
    mRadius = mUnitGraphic->mModels[0]->GetBoundingRadius(0) * mScale;
    return result;
}

S32 EEE3DAdditivePass::Slot14()
{
    GE3DPoint location;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mUnitGraphic->mModels[mDrawnAnimation];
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

    const GETransformation &transformation = mDrawnTransformation;

    transformation.GetPosition(location);
    FUN_0050fb71(location, fog, left);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    model->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsScale(mDrawnScale);
    model->SetGraphicsPostModelTransform(transformation);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DAdditivePass::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        mGraphic = FUN_004f8ca7();
        result = mGraphic->FUN_004d29bc();
    }
    return result;
}

S32 EEE3DAdditivePass::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    if (result == keseOK) {
        mUnitGraphic = mUnit->FUN_006178fb();
        result = mUnitGraphic->FUN_004d29bc();
        mScale = mUnit->mUpgrade->GetField_e8();
    }
    return result;
}

S32 EEE3DAdditivePass::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    return EEEffect3D::FUN_004f97bc(major, minor, file);
}

S32 EEE3DAdditivePass::Slot4c()
{
    S32 result = keseOK;
    EEUnit *unit = mUnit;

    if (unit->mHitPoints == 0) {
        result = kEffectIsOver;
    } else {
        mScale = unit->mUpgrade->GetField_e8();
        SetTransformation(unit->GetComplexUnit()->mModel.GetLocation());
        mRadius = mUnitGraphic->mModels[0]->GetBoundingRadius(0) * mScale;
    }
    return result;
}
