#include "EEE3DCitizenBeam.h"

#include "../common/Edition.h"
#include "../ee/Class_0052aa81.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EERenderObject.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/ModelPoints.h"
#include "../lle/FSFile.h"
#include "../lle/GERasterizer.h"
#include "../lle/UMath.h"

namespace {
const U32 kMiningBeam = 271;                        // dbgfxeffects
const S32 kBeamsFrom = 13;                          // the epoch
}

EEE3DCitizenBeam::EEE3DCitizenBeam(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectCitizenBeam, false), mGraphic(NULL), mTarget(target), mDrawnLocation(0.0f, 0.0f, 0.0f),
      mSparks(0.0f, 0.0f, 0.0f), mConquest9c(0.0f), mSize(0.0f), mIsOn(false), mDrawnIsOn(false)
{
    mTarget.SetZ(mTarget.GetZ() + effect->GetField_ac());
}

EEE3DCitizenBeam::EEE3DCitizenBeam()
    : EEEffect3D(kEffectCitizenBeam), mGraphic(NULL), mTarget(0.0f, 0.0f, 0.0f), mDrawnLocation(0.0f, 0.0f, 0.0f),
      mSparks(0.0f, 0.0f, 0.0f), mConquest9c(0.0f), mSize(0.0f), mIsOn(false), mDrawnIsOn(false)
{
}

EEE3DCitizenBeam::~EEE3DCitizenBeam()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DCitizenBeam::Slot30()
{
    mGraphic = FUN_004f8ca7();
    mRadius = mEffect->GetField_7c();
    return mGraphic->FUN_004d29bc();
}

void EEE3DCitizenBeam::Place()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    ModelPoints_00570597 *points = unit->FUN_006178fb()->mWeaponMounts[unit->GetAnimation()];
    GE3DPoint from(unit->mModel.GetLocation().GetPosition());
    GEVector way;

    if (points != NULL && points->GetCount() > 0) {
        GETransformation scaled(unit->mModel.GetLocation());

        points->FUN_004daa16(scaled, unit->mModel.GetScale());
        points->GetPoint(0)->FUN_004d4ec4(unit->mModel.GetFrame(), scaled, from);
    }
    from.ComputeVectorTo(mTarget, way);
    mLine.SetStart(from);
    mLine.SetDirection(way);
    way.Normalize();

    GETransformation transformation;

    transformation.SetPosition(from.GetX() + way.GetX() * 0.25f, from.GetY() + way.GetY() * 0.25f,
                               from.GetZ() + way.GetZ() * 0.25f);
    transformation.SetOrientationYPR(UMArcTan2(-way.GetX(), way.GetY()), UMArcCos(-way.GetZ()) - 1.5707964f, 0.0f);
    SetTransformation(transformation);
    mSparks = GE3DPoint(from.GetX() + way.GetX() * 0.5f, from.GetY() + way.GetY() * 0.5f, from.GetZ() + way.GetZ() * 0.5f);
}

S32 EEE3DCitizenBeam::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnIsOn = mIsOn;
        mDrawnLocation = GE3DPoint(mTransformation);
        lists[kEffectsWithWater][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

S32 EEE3DCitizenBeam::Slot18()
{
    if (!mDrawnIsOn)
        return keseOK;

    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mGraphic->mModel;
    U32 fog = DAT_00919794->GetFog(screen);
    GETransformation transformation(mTransformation);
    float left;

    DAT_00919794->SetAlphaTestingRefValue(mEffect->GetAlphaReference(), screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    EERenderObject::FUN_0050496b();
    model->SetTexture(mGraphic->mTextures[0], screen);
    FUN_0050fb71(mDrawnLocation, fog, left);
    transformation.SetX(mDrawnLocation.GetX());
    transformation.SetY(mDrawnLocation.GetY());
    transformation.SetZ(mDrawnLocation.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(mSize);
    DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    model->PrepareTransforms();

    S32 result = DAT_00919794->Draw(model, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DCitizenBeam::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    if (result == keseOK)
        result = file->Read(mConquest9c);
    if (result == keseOK)
        result = mTarget.Load(*file);
    if (result == keseOK)
        result = mLine.Load(*file);
    if (result == keseOK)
        result = mSparks.Load(*file);
    if (result == keseOK)
        result = file->Read(mIsOn);
    return result;
}

S32 EEE3DCitizenBeam::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK)
        result = file->Write(mConquest9c);
    if (result == keseOK)
        result = mTarget.Save(*file);
    if (result == keseOK)
        result = mLine.Save(*file);
    if (result == keseOK)
        result = mSparks.Save(*file);
    if (result == keseOK)
        result = file->Write(mIsOn);
    return result;
}

S32 EEE3DCitizenBeam::Slot4c()
{
    EEComplexUnit *unit = mUnit != NULL ? mUnit->GetComplexUnit() : NULL;
    bool isOn = false;

    if (unit != NULL && unit->GetAnimation() == (U32)mEffect->mField_90) {
        S32 frame = unit->mModel.GetFrame();
        EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();

        isOn = frame >= mEffect->mField_94 && frame < mEffect->mField_98
               && !(unit->IsHidden() && unit->GetPlayer() != own && own->mIsEnemy[unit->GetPlayer()->GetPlayerNumber()] != 0);
        if (isOn && !mIsOn) {
            Place();
            if (mEffect->GetField_9c() != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mSparks, mEffect->GetField_9c(), NULL);
        }
    }
    mIsOn = isOn;
    if (isOn)
        mSize = mEffect->GetField_7c() * (1.0f - (gPhysicsThread->mTime & 7) * 0.03f);
    return keseOK;
}

void EndBeam(EEComplexUnit *unit)
{
    const EEUnitClass *unitClass = unit->mClass;

    if (!IsConquest() || unit->mUnknown30c == 0
        || !(unitClass->mClassType == kClassLandCitizen || unitClass->mClassType == kClassGate || unitClass->mIsInSet9))
        return;
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(unit->mUnknown30c);
    unit->mUnknown30c = 0;
}

void StartMiningBeam(EEComplexUnit *unit, EEUnit *resource)
{
    if (!IsConquest() || unit->GetPlayer()->GetTechTree()->GetCurrentEpoch() < kBeamsFrom)
        return;
    EndBeam(unit);

    GE3DPoint location(0.0f, 0.0f, 0.0f);
    U32 beam = 0;

    resource->FUN_00616b0c(location);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(unit, location, EEGraphicEffect::FUN_00404c83(kMiningBeam), &beam, 0);
    unit->mUnknown30c = beam;
}
