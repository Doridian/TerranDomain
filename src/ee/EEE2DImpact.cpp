#include "EEE2DImpact.h"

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

#include <algorithm>

UString EEE2DImpact::DAT_008d2130("EEE2DImpact-Data");
#ifdef PORT
static URandom sTurns;                              // of its own, as it's for the graphics thread
#endif
static GEColor DAT_008d2150(0.8f, 0.0f, 0.0f);    // red
static GEColor DAT_008d2140(1.0f, 1.0f, 1.0f);    // white

EEE2DImpact::EEE2DImpact(EEUnit *unit, EEGraphicEffect *effect, U32 kind)
    : EEEffect2D(unit, effect, DAT_008d2668, kind, false), mAge(0.0f), mGraphic(NULL), mSound(NULL)
{
}

EEE2DImpact::EEE2DImpact(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind)
    : EEEffect2D(NULL, effect, DAT_008d2668, kind, false)
{
    mPoint = location;
    mGraphic = NULL;
    mSound = NULL;
}

EEE2DImpact::EEE2DImpact(U32 kind) : EEEffect2D(DAT_008d2668, kind, false), mSound(NULL)
{
}

EEE2DImpact::~EEE2DImpact()
{
    FUN_004daa69();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DImpact::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnPoint = mPoint;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DImpact::Slot30()
{
    if (mUnit != NULL)
        FUN_004da7b2();
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    U32 firstFrame = mGraphic->mFirstFrames[0];

    mTime = 0.0f;
    mDrawnFrame = 0;
    mFrame = firstFrame;
    FUN_004d8e4f(mPoint);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DImpact::Slot18()
{
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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

    const GE3DPoint &point = mDrawnPoint;

    FUN_0050fb71(point, fog, left);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
#ifdef PORT
    if (IsConquest() && mEffect->GetField_90() != 0) {      // it flickers, turned another way each time
        GETransformation turn;

        turn.SetOrientationYPR(0.0f, 0.0f, sTurns.Generate(0.0f, 3.1415927f));
        EEWorld::DAT_00918300.mUnknown1c.Apply(turn, transformation);
        transformation.SetPosition(point);
    }
#endif
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DImpact::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mPoint.Load(*file);

    if (result == keseOK) {
        result = file->Read(mTime);
        if (result == keseOK) {
            result = file->Read(mFrame);
            if (result == keseOK)
                result = file->Read(mAge);
        }
    }
#ifdef PORT
    if (result == keseOK && (major != 0 || minor > 244))
        result = file->Read(mConquest84);
#endif
    return result;
}

S32 EEE2DImpact::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mPoint.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK) {
            result = file->Write(mFrame);
            if (result == keseOK)
                result = file->Write(mAge);
        }
    }
#ifdef PORT
    if (result == keseOK && (major != 0 || minor > 244))
        result = file->Write(mConquest84);
#endif
    return result;
}

void EEE2DImpact::FUN_004da7b2()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();

    if (unit != NULL) {
        GETransformation transformation = unit->mModel.GetLocation();
        ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), kEffectImpact);
        float scale = unit->mModel.GetScale();
        U32 frame = unit->mModel.GetFrame();

        if (points != NULL) {
            U32 count = points->GetCount();

            if (count != 0) {
                U32 point = URound(FUN_004f8c9c() * count);

                if (point == points->GetCount())
                    point = points->GetCount() - 1;
#ifdef PORT
                // aoc:004e158e, 004e15e3: by the time, and it stays there
                if (IsConquest()) {
                    if (mGraphic == NULL)
                        mConquest84 = gPhysicsThread->mTime % count;
                    point = (std::min)(mConquest84, count - 1);
                }
#endif
                points->FUN_004daa16(transformation, scale);
                points->GetConstPoint(point)->FUN_004d4ec4(frame, transformation, mPoint);
            }
        }
    }
}

S32 EEE2DImpact::Slot4c()
{
    S32 result = keseOK;
    float time = mTime;
    GE3DPoint location = mLocation;
    U32 frameTime = mGraphic->mField_84[0];
    U32 lastFrame = mGraphic->mLastFrames[0];
    U32 frame = mFrame;
    U32 firstFrame = mGraphic->mFirstFrames[0];
    U32 newFrame = frame;
    bool isAtStart;
    bool isNew;

    if (frame == firstFrame && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    time += gPhysicsThread->GetTickTime();
    if (mEffect->mField_dd) {
#ifdef PORT                                     // one that was made for a place has none
        if (mUnit != NULL)
#endif
        if (mUnit->mHitPoints <= 0) {
            result = kEffectIsOver;
            goto done;
        }
        KEPT seconds = gPhysicsThread->mUnknown8c;
            U32 duration = mEffect->mField_8c;

            KEPT age = seconds * 1000.0f / duration + mAge;
            mAge = age;
        if (age > 1.0f) {
            result = kEffectIsOver;
            goto done;
        }
    }
    if (time >= frameTime) {
        newFrame = URound(time / frameTime);
        time = time - newFrame * frameTime;
        newFrame += frame;
        if (newFrame > lastFrame) {
            if (!mEffect->mField_dc) {
                result = kEffectIsOver;
                goto done;
            }
            newFrame = firstFrame;
            if (mEffect->mField_dd)
                FUN_004da7b2();
        }
    }
    mFrame = newFrame;
    mTime = time;

    isNew = isAtStart || newFrame != frame;

    FUN_004daab8(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
    if (mSound != NULL)
        mSound->Dereference();
done:
    return result;
}

void EEE2DImpact::FUN_004daa8e()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE2DImpact::FUN_004daab8(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004daa8e();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE2DImpact::FUN_004daa69()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004daa8e();
    }
}

S32 EEE2DImpactBlood::Slot18()
{
    S32 result = keseOK;

    if (DAT_00918ea8.mValues.mShowBlood) {
        GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
        GEModel *model = mModel;
        GEMaterial *material = model->GetMaterial(0);
        U32 screen = DAT_00918ea8.mValues.mScreenID;
        float size = mEffect->GetField_7c();

        GERasterizer *rasterizer = DAT_00919794;

        if (mEffect->mGraphic != NULL)
            rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
        else
            rasterizer->SetAlphaTestingRefValue(0.0f, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
        EERenderObject::FUN_00504ba4();

        GETexture *texture = mGraphic->mTextures[0];

        texture->SetFrame(mDrawnFrame);
        material->SetTexture(texture, screen);
        transformation.SetX(mPoint.GetX());
        transformation.SetY(mPoint.GetY());
        transformation.SetZ(mPoint.GetZ());
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(size);
        model->PrepareTransforms();
        model->GetMaterial(0)->SetColor(DAT_008d2150);

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        model->GetMaterial(0)->SetColor(DAT_008d2140);
    }
    return result;
}
