#define GE3DPOINT_ADD_IMPORTED
#include "EEE3DIcon.h"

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

EEE3DIcon::EEE3DIcon(EEUnit *unit, EEGraphicEffect *effect, const GE3DPoint *location, U32 kind)
    : EEEffect3D(unit, effect, kind, false)
{
    if (location != NULL) {
        mIsAtUnit = false;
        mLocation = *location;
    } else {
        mIsAtUnit = true;
    }
    mIsShrinking = false;
}

EEE3DIcon::EEE3DIcon(U32 kind) : EEEffect3D(kind)
{
    FUN_004e8987();
}

EEE3DIcon::~EEE3DIcon()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
    for (S32 i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
}

S32 EEE3DIcon::FUN_004f8512(List *lists)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    S32 result = keseOK;

    if (!mEffect->mField_dd)
        result = EEEffect3D::FUN_004f8512(lists);
    if (result == keseOK) {
        mDrawnTransformation = mTransformation;
        for (S32 i = 0; i < mOrbitalCount; i++)
            mDrawnAngles[i] = mOrbitals[i]->GetAngle();
        mDrawnFrame = mFrame;
        mDrawnFraction = mFrameCount > 0 && mFrameTime != 0 ? mTime / mFrameTime : 0.0f;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

void EEE3DIcon::FUN_004e8987()
{
    mAge = 0.0f;
    mSize = 0.0f;
    mGraphic = NULL;
    mIsShrinking = false;
    mOrbitals.clear();
    mTime = 0.0f;
    mOrbitalCount = 0;
    mFrame = 0;
    mFrameCount = 0;
    mDrawnFraction = 0.0f;
    mFrameTime = 0;
}

S32 EEE3DIcon::Slot30()
{
    EEGraphicEffect *effect = mEffect;
    float size = effect->GetField_7c();

    FUN_004e8987();
    mGraphic = effect->mGraphic;
    mGraphic->FUN_004d29bc();
    mFrame = mGraphic->mFirstFrames[13];
    mFrameCount = mGraphic->mFrameCounts[13];
    mFrameTime = mGraphic->mField_84[13];
    mTime = 0.0f;
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
    mRadius = size;
    FUN_004e9107();
    mSize = effect->GetField_7c();
    return keseOK;
}

S32 EEE3DIcon::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        result = file->Read(mAge);
        if (result == keseOK) {
            result = file->Read(mIsAtUnit);
            if (result == keseOK && !mIsAtUnit)
                result = mLocation.Load(*file);
        }
    }
    return result;
}

S32 EEE3DIcon::FUN_004f9733()
{
    S32 result = EEEffect3D::FUN_004f9733();

    if (result == keseOK) {
        mGraphic = FUN_004f8ca7();
        result = mGraphic->FUN_004d29bc();
        if (mEffect != NULL)
            mSize = mEffect->GetField_7c();
        mOrbitalCount = FUN_004f8ca7()->FUN_00575324();
        mDrawnAngles.resize(mOrbitalCount, 0.0f);
        for (S32 i = 0; i < mOrbitalCount; i++)
            mOrbitals.push_back(new EEOrbital(*FUN_004f8ca7()->GetOrbital(i)));
        mFrame = mGraphic->mFirstFrames[13];
        mFrameCount = mGraphic->mFrameCounts[13];
        mFrameTime = mGraphic->mField_84[13];
        mTime = 0.0f;
    }
    return result;
}

void EEE3DIcon::FUN_004e8c34(const GE3DPoint &location)
{
    if (!mIsAtUnit)
        mLocation = location;
}

S32 EEE3DIcon::Slot18()
{
    GE3DPoint location;
    GETransformation transformation(mDrawnTransformation);
    GETransformation orbital;
    EEGraphicEffect *effect = mEffect;
    U32 which = effect->mField_90;
    GEModel *model = FUN_004f8ca7()->mModels[which];
    GEMaterial *material = model->GetMaterial(0);
    bool isSolid = effect->mField_dc;
    float opacity = effect->GetField_c8();
    U32 screen = DAT_00919428;
    float left;
    U32 fog = DAT_00919794->GetFog(screen);

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    if (isSolid) {
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        EERenderObject::FUN_005048bf();
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    } else {
        DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
        EERenderObject::FUN_0050496b();
        const GETransformation &drawn = mDrawnTransformation;

        location.SetX(drawn.GetX());
        location.SetY(drawn.GetY());
        location.SetZ(drawn.GetZ());
        FUN_0050fb71(location, fog, left);
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
        transformation.SetOrientationYPR(EEWorld::DAT_00918300.mUnknownc4, 0.0f, 0.0f);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
    }
    material->SetTexture(mGraphic->mTextures[0], screen);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsNextFrame((mDrawnFrame + 1) % mFrameCount);
    model->SetFractionalFramePosition(mDrawnFraction);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(mSize);
    model->SetOpacity(opacity);
    model->PrepareTransforms();
    for (S32 i = 0; i < mOrbitalCount; i++) {
        orbital.SetOrientationYPR(mDrawnAngles[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(orbital);
    }

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

// the versions are the wrong way round
S32 EEE3DIcon::FUN_004f97bc(U32 minor, U32 major, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK) {
        result = file->Write(mAge);
        if (result == keseOK) {
            result = file->Write(mIsAtUnit);
            if (result == keseOK && !mIsAtUnit)
                result = mLocation.Save(*file);
        }
    }
    return result;
}

S32 EEE3DIcon::Slot4c()
{
    S32 result = keseOK;
    float time = mTime;
    U32 frame = mFrame;
    EEGraphicEffect *effect = mEffect;
    float speed = effect->GetField_c4();
    U32 duration = effect->mField_8c;

    mAge += gPhysicsThread->GetTickTime();
    if (mAge >= duration && duration != 0)
        result = kEffectIsOver;
    if (mIsShrinking) {
        if (effect->mField_7c > mSize)
            mSize += speed;
        if (effect->mField_7c <= mSize) {
            mSize = effect->GetField_7c();
            mIsShrinking = false;
        }
    } else {
        if (effect->mField_78 < mSize)
            mSize -= speed;
        if (effect->mField_78 >= mSize) {
            mSize = effect->GetField_78();
            mIsShrinking = true;
        }
    }
    time += gPhysicsThread->mInterval * 1000.0f;
    if (time >= mFrameTime) {
        U32 frames = URound(time / mFrameTime);

        time -= frames * mFrameTime;
        frame = (frames + mFrame) % mFrameCount;
    }
    mTime = time;
    mFrame = frame;
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals[i]->FUN_005f8fcc();
    mRadius = GetSize();
    FUN_004e9107();
    return result;
}

void EEE3DIcon::FUN_004e9107()
{
    GETransformation transformation;
    GE3DPoint location;
    GE3DPoint offset;

    offset.SetX(mEffect->GetField_ac());
    offset.SetY(mEffect->GetField_b0());
    offset.SetZ(mEffect->GetField_b4());
    if (mIsAtUnit) {
        EEUnit *unit = mUnit;

        if (unit != NULL) {
            unit->FUN_00616b0c(location);
            if (unit->mLink != NULL && unit->mHitPoints > 0)
                location.SetZ(unit->GetComplexUnit()->FUN_005ec90c(false) + location.GetZ());
        }
    } else {
        location = mLocation;
    }
    location += offset;
    transformation.SetPosition(location);
    SetTransformation(transformation);
}
