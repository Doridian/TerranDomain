#include "EEE2DSmokeMuzzleBlast.h"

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

UString EEE2DSmokeMuzzleBlast::DAT_008d22a8("EEE2DSmokeMuzzleBlast-Data");

EEE2DSmokeMuzzleBlast::EEE2DSmokeMuzzleBlast(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectSmokeMuzzleBlast, false)
{
    mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.size(), mPictures.begin(), mPictures.begin(), mPictures.begin(), mPictures.begin();
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint point;
    GETransformation transformation = unit->GetComplexUnit()->mModel.GetLocation();
    GETransformation targetTransformation = target->GetComplexUnit()->mModel.GetLocation();
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    ModelPoints_00570597 *points = unit->FUN_006178fb()->mWeaponMounts[animation];
    float scale = complexUnit->mModel.GetScale();
    float targetScale = target->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    points->FUN_004daa16(transformation, scale);
    if (graphic->FUN_0040dd91() > 0) {
        GETransformation turn(false);
        U32 turret;

        turn.MakeIdentity();
        if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
            turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
        points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, start);
    } else {
        points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, start);
    }
    points->FUN_004daa16(targetTransformation, targetScale);
    point = target->FUN_006178fb()->mAttackPoint;
    targetTransformation.Apply(point, end);
    if (unit->mClass->mShootsHigh || (unit->mUpgrade->mField_219 && unit->GetComplexUnit()->mUnknown342))
        end.SetZ(end.GetZ() + 15.0f);
    mDirection.SetX(end.GetX() - start.GetX());
    mDirection.SetY(end.GetY() - start.GetY());
    mDirection.SetZ(end.GetZ() - start.GetZ());
    mDirection.Normalize();
    FUN_004d8e4f(start);
    SetRadius(mEffect->GetField_7c());
    mGraphic = NULL;
    mTime = 0.0f;
    mRoll = FUN_004f8c9c() * kTwoPi;
}

EEE2DSmokeMuzzleBlast::EEE2DSmokeMuzzleBlast(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2668, kEffectSmokeMuzzleBlast, false)
{
    GE3DPoint start;
    GETransformation transformation = unit->GetComplexUnit()->mModel.GetLocation();
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    ModelPoints_00570597 *points = unit->FUN_006178fb()->mWeaponMounts[animation];
    float scale = complexUnit->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    points->FUN_004daa16(transformation, scale);
    if (graphic->FUN_0040dd91() > 0) {
        GETransformation turn(false);
        U32 turret;

        turn.MakeIdentity();
        if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
            turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
        points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, start);
    } else {
        points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, start);
    }
    mDirection.SetX(target.GetX() - start.GetX());
    mDirection.SetY(target.GetY() - start.GetY());
    mDirection.SetZ(target.GetZ() - start.GetZ());
    mDirection.Normalize();
    FUN_004d8e4f(start);
    SetRadius(mEffect->GetField_7c());
    mGraphic = NULL;
    mTime = 0.0f;
    mRoll = FUN_004f8c9c() * kTwoPi;
}

EEE2DSmokeMuzzleBlast::EEE2DSmokeMuzzleBlast() : EEEffect2D(DAT_008d2668, kEffectSmokeMuzzleBlast, false)
{
}

EEE2DSmokeMuzzleBlast::~EEE2DSmokeMuzzleBlast()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DSmokeMuzzleBlast::FUN_004f8512(List *lists)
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

S32 EEE2DSmokeMuzzleBlast::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE2DSmokeMuzzleBlast::Slot18()
{
    GEColor color(1.0f, 1.0f, 1.0f);
    GE3DPoint location = mDrawnLocation;
    U32 duration = mEffect->mField_8c;
    U32 every = mEffect->GetField_84();
    float share = mDrawnTime / duration;
    float size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * share;
    float secondSize = size * 0.7f;
    float thirdSize = size * 0.55f;
    float delay = every;
    float second = mDrawnTime - delay;
    float third = mDrawnTime - (delay + delay);
    float opacity = 1.0f - ((1.0f - mEffect->GetField_b4()) + share * mEffect->GetField_b4());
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

S32 EEE2DSmokeMuzzleBlast::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mDirection.Load(*file);

    if (result == keseOK) {
        result = file->Read(mTime);
        if (result == keseOK)
            result = file->Read(mRoll);
    }
    return result;
}

S32 EEE2DSmokeMuzzleBlast::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mDirection.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK)
            result = file->Write(mRoll);
    }
    return result;
}

S32 EEE2DSmokeMuzzleBlast::Slot4c()
{
    S32 result = keseOK;
    GEVector wind = EEWorld::DAT_00918300.mWind;
    GE3DPoint location;
    float tick = gPhysicsThread->GetUnknown8c() * 1000.0f;
    float speed = mEffect->GetField_ac() * gPhysicsThread->GetUnknown8c();
    mTime += tick;
    U32 duration = mEffect->mField_8c;

    if (mTime <= duration) {
        float left = 1.0f - mTime / mEffect->GetField_b0();

        if (left < 0.0f)
            left = 0.0f;

        float step = left * left * speed;

        location.SetX(mLocation.GetX() + (wind.GetX() * tick * 0.1f + mDirection.GetX() * step));
        location.SetY(mLocation.GetY() + (wind.GetY() * tick * 0.1f + mDirection.GetY() * step));
        location.SetZ(mLocation.GetZ() + (mDirection.GetZ() * step + (wind.GetZ() + 0.00035f) * tick * 0.1f));
        FUN_004d8e4f(location);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
