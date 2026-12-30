#include "EEE2DWaterRipple.h"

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

UString EEE2DWaterRipple::DAT_008d2308("EEE2DWaterRipple-Data");

EEE2DWaterRipple::EEE2DWaterRipple(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2664, kEffectWaterRipple, false)
{
    mTransformation.SetPosition(location);
    mTransformation.SetZ(0.0f);
    mGraphic = NULL;
    mAge = 0.0f;
    mDrawnAge = 0.0f;
}

EEE2DWaterRipple::EEE2DWaterRipple(const GETransformation &transformation, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2664, kEffectWaterRipple, false)
{
    mTransformation = transformation;
    mTransformation.SetZ(0.0f);
    mGraphic = NULL;
    mAge = 0.0f;
    mDrawnAge = 0.0f;
}

EEE2DWaterRipple::EEE2DWaterRipple() : EEEffect2D(DAT_008d2664, kEffectWaterRipple, false)
{
}

EEE2DWaterRipple::~EEE2DWaterRipple()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DWaterRipple::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE2DWaterRipple::Slot30()
{
    GE3DPoint location;

    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    location.SetX(mTransformation.GetX());
    location.SetY(mTransformation.GetY());
    location.SetZ(mTransformation.GetZ());
    FUN_004d8e4f(location);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DWaterRipple::Slot14()
{
    float alphaReference = mEffect->GetAlphaReference();
    float opacity;

    if (mDrawnAge < 0.5f) {
        opacity = 1.0f;
    } else {
        opacity = 1.0f - mDrawnAge;
        opacity += opacity;
    }

    GE3DPoint location(mTransformation);

    FUN_004f90d9(location, GEColor(1.0f, 1.0f, 1.0f), 0.0f,
                 mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mDrawnAge, opacity, 1.0f,
                 alphaReference);
    return keseOK;
}

S32 EEE2DWaterRipple::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mTransformation.Load(*file);

    if (result == keseOK)
        result = file->Read(mAge);
    return result;
}

S32 EEE2DWaterRipple::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mTransformation.Save(*file);

    if (result == keseOK)
        result = file->Write(mAge);
    return result;
}

S32 EEE2DWaterRipple::Slot4c()
{
    S32 result = keseOK;

    KEPT tick = gPhysicsThread->GetUnknown8c() * 1000.0f;

    KEPT age = tick / mEffect->GetField_8c() + mAge;
    mAge = age;
    if (age <= 1.0f) {
        mTransformation.SetZ(0.0f);

        S32 y = UMFloor(mTransformation.GetY());
        S32 x = UMFloor(mTransformation.GetX());

        if (!EEWorld::DAT_00918300.FUN_004ac74e(x, y))
            result = kEffectIsOver;
    } else {
        result = kEffectIsOver;
    }
    return result;
}
