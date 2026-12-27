#include "EEE2DImpact.h"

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

UString EEE2DImpact::DAT_008d2130("EEE2DImpact-Data");
GEColor EEE2DImpactBlood::DAT_008d2150(0.8f, 0.0f, 0.0f);
GEColor EEE2DImpactBlood::DAT_008d2140(1.0f, 1.0f, 1.0f);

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

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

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

    mTime = 0.0f;
    mDrawnFrame = 0;
    mFrame = mGraphic->mFirstFrames[0];
    FUN_004d8e4f(mPoint);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DImpact::Slot18()
{
    mPictures.size(), mPictures.size();
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    U32 screen = DAT_00919428;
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
    FUN_0050fb71(mDrawnPoint, fog, left);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    transformation.SetX(mDrawnPoint.GetX());
    transformation.SetY(mDrawnPoint.GetY());
    transformation.SetZ(mDrawnPoint.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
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
    return result;
}

void EEE2DImpact::FUN_004da7b2()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();

    if (unit != NULL) {
        GETransformation transformation = unit->mModel.GetLocation();
        ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->mAnimation, kEffectImpact);
        float scale = unit->mModel.GetScale();
        U32 frame = unit->mModel.GetFrame();

        if (points != NULL) {
            U32 count = points->GetCount();

            if (count != 0) {
                U32 point = URound(FUN_004f8c9c() * count);

                if (point == points->GetCount())
                    point = points->GetCount() - 1;
                points->FUN_004daa16(transformation, scale);
                points->GetPoint(point)->FUN_004d4ec4(frame, transformation, mPoint);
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

    if (frame == firstFrame && time == 0.0f)
        isAtStart = true;
    else
        isAtStart = false;
    time += gPhysicsThread->GetTickTime();
    if (mEffect->mField_dd) {
        if (mUnit->mHitPoints <= 0)
            return kEffectIsOver;
        mAge += gPhysicsThread->mUnknown8c * 1000.0f / (U32)mEffect->mField_8c;
        if (mAge > 1.0f)
            return kEffectIsOver;
    }
    if (time >= frameTime) {
        newFrame = URound(time / frameTime);
        time -= newFrame * frameTime;
        newFrame += frame;
        if (newFrame > lastFrame) {
            if (!mEffect->mField_dc)
                return kEffectIsOver;
            newFrame = firstFrame;
            if (mEffect->mField_dd)
                FUN_004da7b2();
        }
    }
    mFrame = newFrame;
    mTime = time;
    FUN_004daab8(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isAtStart || newFrame != frame));
    if (mSound != NULL)
        mSound->Dereference();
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
    if (DAT_0091945e) {
        GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
        GEModel *model = mModel;
        GEMaterial *material = model->GetMaterial(0);
        U32 screen = DAT_00919428;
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

        bool isOrthographic = DAT_00919461;

        DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        model->GetMaterial(0)->SetColor(DAT_008d2140);
    }
    return keseOK;
}
