#include "EEE3DLinearProjectile.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EEOrbital.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "UnitAIWords.h"

#define kTwoPi 6.2831855f

UString EEE3DLinearProjectile::DAT_008d2470("EEE3DLinearProjectile-Data");

EEE3DLinearProjectile::EEE3DLinearProjectile(const GE3DPoint &start, const GE3DPoint &end, EEGraphicEffect *effect)
    : EEEffect3D(NULL, effect, kEffectSolidProjectile, false)
{
    GETransformation transformation;
    float speed = (U32)mEffect->mField_8c;
    GEVector direction;

    mGraphic = NULL;
    mProgress = 0.0f;
    mDrawnProgress = 0.0f;
    direction.SetX(end.GetX() - start.GetX());
    direction.SetY(end.GetY() - start.GetY());
    direction.SetZ(end.GetZ() - start.GetZ());
    mPath.SetStart(start);
    mPath.SetDirection(direction);
    transformation.SetPosition(start);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    float variation = (FUN_004f8c9c() - 0.5f) * speed * 0.25f;

    mSpeed = 1000.0f / (speed + variation) * 0.001f;
}

EEE3DLinearProjectile::EEE3DLinearProjectile() : EEEffect3D(kEffectSolidProjectile)
{
}

EEE3DLinearProjectile::~EEE3DLinearProjectile()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    for (S32 i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
}

S32 EEE3DLinearProjectile::FUN_004f8512(List *lists)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnProgress = mProgress;
        mTransformation.GetPosition(mDrawnLocation);
        for (S32 i = 0; i < mOrbitalCount; i++)
            mDrawnAngles[i] = mOrbitals[i]->GetAngle();

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE3DLinearProjectile::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++) {
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
        mOrbitals[i]->SetAngle(FUN_004f8c9c() * kTwoPi);
    }
    return result;
}

S32 EEE3DLinearProjectile::Slot14()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    GETransformation orbital;
    GETransformation transformation;
    U32 screen = DAT_00919428;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_005048bf();
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    model->SetGraphicsScale(size);
    for (S32 i = 0; i < mOrbitalCount; i++) {
        orbital.SetOrientationYPR(mDrawnAngles[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(orbital);
    }
    model->SetTexture(mGraphic->mTextures[0], screen);
    model->PrepareTransforms();

    S32 result;

    if (mDrawnProgress >= 0.8f) {
        model->SetOpacity((1.0f - mDrawnProgress) * 5.0f);

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        model->SetOpacity(1.0f);
    } else {
        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    return result;
}

S32 EEE3DLinearProjectile::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++) {
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
        mOrbitals[i]->SetAngle(FUN_004f8c9c() * kTwoPi);
    }

    S32 result = file->Read(mProgress);

    if (result == keseOK) {
        result = file->Read(mSpeed);
        if (result == keseOK)
            result = mPath.Load(*file);
    }
    return result;
}

S32 EEE3DLinearProjectile::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mProgress);

    if (result == keseOK) {
        result = file->Write(mSpeed);
        if (result == keseOK)
            result = mPath.Save(*file);
    }
    return result;
}

S32 EEE3DLinearProjectile::Slot4c()
{
    GETransformation transformation;
    GE3DPoint location;
    S32 result = keseOK;

    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals[i]->FUN_005f8fcc();
    mProgress += gPhysicsThread->GetTickTime() * mSpeed;
    if (mProgress <= 1.0f) {
        mPath.GetPointAt(mProgress, location);
        transformation.SetPosition(location);
        SetTransformation(transformation);
    } else {
        result = kEffectIsOver;
        mProgress = 1.0f;
    }
    return result;
}
