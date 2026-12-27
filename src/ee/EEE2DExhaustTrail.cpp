#include "EEE2DExhaustTrail.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/UFloat.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

UString EEE2DExhaustTrail::DAT_008d20e8("EEE2DExhaustTrail-Data");

EEE2DExhaustTrail::EEE2DExhaustTrail(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectExhaustTrail, false)
{
    mAngle = 0.0f;
    mDrawnAngle = 0.0f;
    mTurnsLeft = FUN_004f8c9c() < 0.5f;
}

EEE2DExhaustTrail::EEE2DExhaustTrail() : EEEffect2D(DAT_008d2668, kEffectExhaustTrail, false)
{
}

EEE2DExhaustTrail::~EEE2DExhaustTrail()
{
}

S32 EEE2DExhaustTrail::FUN_004f8512(List *lists)
{
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size();
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size();
    U32 count = mPictures.size();
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAngle = mAngle;
        for (U32 i = 0; i < count; i++)
            mPictures[i].mDrawnFrame = mPictures[i].mFrame;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE2DExhaustTrail::Slot30()
{
    GE3DPoint location;
    float radius;

    FUN_004f9dfe(location, radius, 0.0f);
    FUN_004d8e4f(location);
    SetRadius(radius);
    return keseOK;
}

S32 EEE2DExhaustTrail::Slot14()
{
    mPictures.size(), mPictures.size();
    GETransformation turn;
    GETransformation transformation(false);
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
    U32 frame = mPictures[0].mDrawnFrame;
    U32 firstFrame = mPictures[0].mGraphic->mFirstFrames[0];
    U32 frameCount = mPictures[0].mGraphic->mFrameCounts[0];
    float scale = ((float)frame - firstFrame) / frameCount * size * 6.0f;
    scale += size;
    S32 result = keseOK;
    U32 screen = DAT_00919428;
    U32 count = mPictures.size();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    turn.SetOrientationYPR(0.0f, 0.0f, mDrawnAngle);
    EEWorld::DAT_00918300.mUnknown1c.Apply(turn, transformation);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_005048bf();
    bool isOrthographic;

    for (U32 i = 0; i < count && result == keseOK; i++) {
        GETexture *texture = mPictures[i].mGraphic->mTextures[0];

        texture->SetFrame(mPictures[i].mDrawnFrame);
        material->SetTexture(texture, screen);
        transformation.SetPosition(mPictures[i].mLocation);
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(scale);
        model->PrepareTransforms();
        isOrthographic = DAT_00919461;
        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    return result;
}

S32 EEE2DExhaustTrail::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);

    S32 result = file->Read(mAngle);

    if (result == keseOK)
        result = file->Read(mTurnsLeft);
    return result;
}

S32 EEE2DExhaustTrail::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAngle);

    if (result == keseOK)
        result = file->Write(mTurnsLeft);
    return result;
}

S32 EEE2DExhaustTrail::Slot4c()
{
    S32 result = keseOK;
    U32 count = mPictures.size();
    U32 over = 0;

    if (mTurnsLeft) {
        mAngle += gPhysicsThread->mUnknown8c * kTwoPi;
        if (mAngle > kPi)
            mAngle -= kTwoPi;
    } else {
        mAngle -= gPhysicsThread->mUnknown8c * kTwoPi;
        if (mAngle < -kPi)
            mAngle += kTwoPi;
    }
    for (U32 i = 0; i < count; i++) {
        if (!mPictures[i].mIsOver)
            FUN_004d8a07(i);
        if (mPictures[i].mIsOver)
            over++;
    }
    if (over == count)
        result = kEffectIsOver;
    return result;
}

void EEE2DExhaustTrail::FUN_004d8a07(U32 index)
{
    mPictures.size(), mPictures.size(), mPictures.size();
    float time = mPictures[index].mTime;
    U32 frame = mPictures[index].mFrame;
    U32 frameTime = mPictures[index].mGraphic->mField_84[0];
    U32 lastFrame = mPictures[index].mGraphic->mLastFrames[0];

    U32 newFrame = frame;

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
}
