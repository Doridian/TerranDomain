#include "EEE3DHurricane.h"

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
#include "MinMax.h"
#include "ModelPoints.h"
#include "UnitAIWords.h"

UString EEE3DHurricane::DAT_008d2458("EEE3DHurricane-Data");

EEE3DHurricane::EEE3DHurricane(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectHurricane, false)
{
    mGraphic = NULL;
    mSound = NULL;
}

EEE3DHurricane::EEE3DHurricane() : EEEffect3D(kEffectHurricane)
{
    mSound = NULL;
}

EEE3DHurricane::~EEE3DHurricane()
{
    FUN_004e868e();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    for (S32 i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
}

S32 EEE3DHurricane::FUN_004f8512(List *lists)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnScale = mScale;
        mTransformation.GetPosition(mDrawnLocation);
        for (S32 i = 0; i < mOrbitalCount; i++)
            mDrawnAngles[i] = mOrbitals[i]->GetAngle();

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

void EEE3DHurricane::FUN_004e7ed2(GE3DPoint &location)
{
    GETransformation transformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    ModelPoints_00570597 *points = mEffect->mGraphic->FUN_004d291f(0, 6);
    float scale = mEffect->mField_7c;
    U32 frame = mFrame;

    if (points != NULL && points->GetCount() != 0) {
        U32 point = URound(FUN_004f8c9c() * points->GetCount());

        if (point == points->GetCount())
            point = points->GetCount() - 1;
        points->FUN_004daa16(transformation, scale);
        points->GetConstPoint(point)->FUN_004d4ec4(frame, transformation, location);
    }
}

S32 EEE3DHurricane::Slot30()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    U32 firstFrame = mGraphic->mFirstFrames[13];

    mTime = 0.0f;
    mUntilOther = 0.0f;
    mFrame = firstFrame;
    mDrawnFrame = 0;
    mScale = 0.1f;
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
    SetTransformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    mRadius = mEffect->GetField_7c();
    return result;
}

S32 EEE3DHurricane::Slot18()
{
    GETransformation transformation;
    GETransformation orbital;
    U32 screen = DAT_00919428;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();
    U32 culling = DAT_00919794->GetCulling();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetCulling(1);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsScale(size * mDrawnScale);
    for (S32 i = 0; i < mOrbitalCount; i++) {
        orbital.SetOrientationYPR(mDrawnAngles[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(orbital);
    }
    model->SetTexture(mGraphic->mTextures[0], screen);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetCulling(culling);
    return result;
}

S32 EEE3DHurricane::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));

    S32 result = file->Read(mTime);

    if (result == keseOK) {
        result = file->Read(mFrame);
        if (result == keseOK) {
            result = file->Read(mUntilOther);
            if (result == keseOK) {
                result = file->Read(mAge);
                if (result == keseOK)
                    result = file->Read(mScale);
            }
        }
    }
    return result;
}

S32 EEE3DHurricane::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK) {
        result = file->Write(mFrame);
        if (result == keseOK) {
            result = file->Write(mUntilOther);
            if (result == keseOK) {
                result = file->Write(mAge);
                if (result == keseOK)
                    result = file->Write(mScale);
            }
        }
    }
    return result;
}

S32 EEE3DHurricane::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint location;
    GE3DPoint otherLocation;
    float time = mTime;
    float tickTime = gPhysicsThread->GetTickTime();
    U32 frameTime = mGraphic->mField_84[13];
    U32 frameCount = mGraphic->mFrameCounts[13];
    U32 frame = mFrame;
    U32 newFrame = frame;
    bool isAtStart;

    if (frame == mGraphic->mFirstFrames[0] && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    if (mUnit->mHitPoints == 0) {
        if (!(mScale > 0.1f)) {
            result = kEffectIsOver;
        } else {
            float scale = mScale - tickTime * 0.0005f;

            mScale = 0.1f > scale ? 0.1f : scale;
        }
    } else {
        mAge += tickTime / (U32)mEffect->mField_8c;
        if (mAge < (U32)mEffect->mField_8c * 0.3f)
            mScale = 1.0f < tickTime * 0.0005f + mScale ? 1.0f : tickTime * 0.0005f + mScale;
        else
            mScale = 1.0f;

        const GETransformation &transformation = mUnit->GetComplexUnit()->mModel.GetLocation();

        mTransformation = transformation;
        FUN_004f9927(transformation);
        time += tickTime;
        mUntilOther -= tickTime;
        if (mUntilOther <= 0.0f && mEffect->mField_9c.mEffect != NULL) {
            FUN_004e7ed2(otherLocation);
            result = EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(otherLocation, mEffect->GetField_9c(), 0);

            S32 least = mEffect->mField_90;
            S32 range = mEffect->mField_94;

            mUntilOther = (0.5f - FUN_004f8c9c()) * range + least;
        }
        if (time >= frameTime) {
            U32 frames = URound(time / frameTime);

            time -= frames * frameTime;
            newFrame = (frames + frame) % frameCount;
        }
        mTime = time;
        mFrame = newFrame;
        for (S32 i = 0; i < mOrbitalCount; i++)
            mOrbitals[i]->FUN_005f8fcc();

        bool isNew = isAtStart || newFrame != frame;

        FUN_004e86dd(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
        if (mSound != NULL)
            mSound->Dereference();
    }
    return result;
}

void EEE3DHurricane::FUN_004e86b3()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE3DHurricane::FUN_004e86dd(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004e86b3();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE3DHurricane::FUN_004e868e()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004e86b3();
    }
}
