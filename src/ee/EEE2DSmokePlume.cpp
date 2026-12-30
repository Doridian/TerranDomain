#include "EEE2DSmokePlume.h"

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

UString EEE2DSmokePlume::DAT_008d22c0("EEE2DSmokePlume-Data");

EEE2DSmokePlume::EEE2DSmokePlume(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind)
    : EEEffect2D(NULL, effect, DAT_008d2668, kind, false)
{
    float lowest = mEffect->GetField_ac() - mEffect->GetField_b0();
    KEPT highest = mEffect->GetField_ac() + mEffect->GetField_b0();

    mPoint = location;
    mAge = 0.0f;
    mGraphic = NULL;
    mDrawnAge = 0.0f;
    mRoll = FUN_004f8c9c() * kTwoPi;
    
    mBrightness = FUN_004f8c9c() * (highest - lowest) + lowest;
    mBrightness = GetBrightness() > 0.0f ? GetBrightness() : 0.0f;
    mBrightness = GetBrightness() < 1.0f ? GetBrightness() : 1.0f;
}

EEE2DSmokePlume::EEE2DSmokePlume(U32 kind) : EEEffect2D(DAT_008d2668, kind, false)
{
}

EEE2DSmokePlume::~EEE2DSmokePlume()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DSmokePlume::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnPoint = mPoint;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DSmokePlume::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    FUN_004d8e4f(mPoint);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DSmokePlume::Slot18()
{
    KEPT alphaReference = mEffect->GetAlphaReference();

    FUN_004f931c(mDrawnPoint, GEColor(1.0f, 1.0f, 1.0f), mRoll,
                 mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnAge,
                 (1.0f - mDrawnAge) * mEffect->GetField_80(), mBrightness, alphaReference);
    return keseOK;
}

S32 EEE2DSmokePlume::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mPoint.Load(*file);

    if (result == keseOK) {
        result = file->Read(mAge);
        if (result == keseOK) {
            result = file->Read(mRoll);
            if (result == keseOK)
                result = file->Read(mBrightness);
        }
    }
    return result;
}

S32 EEE2DSmokePlume::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mPoint.Save(*file);

    if (result == keseOK) {
        result = file->Write(mAge);
        if (result == keseOK) {
            result = file->Write(mRoll);
            if (result == keseOK)
                result = file->Write(mBrightness);
        }
    }
    return result;
}

S32 EEE2DSmokePlume::Slot4c()
{
    S32 result = keseOK;
    GEVector wind = EEWorld::DAT_00918300.mWind;
    KEPT tick = gPhysicsThread->GetUnknown8c() * 1000.0f;
    KEPT push = tick * 0.25f;

#ifdef PORT
    KEPT age = tick / (U32)mEffect->mField_8c + mAge;
    mAge = age;
    if (age <= 1.0f) {
        mPoint.SetX(mPoint.GetX() + wind.GetX() * age * push);
#else
    mAge += tick / (U32)mEffect->mField_8c;
    if (mAge <= 1.0f) {
        mPoint.SetX(mPoint.GetX() + wind.GetX() * mAge * push);
#endif
        mPoint.SetY(mPoint.GetY() + wind.GetY() * mAge * push);
        mPoint.SetZ(mPoint.GetZ() + (wind.GetZ() * mAge * push + (1.0f - mAge) * mEffect->GetField_b4() * tick));
    } else {
        result = kEffectIsOver;
    }
    return result;
}
