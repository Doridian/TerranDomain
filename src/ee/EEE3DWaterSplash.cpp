#include "EEE3DWaterSplash.h"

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

UString EEE3DWaterSplash::DAT_008d25e0("EEE3DWaterSplashData");

EEE3DWaterSplash::EEE3DWaterSplash(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect3D(NULL, effect, kEffectWaterSplash, false)
{
    GETransformation transformation;

    transformation.SetX(location.GetX());
    transformation.SetY(location.GetY());
    transformation.SetZ(location.GetZ());
    SetTransformation(transformation);
    mAge = 0.0f;
}

EEE3DWaterSplash::EEE3DWaterSplash() : EEEffect3D(kEffectWaterSplash)
{
    mAge = 0.0f;
}

EEE3DWaterSplash::~EEE3DWaterSplash()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DWaterSplash::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DWaterSplash::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DWaterSplash::Slot18()
{
    GETransformation transformation(mTransformation);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mGraphic->mModel;
    float height = 1.0f - GetDrawnAge() * GetDrawnAge();
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    model->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);

    KEPT left = 1.0f - mDrawnAge;

    mDrawnAge = 1.0f - left * left;
    transformation.Scale(1.0f, 1.0f, height);

    KEPT size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnAge;

    if (size != 0.0f)
        model->SetGraphicsScale(size);
    else
        model->SetGraphicsScale(0.00001f);
    model->SetGraphicsPostModelTransform(transformation);

    model->SetOpacity(mDrawnAge >= 0.9f ? (1.0f - mDrawnAge) * 10.0f : 1.0f);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    return DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
}

S32 EEE3DWaterSplash::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    return file->Read(mAge);
}

S32 EEE3DWaterSplash::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);
    return file->Write(mAge);
}

S32 EEE3DWaterSplash::Slot4c()
{
    S32 result = keseOK;

    KEPT age = gPhysicsThread->GetUnknown8c() * 1000.0f / mEffect->GetField_8c() + mAge;
    mAge = age;
    if (age > 1.0f)
        result = kEffectIsOver;
    return result;
}
