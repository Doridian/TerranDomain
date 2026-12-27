#include "EEE2DExplosion.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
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

EEE2DExplosion::EEE2DExplosion(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectExplosion, false)
{
    mSound = NULL;
}

EEE2DExplosion::EEE2DExplosion() : EEEffect2D(DAT_008d2668, kEffectExplosion, false)
{
    mSound = NULL;
}

EEE2DExplosion::~EEE2DExplosion()
{
    FUN_004d9f94();
}

S32 EEE2DExplosion::FUN_004f8512(List *lists)
{
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size();
    U32 count = mPictures.size();
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        for (U32 i = 0; i < count; i++)
            mPictures[i].mDrawnFrame = mPictures[i].mFrame;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DExplosion::Slot30()
{
    GE3DPoint location;
    float radius;

    FUN_004f9dfe(location, radius, 0.4f);
    FUN_004d8e4f(location);
    SetRadius(radius);
    return keseOK;
}

S32 EEE2DExplosion::Slot18()
{
    mPictures.size(), mPictures.size(), mPictures.size();
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
    S32 result = keseOK;
    U32 screen = DAT_00919428;
    U32 count = mPictures.size();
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
    for (U32 i = 0; i < count && result == keseOK; i++) {
        GETexture *texture = mPictures[i].mGraphic->mTextures[0];

        texture->SetFrame(mPictures[i].mDrawnFrame);
        material->SetTexture(texture, screen);
        FUN_0050fb71(mPictures[i].mLocation, fog, left);
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
        transformation.SetPosition(mPictures[i].mLocation);
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(size);
        model->PrepareTransforms();

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DExplosion::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    return EEEffect2D::FUN_004f8d38(major, minor, file);
}

S32 EEE2DExplosion::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    return EEEffect2D::FUN_004f97bc(major, minor, file);
}

S32 EEE2DExplosion::Slot4c()
{
    S32 result = keseOK;
    U32 count = mPictures.size();
    U32 over = 0;

    for (U32 i = 0; i < count; i++) {
        if (!mPictures[i].mIsOver)
            FUN_004d93c0(i);
        if (mPictures[i].mIsOver)
            over++;
    }
    if (over == count)
        result = kEffectIsOver;
    return result;
}

void EEE2DExplosion::FUN_004d93c0(U32 index)
{
    mPictures.size();
    GE3DPoint location = mLocation;
    float time = mPictures[index].mTime;
    U32 frame = mPictures[index].mFrame;
    U32 frameTime = mPictures[index].mGraphic->mField_84[0];
    U32 firstFrame = mPictures[index].mGraphic->mFirstFrames[0];
    U32 lastFrame = mPictures[index].mGraphic->mLastFrames[0];
    U32 newFrame = frame;
    bool isFirst = index == 0;
    bool isAtStart;

    if (mPictures[index].mFrame == firstFrame && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    time += gPhysicsThread->GetTickTime();
    if (time >= frameTime) {
        newFrame = URound(time / frameTime);
        time -= newFrame * frameTime;
        newFrame += frame;

        bool isOver = newFrame > lastFrame;

        mPictures[index].mIsOver = isOver;
        if (isOver)
            return;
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

void EEE2DExplosion::FUN_004d95e3()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE2DExplosion::FUN_004d9607(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004d95e3();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE2DExplosion::FUN_004d9f94()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004d95e3();
    }
}
