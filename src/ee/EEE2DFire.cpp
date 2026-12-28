#define GERASTERIZER_GETFOG_IMPORTED

#include "EEE2DFire.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

UString EEE2DFire::DAT_008d2100("EEE2DFire-Data");

EEE2DFire::EEE2DFire(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectFire, false)
{
    mSound = NULL;
}

EEE2DFire::EEE2DFire() : EEEffect2D(DAT_008d2668, kEffectFire, false)
{
    mSound = NULL;
}

EEE2DFire::~EEE2DFire()
{
    FUN_004d9f94();
}

S32 EEE2DFire::FUN_004f8512(List *lists)
{
    EEUnit *unit = mUnit;
    float most = mEffect->GetField_b0();
    U32 count = mPictures.size();
    S32 result = EEEffect2D::FUN_004f8512(lists);
    GETexture *texture;

    if (result == keseOK) {
        for (U32 i = 0; i < count; i++)
            mPictures[i].mDrawnFrame = mPictures[i].mFrame;

        float left = (float)unit->mHitPoints / unit->mUpgrade->mHitPoints;

        if (left <= most && unit->mHitPoints > 0) {
            float share = 1.0f - left / most;

            mLastShown = URound(mPictures.size() * share) < (S32)mPictures.size() - 1 ? URound(mPictures.size() * share)
                                                                                       : (S32)mPictures.size() - 1;

        texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
        } else {
            result = 9;
        }
    }
    return result;
}

S32 EEE2DFire::Slot30()
{
    GE3DPoint location;
    float radius;
    float above = mEffect->GetField_7c() * 0.5f;

    FUN_004f9dfe(location, radius, 0.0f);

    U32 count = mPictures.size();

    for (U32 i = 0; i < count; i++) {
        mPictures[i].mLocation.SetZ(mPictures[i].mLocation.GetZ() + above);
        U32 firstFrame = mPictures[i].mGraphic->mFirstFrames[0];
        U32 frameCount = mPictures[i].mGraphic->mFrameCounts[0];

        mPictures[i].mFrame = FUN_004f8c62(0, frameCount - 1) + firstFrame;
    }
    FUN_004d8e4f(location);
    SetRadius(radius);
    return keseOK;
}

S32 EEE2DFire::Slot18()
{
    SPEND(4, EEGraphicEffect::DAT_008d1d40.size());
    GETransformation transformation;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
    S32 result = keseOK;
    U32 count = mLastShown + 1;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    float left;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    float yaw = EEWorld::DAT_00918300.mUnknownc4;

    transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();
    for (U32 i = 0; i < count && result == keseOK; i++) {
        GETexture *texture = mPictures[i].mGraphic->mTextures[0];

        U32 frame = mPictures[i].mDrawnFrame;

        texture->SetFrame(frame);
        material->SetTexture(texture, screen);
        FUN_0050fb71(mPictures[i].mLocation, fog, left);
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
        transformation.SetPosition(mPictures[i].mLocation);
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(size);
        model->PrepareTransforms();

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DFire::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    return file->Read(mLastShown);
}

S32 EEE2DFire::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);
    return file->Write(mLastShown);
}

S32 EEE2DFire::Slot4c()
{
    GE3DPoint location = FUN_004f8464();
    EEUnit *unit = mUnit;
    float most = mEffect->GetField_b0();
    S32 result = keseOK;
    U32 count = mPictures.size();

    if (mLocation != location)
        FUN_004d8e4f(location);
    if ((float)unit->mHitPoints / unit->mUpgrade->mHitPoints <= most && unit->mHitPoints > 0) {
        for (U32 i = 0; i < count; i++)
            FUN_004d9c6a(i);
    } else {
        result = kEffectIsOver;
    }
    return result;
}

void EEE2DFire::FUN_004d9c6a(U32 index)
{
    SPEND(2, mPictures.size());
    SPEND(2, mPictures.begin());
    GE3DPoint point;
    GE3DPoint location = mLocation;
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    float above = mEffect->GetField_7c() * 0.5f;
    float time = mPictures[index].mTime;
    U32 frame = mPictures[index].mFrame;
    U32 frameTime = mPictures[index].mGraphic->mField_84[0];
    U32 frameCount = mPictures[index].mGraphic->mFrameCounts[0];
    U32 firstFrame = mPictures[index].mGraphic->mFirstFrames[0];
    U32 newFrame = frame;
    bool isFirst = index == 0;
    bool isAtStart;

    if (mPictures[index].mFrame == firstFrame && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    if (unit != NULL) {
        if (mPictures[index].mPoint != kNotOnAPoint) {
            GEModel *model = unit->FUN_006178fb()->mModel;
            U32 unitFrame = unit->mModel.GetFrame();

            point = model->GetTagPoint(mPictures[index].mPoint, unitFrame);
        }
        unit->mModel.GetLocation().Apply(point, mPictures[index].mLocation);
        mPictures[index].mLocation.SetZ(mPictures[index].mLocation.GetZ() + above);
    }
    time += gPhysicsThread->GetTickTime();
    if (time >= frameTime) {
        newFrame = URound(time / frameTime);
        time -= newFrame * frameTime;
        newFrame = (newFrame + frame) % frameCount;
    }
    mPictures[index].mFrame = newFrame;
    mPictures[index].mTime = time;
    if (isFirst) {
        bool isNew = isAtStart || newFrame != frame;

        FUN_004d9607(FUN_0053bfa4(location, mPictures[0].mGraphic, 0, mSound, newFrame, isNew));
        if (mSound != NULL)
            mSound->Dereference();
    }
}

void EEE2DFire::FUN_004d95e3()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE2DFire::FUN_004d9607(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004d95e3();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE2DFire::FUN_004d9f94()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004d95e3();
    }
}
