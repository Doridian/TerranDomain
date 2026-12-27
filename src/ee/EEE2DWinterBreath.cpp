#include "EEE2DWinterBreath.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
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

UString EEE2DWinterBreath::DAT_008d2320("EEE2DWinterBreath-Data");

EEE2DWinterBreath::EEE2DWinterBreath(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectWinterBreath, false)
{
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size();
    GE3DPoint location;
    GETransformation transformation = unit->GetComplexUnit()->mModel.GetLocation();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    GEVector direction;
    ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(complexUnit->GetAnimation(), kEffectWinterBreath);
    float scale = unit->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();

    mDuration = effect->mField_8c;
    mSpeed = effect->GetField_ac();
    mSlowDown = effect->GetField_b0();
    mBrightness = effect->GetField_b4();
    if (points != NULL) {
        points->FUN_004daa16(transformation, scale);
        points->GetPoint(0)->FUN_004d4ec4(frame, transformation, location);
    } else {
        mBrightness = 0.0f;
        mSpeed = 0.0f;
        mSlowDown = 0.0f;
        mDuration = 0;
        transformation.SetElement(0, 0, transformation.GetElement(0, 0) * scale);
        transformation.SetElement(0, 1, transformation.GetElement(0, 1) * scale);
        transformation.SetElement(0, 2, transformation.GetElement(0, 2) * scale);
        transformation.SetElement(1, 0, transformation.GetElement(1, 0) * scale);
        transformation.SetElement(1, 1, transformation.GetElement(1, 1) * scale);
        transformation.SetElement(1, 2, transformation.GetElement(1, 2) * scale);
        transformation.SetElement(2, 0, transformation.GetElement(2, 0) * scale);
        transformation.SetElement(2, 1, transformation.GetElement(2, 1) * scale);
        transformation.SetElement(2, 2, transformation.GetElement(2, 2) * scale);
        location = FUN_004e19f0(unit, frame, transformation);
    }
    if (unit->GetComplexUnit()->mVelocity != 0.0f) {
        mDuration = URound(mDuration * 0.55f);
        mSpeed *= 1.05f;
        mSlowDown *= 1.15f;
    }
    direction.SetX(0.0f);
    direction.SetY(1.0f);
    direction.SetZ(-1.0f);
    transformation.Apply(direction, mDirection);
    mDirection.Normalize();
    FUN_004d8e4f(location);
    SetRadius(mEffect->GetField_7c());
    mGraphic = NULL;
    mTime = 0.0f;
    mRoll = FUN_004f8c9c() * kTwoPi;
}

EEE2DWinterBreath::EEE2DWinterBreath() : EEEffect2D(DAT_008d2668, kEffectWinterBreath, false)
{
}

EEE2DWinterBreath::~EEE2DWinterBreath()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DWinterBreath::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnTime = mTime;
        mDrawnLocation = mLocation;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DWinterBreath::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE2DWinterBreath::Slot18()
{
    GEColor color(1.0f, 1.0f, 1.0f);
    GE3DPoint location = mDrawnLocation;
    U32 duration = mDuration;
    U32 every = mEffect->mField_84;
    float share = mDrawnTime / duration;
    float size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * share;
    float secondSize = size * 0.95f;
    float thirdSize = size * 0.85f;
    float opacity = 1.0f - ((1.0f - mBrightness) + share * mBrightness);
    float second = mDrawnTime - every;
    float third = mDrawnTime - every * 2;
    float behind = -mEffect->GetField_80();
    float alphaReference = mEffect->GetAlphaReference();

    FUN_004f931c(location, color, mRoll, size, opacity, 1.0f, alphaReference);
    if (second >= 0.0f) {
        location.SetX(mDirection.GetX() * behind + location.GetX());
        location.SetY(mDirection.GetY() * behind + location.GetY());
        location.SetZ(mDirection.GetZ() * behind + location.GetZ());
        FUN_004f931c(location, color, mRoll + 1.0471976f, secondSize, opacity, 1.0f, mEffect->GetAlphaReference());
        if (third >= 0.0f) {
            location.SetX(mDirection.GetX() * behind + location.GetX());
            location.SetY(mDirection.GetY() * behind + location.GetY());
            location.SetZ(mDirection.GetZ() * behind + location.GetZ());
            FUN_004f931c(location, color, mRoll + 2.0943952f, thirdSize, opacity, 1.0f, mEffect->GetAlphaReference());
        }
    }
    return keseOK;
}

S32 EEE2DWinterBreath::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mDirection.Load(*file);

    if (result == keseOK) {
        result = file->Read(mTime);
        if (result == keseOK) {
            result = file->Read(mRoll);
            if (result == keseOK) {
                result = mDrawnLocation.Load(*file);
                if (result == keseOK) {
                    result = file->Read(mDrawnTime);
                    if (result == keseOK) {
                        result = file->Read(mDuration);
                        if (result == keseOK) {
                            result = file->Read(mBrightness);
                            if (result == keseOK) {
                                result = file->Read(mSpeed);
                                if (result == keseOK) {
                                    result = file->Read(mSlowDown);
                                    if (result == keseOK)
                                        result = file->Read(mRoll);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

S32 EEE2DWinterBreath::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mDirection.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK) {
            result = file->Write(mRoll);
            if (result == keseOK) {
                result = mDrawnLocation.Save(*file);
                if (result == keseOK) {
                    result = file->Write(mDrawnTime);
                    if (result == keseOK) {
                        result = file->Write(mDuration);
                        if (result == keseOK) {
                            result = file->Write(mBrightness);
                            if (result == keseOK) {
                                result = file->Write(mSpeed);
                                if (result == keseOK) {
                                    result = file->Write(mSlowDown);
                                    if (result == keseOK)
                                        result = file->Write(mRoll);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

GE3DPoint EEE2DWinterBreath::FUN_004e19f0(EEUnit *unit, U32 frame, const GETransformation &transformation)
{
    GE3DPoint mouth(0.0f, 0.4f, 0.405f);
    GE3DPoint location;

    switch (unit->mClass->mIndex) {
    case 137:
    case 139:
        mouth.SetY(0.272f);
        mouth.SetZ(0.235f);
        break;
    case 12:
        mouth.SetY(0.872f);
        mouth.SetZ(0.465f);
        break;
    case 11:
        mouth.SetY(0.465f);
        mouth.SetZ(0.385f);
        break;
    }
    transformation.Apply(mouth, location);
    return location;
}

S32 EEE2DWinterBreath::Slot4c()
{
    S32 result = keseOK;
    GEVector wind = EEWorld::DAT_00918300.mWind;
    GE3DPoint location;
    float tick = gPhysicsThread->GetTickTime();
    float speed = tick * mSpeed * 0.001f;

    mTime += tick;
    if (mTime <= mDuration) {
        float left = 1.0f - mTime / mSlowDown;

        if (left < 0.0f)
            left = 0.0f;

        float step = left * left * speed;

        location.SetX(mLocation.GetX() + (wind.GetX() * tick * 0.04f + mDirection.GetX() * step));
        location.SetY(mLocation.GetY() + (wind.GetY() * tick * 0.04f + mDirection.GetY() * step));
        location.SetZ(mLocation.GetZ() + (mDirection.GetZ() * step + (wind.GetZ() + 0.0007f) * tick * 0.04f));
        FUN_004d8e4f(location);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
