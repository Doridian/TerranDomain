#include "EEE3DScreenFlash.h"

#include "../ee/Class_0052aa81.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EERenderObject.h"
#include "../ee/EEUnit.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"

EEE3DScreenFlash::EEE3DScreenFlash(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectScreenFlash, false), mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f)
{
}

EEE3DScreenFlash::EEE3DScreenFlash() : EEEffect3D(kEffectScreenFlash), mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f)
{
}

EEE3DScreenFlash::~EEE3DScreenFlash()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DScreenFlash::Slot30()
{
    GETransformation transformation;
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    mUnit->FUN_00616b0c(location);
    transformation.SetPosition(location);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DScreenFlash::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        lists[kEffectsWithWater][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

// As the flash of EEE3DNuclearExplosion::Slot18
S32 EEE3DScreenFlash::Slot18()
{
    GETransformation transformation(EEWorld::DAT_00918300.mUnknown1c);
    GE3DPoint location(mTransformation);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *square = DAT_008d2668;
    GEMaterial *material = square->GetMaterial(0);
    float left;

    DAT_00919794->SetAlphaTestingRefValue(mEffect->GetAlphaReference(), screen);

    U32 fog = DAT_00919794->GetFog(screen);

    EERenderObject::FUN_0050496b();
    FUN_0050fb71(location, fog, left);
    left *= 1.0f - mDrawnAge * mDrawnAge;
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    DAT_008d2768.SetDepthRange(0.0f, 0.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLess, screen);
    material->SetColor(GEColor(1.0f, 1.0f, 1.0f));
    material->SetOpacity(1.0f);
    transformation.SetX(location.GetX());
    transformation.SetY(location.GetY());
    transformation.SetZ(location.GetZ());
    square->SetGraphicsPostModelTransform(transformation);
    square->SetGraphicsScale(mEffect->GetField_7c());
    material->SetTexture(mGraphic->mTextures[0], screen);
    square->PrepareTransforms();

    S32 result = DAT_00919794->Draw(square, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);

    DAT_00919794->SetFog(fog, screen);
    DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    return result;
}

S32 EEE3DScreenFlash::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    if (result == keseOK)
        result = file->Read(mAge);
    return result;
}

S32 EEE3DScreenFlash::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK)
        result = file->Write(mAge);
    return result;
}

S32 EEE3DScreenFlash::Slot4c()
{
    mAge += gPhysicsThread->GetUnknown8c() * 1000.0f / mEffect->mField_8c;
    return mAge >= 1.0f ? kEffectIsOver : keseOK;
}
