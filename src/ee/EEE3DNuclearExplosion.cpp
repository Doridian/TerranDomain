#include "EEE3DNuclearExplosion.h"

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

UString EEE3DNuclearExplosion::DAT_008d2488("EEE3DNuclearExplosion-Data");

EEE3DNuclearExplosion::EEE3DNuclearExplosion(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectNuclearExplosion, false)
{
    mGraphic = NULL;
    mFlashAge = 0.0f;
    mAge = 0.0f;
}

EEE3DNuclearExplosion::EEE3DNuclearExplosion() : EEEffect3D(kEffectNuclearExplosion)
{
}

EEE3DNuclearExplosion::~EEE3DNuclearExplosion()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DNuclearExplosion::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFlashAge = mFlashAge;
        mDrawnAge = mAge;
        mDrawnStep = mStep;
        mStep = 0.0f;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DNuclearExplosion::Slot30()
{
    GETransformation transformation;
    GE3DPoint location;

    if (mUnit->mLink != NULL) {
        mUnit->GetComplexUnit()->FUN_00616b0c(location);
    } else {
        location.SetX(mUnit->mClass->mField_194 * 0.5f + mUnit->mTileX);
        location.SetY(mUnit->mClass->mField_194 * 0.5f + mUnit->mTileY);
    }
    location.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(location.GetX(), location.GetY()));
    if (location.GetZ() < 0.0f)
        location.SetZ(0.0f);
    transformation.SetPosition(location);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DNuclearExplosion::Slot18()
{
    GETransformation transformation;
    GETransformation outerTransformation;
    GETransformation flashTransformation(EEWorld::DAT_00918300.mUnknown1c);
    GETextureCoordinate coordinate;
    GE3DPoint location;
    GEModel *square = DAT_008d2668;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *inner = mGraphic->mModels[11];
    GEModel *outer = mGraphic->mModels[9];
    float size = mEffect->GetField_78();
    float opacity = 1.0f - GetDrawnAge() * GetDrawnAge();
    float flashSize = mEffect->GetField_7c();
#ifdef PORT
    mMoved += opacity * mDrawnStep;             // its own: the models are all such explosions'
    mDrawnStep = 0.0f;                          // for the next picture of the same tick
    float moved = mMoved;
#else
    float moved = opacity * mDrawnStep;
#endif
    KEPT age = 1.0f - mDrawnAge;
    float grown = (1.0f - age * age) * size * 0.5f;
    float left;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    inner->GetMaterial(0)->SetTexture(mGraphic->mTextures[9], screen);
    outer->GetMaterial(0)->SetTexture(mGraphic->mTextures[9], screen);
    location.SetX(mTransformation.GetX());
    location.SetY(mTransformation.GetY());
    location.SetZ(mTransformation.GetZ());

    KEPT scale = (size - grown) / size;

    transformation.Scale(scale, scale, 1.0f);
    transformation.SetPosition(location.GetX() + transformation.GetX(), location.GetY() + transformation.GetY(), location.GetZ() + transformation.GetZ());
    inner->SetGraphicsPostModelTransform(transformation);
    inner->SetGraphicsScale(size);
    outerTransformation.SetPosition(location.GetX() + outerTransformation.GetX(), location.GetY() + outerTransformation.GetY(), location.GetZ() + outerTransformation.GetZ());
    outer->SetGraphicsPostModelTransform(outerTransformation);
    outer->SetGraphicsScale(grown + size);
    inner->SetOpacity(opacity);
    outer->SetOpacity(opacity);

    U32 i;

    for (i = 0; i < inner->GetVertexArray(0)->GetSize(); i++) {
        inner->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetV(coordinate.GetV() + moved);
        inner->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    for (i = 0; i < outer->GetVertexArray(0)->GetSize(); i++) {
        outer->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetV(coordinate.GetV() - moved);
        outer->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    inner->PrepareTransforms();
    DAT_00919794->Draw(inner, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
    outer->PrepareTransforms();
    DAT_00919794->Draw(outer, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
#ifdef PORT
    // and back, for the next explosion
    for (i = 0; i < inner->GetVertexArray(0)->GetSize(); i++) {
        inner->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetV(coordinate.GetV() - moved);
        inner->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    for (i = 0; i < outer->GetVertexArray(0)->GetSize(); i++) {
        outer->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetV(coordinate.GetV() + moved);
        outer->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
#endif

    EERenderObject::FUN_0050496b();
    FUN_0050fb71(location, fog, left);
    left = (1.0f - mDrawnFlashAge * mDrawnFlashAge) * left;
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    DAT_008d2768.SetDepthRange(0.0f, 0.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLess, screen);
    square->GetMaterial(0)->SetColor(GEColor(1.0f, 1.0f, 1.0f));
    square->GetMaterial(0)->SetOpacity(1.0f);
    flashTransformation.SetX(location.GetX());
    flashTransformation.SetY(location.GetY());
    flashTransformation.SetZ(location.GetZ());
    square->SetGraphicsPostModelTransform(flashTransformation);
    square->SetGraphicsScale(flashSize);
    square->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);
    square->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(square, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    return result;
}

S32 EEE3DNuclearExplosion::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mFlashAge);

    if (result == keseOK)
        result = file->Read(mAge);
    return result;
}

S32 EEE3DNuclearExplosion::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mFlashAge);

    if (result == keseOK)
        result = file->Write(mAge);
    return result;
}

S32 EEE3DNuclearExplosion::Slot4c()
{
    S32 result = keseOK;
    KEPT milliseconds = gPhysicsThread->GetUnknown8c() * 1000.0f;

    mFlashAge += milliseconds / (U32)mEffect->GetField_8c();
    mAge += milliseconds / mEffect->GetField_ac();
#ifdef PORT
    mStep += milliseconds / mEffect->GetField_b0();
#else
    mStep = milliseconds / mEffect->GetField_b0();
#endif
    if (mFlashAge > 1.0f)
        mFlashAge = 1.0f;
    if (mAge > 1.0f)
        result = kEffectIsOver;
    return result;
}
