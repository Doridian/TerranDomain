#include "EEE2DPlasmaPulse.h"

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

UString EEE2DPlasmaPulse::DAT_008d2260("EEE2DPlasmaPulse-Data");

EEE2DPlasmaPulse::EEE2DPlasmaPulse(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectPlasmaPulse, false), mGraphic(NULL), mSound(NULL)
{
}

EEE2DPlasmaPulse::EEE2DPlasmaPulse() : EEEffect2D(DAT_008d2668, kEffectPlasmaPulse, false)
{
    mSound = NULL;
}

EEE2DPlasmaPulse::~EEE2DPlasmaPulse()
{
    FUN_004ded8a();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DPlasmaPulse::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnLocation = mLocation;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DPlasmaPulse::Slot30()
{
    GE3DPoint location;

    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mFrame = mGraphic->mFirstFrames[0];
    mTime = 0.0f;
    mDrawnFrame = 0;

    const GEPhysicalModel &model = mUnit->GetComplexUnit()->mModel;

    location.SetX(model.GetLocation().GetX());
    location.SetY(model.GetLocation().GetY());
    location.SetZ(model.GetLocation().GetZ());
    FUN_004d8e4f(location);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DPlasmaPulse::Slot18()
{
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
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

    texture->SetFrame(mDrawnFrame);
    material->SetTexture(texture, screen);

    const GE3DPoint &point = mDrawnLocation;

    FUN_0050fb71(point, fog, left);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DPlasmaPulse::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mTime);

    if (result == keseOK)
        result = file->Read(mFrame);
    return result;
}

S32 EEE2DPlasmaPulse::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK)
        result = file->Write(mFrame);
    return result;
}

S32 EEE2DPlasmaPulse::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint location;
    KEPT time = mTime;
    U32 frameTime = mGraphic->mField_84[0];
    U32 frameCount = mGraphic->mFrameCounts[0];
    U32 frame = mFrame;
    U32 firstFrame = mGraphic->mFirstFrames[0];
    U32 newFrame = frame;
    bool isAtStart;

    if (frame == firstFrame && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    if (mUnit->mHitPoints == 0) {
        result = kEffectIsOver;
    } else {
        const GEPhysicalModel &model = mUnit->GetComplexUnit()->mModel;

        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
        FUN_004d8e4f(location);
        time += gPhysicsThread->GetTickTime();
        if (time >= frameTime) {
            newFrame = URound(time / frameTime);
            time = (float)time - newFrame * frameTime;
            newFrame = (newFrame + frame) % frameCount;
        }
        mFrame = newFrame;
        mTime = time;

        bool isNew = isAtStart || newFrame != frame;

        FUN_004dedd0(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
        if (mSound != NULL)
            mSound->Dereference();
    }
    return result;
}

void EEE2DPlasmaPulse::FUN_004dedac()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE2DPlasmaPulse::FUN_004dedd0(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004dedac();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE2DPlasmaPulse::FUN_004ded8a()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004dedac();
    }
}
