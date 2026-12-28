#include "EEE2DVortex.h"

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

UString EEE2DVortex::DAT_008d22f0("EEE2DVortex-Data");

EEE2DVortex::EEE2DVortex(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2664, kEffectVortex, false)
{
    mGraphic = NULL;
    FUN_004d8e4f(location);
}

EEE2DVortex::EEE2DVortex() : EEEffect2D(DAT_008d2664, kEffectVortex, false)
{
}

EEE2DVortex::~EEE2DVortex()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DVortex::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnAge = mAge;
        mDrawnBlink = mBlink;
        mDrawnLocation = mLocation;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE2DVortex::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mAge = 0.0f;
    mBlink = 0.1f;
    mDrawnBlink = 0.1f;
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DVortex::Slot14()
{
    S32 i;
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.begin(), mPictures.begin(), mPictures.begin(), mPictures.begin(), mPictures.begin(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size();
    std::vector<U32> unused;
    GETransformation transformation;
    GETransformation turn;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();
    U32 screen = DAT_00919428;
    S32 result(keseOK);

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    transformation.SetX(mDrawnLocation.GetX());
    transformation.SetY(mDrawnLocation.GetY());
    transformation.SetZ(mDrawnLocation.GetZ());
    transformation.SetZ(transformation.GetZ() + 0.2f);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsScale(size);
    for (i = 0; i < mOrbitalCount; i++) {
        turn.SetOrientationYPR(mDrawnAngles.begin()[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(turn);
    }
    model->PrepareTransforms();
    model->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);
    if (mDrawnAge >= 0.9f) {
        model->SetOpacity((1.0f - mDrawnAge) * 10.0f);

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    model->SetOpacity(1.0f);
    return result;
}

S32 EEE2DVortex::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));

    S32 result = file->Read(mAge);

    if (result == keseOK)
        result = file->Read(mBlink);
    return result;
}

S32 EEE2DVortex::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAge);

    if (result == keseOK)
        result = file->Write(mBlink);
    return result;
}

S32 EEE2DVortex::Slot4c()
{
    S32 result = keseOK;
    U32 duration = mEffect->mField_8c;

    mAge += gPhysicsThread->GetTickTime() / duration;
    mBlink += gPhysicsThread->GetTickTime() * mEffect->GetField_ac();
    if (mBlink > 1.0f)
        mBlink -= 1.0f;
    if (mAge <= 1.0f) {
        if (mUnit != NULL && mUnit->GetComplexUnit() != NULL) {
            GE3DPoint location(mUnit->GetComplexUnit()->mModel.GetLocation());

            FUN_004d8e4f(location);
        }
        for (S32 i = 0; i < mOrbitalCount; i++)
            mOrbitals[i]->FUN_005f8fcc();
    } else {
        result = kEffectIsOver;
    }
    return result;
}
