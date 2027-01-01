#include "EEE3DTimeWarp.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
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

EEE3DTimeWarp::EEE3DTimeWarp(EEUnit *unit, EEGraphicEffect *effect, U32 kind) : EEEffect3D(unit, effect, kind, false)
{
#ifdef PORT
    mTime = 0.0f;               // the original leaves what was in the memory
#endif
    GETransformation transformation;
    GE3DLine line;
    GE3DPoint location;
    bool goesUp = mEffect->mField_dc;

    unit->FUN_00616b0c(location);
    transformation.SetPosition(location);

    KEPT height = mEffect->GetField_7c() * mEffect->mGraphic->mModels[0]->GetBoundingBox(0).GetHeight();

    if (goesUp) {
        transformation.SetZ(location.GetZ() - 0.2f);
        location.SetZ(location.GetZ() + height);
    } else {
        transformation.SetZ(location.GetZ() - height);
        location.SetZ(location.GetZ());
    }
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();

    KEPT speed = goesUp ? -mEffect->GetField_ac() : mEffect->GetField_ac();
    GEVector direction(0.0f, 0.0f, speed);

    line.SetStart(location);
    line.SetDirection(direction);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(line, mEffect->GetField_9c(), NULL);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(line, mEffect->GetField_a0(), NULL);
}

EEE3DTimeWarp::EEE3DTimeWarp(U32 kind) : EEEffect3D(kind)
{
}

EEE3DTimeWarp::~EEE3DTimeWarp()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
}

S32 EEE3DTimeWarp::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnTime = mTime;
        mDrawnLocation.SetX(mTransformation.GetX());
        mDrawnLocation.SetY(mTransformation.GetY());
        mDrawnLocation.SetZ(mTransformation.GetZ());

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithTerrain][texture].push_back(this);
    }
    return result;
}

S32 EEE3DTimeWarp::Slot30()
{
    float size = mEffect->GetField_7c();

    mGraphic = mEffect->mGraphic;
    mGraphic->FUN_004d29bc();
    mRadius = size;
    return keseOK;
}

S32 EEE3DTimeWarp::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    if (result == keseOK)
        result = file->Read(mTime);
    return result;
}

S32 EEE3DTimeWarp::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    if (result == keseOK) {
        mGraphic = FUN_004f8ca7();
        result = mGraphic->FUN_004d29bc();
    }
    return result;
}

S32 EEE3DTimeWarp::Slot10()
{
    GETransformation transformation(mTransformation);
    GEColor ambient(1.0f, 1.0f, 1.0f);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    ambient = DAT_00919794->GetAmbientColor();
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();
    DAT_00919794->SetAlphaTesting(0, screen);
    model->SetOpacity(0.0f);

    const GE3DPoint &point = mDrawnLocation;

    FUN_0050fb71(point, fog, left);
    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetAmbientColor(ambient, screen);
    DAT_00919794->SetFog(fog, screen);
    DAT_00919794->SetAlphaTesting(1, screen);
    return result;
}

S32 EEE3DTimeWarp::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(minor, major, file);

    if (result == keseOK)
        result = file->Write(mTime);
    return result;
}

S32 EEE3DTimeWarp::Slot4c()
{
    GETransformation transformation(mTransformation);
    float tick = gPhysicsThread->GetUnknown8c();
    float speed = mEffect->GetField_ac();
    bool goesUp = mEffect->mField_dc;
    S32 result = keseOK;

    KEPT time = tick * 1000.0f + mTime;
    mTime = time;
    if (time <= mEffect->GetField_8c()) {
        GE3DPoint location(transformation.GetX(), transformation.GetY(), transformation.GetZ());

        if (goesUp)
            location.SetZ(location.GetZ() - speed * tick);
        else
            location.SetZ(location.GetZ() + speed * tick);
        transformation.SetX(location.GetX());
        transformation.SetY(location.GetY());
        transformation.SetZ(location.GetZ());
        SetTransformation(transformation);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
