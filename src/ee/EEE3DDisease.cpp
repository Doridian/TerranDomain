#include "EEE3DDisease.h"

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

UString EEE3DDisease::DAT_008d23e0("EEE3DDisease-Data");

EEE3DDisease::EEE3DDisease(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectDisease, false)
{
    mGraphic = NULL;
    mSound = NULL;
}

EEE3DDisease::EEE3DDisease() : EEEffect3D(kEffectDisease)
{
    mSound = NULL;
}

EEE3DDisease::~EEE3DDisease()
{
    FUN_004e3e3b();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    for (S32 i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
}

S32 EEE3DDisease::FUN_004f8512(List *lists)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnAge = mAge;
        mTransformation.GetPosition(mDrawnLocation);
        for (S32 i = 0; i < mOrbitalCount; i++)
            mDrawnAngles[i] = mOrbitals[i]->GetAngle();

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE3DDisease::Slot30()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    U32 firstFrame = mGraphic->mFirstFrames[13];

    mTime = 0.0f;
    mFrame = firstFrame;
    mAge = 0.0f;
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
    SetTransformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    mRadius = mEffect->GetField_7c();
    mSound = NULL;
    return result;
}

S32 EEE3DDisease::Slot14()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    GETransformation transformation;
    GETransformation orbital;
    U32 screen = DAT_00919428;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsScale(size);
    for (S32 i = 0; i < mOrbitalCount; i++) {
        orbital.SetOrientationYPR(mDrawnAngles[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(orbital);
    }
    model->PrepareTransforms();
    model->SetTexture(mGraphic->mTextures[0], screen);

    S32 result;

    if (mDrawnAge >= 0.9f) {
        model->SetOpacity((1.0f - mDrawnAge) * 10.0f);

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        model->SetOpacity(1.0f);
    } else {
        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    return result;
}

S32 EEE3DDisease::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));

    S32 result = file->Read(mTime);
    if (result == keseOK)
        result = file->Read(mFrame);
    result = file->Read(mAge);
    return result;
}

S32 EEE3DDisease::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK) {
        result = file->Write(mFrame);
        if (result == keseOK)
            result = file->Write(mAge);
    }
    return result;
}

S32 EEE3DDisease::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint location;
    float time = mTime;
    U32 frameTime = mGraphic->mField_84[13];
    U32 frameCount = mGraphic->mFrameCounts[13];
    U32 frame = mFrame;
    U32 newFrame = frame;
    bool isAtStart;

    if (frame == mGraphic->mFirstFrames[0] && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    if (mUnit->mHitPoints > 0) {
        mAge += gPhysicsThread->GetTickTime() / mEffect->GetField_8c();
        if (mAge <= 1.0f) {
            const GETransformation &transformation = mUnit->GetComplexUnit()->mModel.GetLocation();

            mTransformation = transformation;
            FUN_004f9927(transformation);
            time += gPhysicsThread->GetTickTime();
            if (time >= frameTime) {
                U32 frames = URound(time / frameTime);

                time -= frames * frameTime;
                newFrame = (frames + frame) % frameCount;
            }
            mTime = time;
            mFrame = newFrame;
            for (S32 i = 0; i < mOrbitalCount; i++)
                (*(mOrbitals.begin() + i))->FUN_005f8fcc();

            bool isNew = isAtStart || newFrame != frame;

            const GEPhysicalModel &model = mUnit->GetComplexUnit()->mModel;

            location.SetX(model.GetLocation().GetX());
            location.SetY(model.GetLocation().GetY());
            location.SetZ(model.GetLocation().GetZ());
            FUN_004e3e8a(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
            if (mSound != NULL)
                mSound->Dereference();
        } else {
            result = kEffectIsOver;
        }
    } else {
        result = kEffectIsOver;
    }
    return result;
}

void EEE3DDisease::FUN_004e3e3b()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004e3e60();
    }
}

void EEE3DDisease::FUN_004e3e60()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE3DDisease::FUN_004e3e8a(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004e3e60();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}
