#include "EEE2DFireTrail.h"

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

UString EEE2DFireTrail::DAT_008d2118("EEE2DFireTrail-Data");

EEE2DFireTrail::EEE2DFireTrail(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectFireTrail, false), mGraphic(NULL), mAge(0.0f)
{
    mDrawnAge = 0.0f;
    mRoll = FUN_004f8c9c() * kTwoPi;
}

EEE2DFireTrail::EEE2DFireTrail() : EEEffect2D(DAT_008d2668, kEffectFireTrail, false)
{
}

EEE2DFireTrail::~EEE2DFireTrail()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DFireTrail::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnLocation = mLocation;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DFireTrail::Slot30()
{
    GE3DPoint location;
    EEComplexUnit *unit = mUnit->GetComplexUnit();

    if (unit != NULL) {
        const GEPhysicalModel &model = unit->mModel;

        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
        FUN_004d8e4f(location);
        SetRadius(mEffect->GetField_78());
    }
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE2DFireTrail::Slot18()
{
    KEPT alphaReference = mEffect->GetAlphaReference();

    FUN_004f8e65(mDrawnLocation, GEColor(1.0f, 1.0f, 1.0f), mRoll,
                 mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnAge, 1.0f - mDrawnAge,
                 1.0f, alphaReference);
    return keseOK;
}

S32 EEE2DFireTrail::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mAge);

    if (result == keseOK)
        result = file->Read(mRoll);
    return result;
}

S32 EEE2DFireTrail::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAge);

    if (result == keseOK)
        result = file->Write(mRoll);
    return result;
}

S32 EEE2DFireTrail::Slot4c()
{
    GE3DPoint location = mLocation;
    GEVector wind = EEWorld::DAT_00918300.mWind;
    const float &tick = gPhysicsThread->GetTickTime();
    S32 result = keseOK;
    U32 duration = mEffect->mField_8c;

    KEPT age = tick / duration + mAge;
    mAge = age;
    if (age <= 1.0f) {
#ifdef PORT
        // as far in a second as with the original's usual 44 ticks, however many there are
        float part = tick * 0.044f;

        location.SetX(wind.GetX() * part + location.GetX());
        location.SetY(location.GetY() + wind.GetY() * part);
        location.SetZ(location.GetZ() + tick * (float)(0.2f * 0.001f) + wind.GetZ() * part);
#else
        location.SetX(wind.GetX() + location.GetX());
        location.SetY(location.GetY() + wind.GetY());
        location.SetZ(location.GetZ() + tick * (float)(0.2f * 0.001f) + wind.GetZ());
#endif
        FUN_004d8e4f(location);
        SetRadius(((mEffect->GetField_7c() - mEffect->GetField_78()) * mAge + mEffect->GetField_78()) * 0.5f);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
