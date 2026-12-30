#include "EEE2DLightning.h"

#include "../common/Spend.h"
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

UString EEE2DLightning::DAT_008d2188("EEE2DLightning-Data");

EEE2DLightning::EEE2DLightning(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectLightning, false), mGraphic(NULL), mSound(NULL)
{
}

EEE2DLightning::EEE2DLightning(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectLightning, false), mGraphic(NULL), mSound(NULL)
{
    FUN_004d8e4f(location);
}

EEE2DLightning::EEE2DLightning() : EEEffect2D(DAT_008d2668, kEffectLightning, false)
{
    mSound = NULL;
}

EEE2DLightning::~EEE2DLightning()
{
    FUN_004dc08d();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DLightning::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DLightning::Slot30()
{
    GE3DPoint point;
    GE3DPoint location;
    EEUnit *unit = mUnit;

    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mFrame = mGraphic->mFirstFrames[0];
    mTime = 0.0f;
    mDrawnFrame = 0;
    if (unit != NULL && unit->GetComplexUnit() != NULL) {
        GETransformation transformation(false);

        transformation = unit->GetComplexUnit()->mModel.GetLocation();
        point = unit->FUN_006178fb()->mAttackPoint;

        KEPT scale = unit->mUpgrade->mField_e8;

        transformation.SetElement(0, 0, transformation.GetElement(0, 0) * scale);
        transformation.SetElement(0, 1, transformation.GetElement(0, 1) * scale);
        transformation.SetElement(0, 2, transformation.GetElement(0, 2) * scale);
        transformation.SetElement(1, 0, transformation.GetElement(1, 0) * scale);
        transformation.SetElement(1, 1, transformation.GetElement(1, 1) * scale);
        transformation.SetElement(1, 2, transformation.GetElement(1, 2) * scale);
        transformation.SetElement(2, 0, transformation.GetElement(2, 0) * scale);
        transformation.SetElement(2, 1, transformation.GetElement(2, 1) * scale);
        transformation.SetElement(2, 2, transformation.GetElement(2, 2) * scale);
        transformation.Apply(point, location);
    } else {
        location = mLocation;
    }
    location.SetZ(location.GetZ() + mEffect->GetField_7c() * 0.5f);
    FUN_004d8e4f(location);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DLightning::Slot18()
{
    SPEND(2, mPictures.size());
    GETransformation transformation = EEWorld::DAT_00918300.mUnknown1c;
    GEModel *model = mModel;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    float size = mEffect->GetField_7c();
    S32 result = keseOK;
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    if (mDrawnFrame == 0 || mDrawnFrame == 2) {
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
        EERenderObject::FUN_0050496b();

        GETexture *texture = mGraphic->mTextures[0];

        model->GetMaterial(0)->SetTexture(texture, screen);

        const GE3DPoint &point = mLocation;

        FUN_0050fb71(point, fog, left);
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
        transformation.SetPosition(point);
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(size);
        model->PrepareTransforms();

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DLightning::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK) {
        result = file->Read(mTime);
        if (result == keseOK)
            result = file->Read(mFrame);
    }
    return result;
}

S32 EEE2DLightning::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK)
        result = file->Write(mFrame);
    return result;
}

S32 EEE2DLightning::Slot4c()
{
    S32 result = keseOK;
    KEPT time = mTime;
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
    if (time >= frameTime) {
        newFrame = URound(time / frameTime);
        time = (float)time - newFrame * frameTime;
        newFrame += frame;
        if (newFrame > lastFrame)
            result = kEffectIsOver;
    }
    if (result == keseOK) {
        mFrame = newFrame;
        mTime = time;

        bool isNew = isAtStart || newFrame != frame;

        FUN_004dc0d3(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
        if (mSound != NULL)
            mSound->Dereference();
    }
    return result;
}

void EEE2DLightning::FUN_004dc0af()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE2DLightning::FUN_004dc0d3(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004dc0af();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE2DLightning::FUN_004dc08d()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004dc0af();
    }
}
