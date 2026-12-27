#include "EEE2DMuzzleFlash.h"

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

EEE2DMuzzleFlash::EEE2DMuzzleFlash(EEUnit *unit, EEGraphicEffect *effect) : EEE2DImpact(unit, effect, kEffectMuzzleFlash)
{
}

EEE2DMuzzleFlash::EEE2DMuzzleFlash() : EEE2DImpact(kEffectMuzzleFlash)
{
}

EEE2DMuzzleFlash::~EEE2DMuzzleFlash()
{
}

S32 EEE2DMuzzleFlash::FUN_004f8512(List *lists)
{
    return EEE2DImpact::FUN_004f8512(lists);
}

S32 EEE2DMuzzleFlash::Slot30()
{
    mPictures.size(), mPictures.size(), mPictures.begin(), mPictures.begin(), mPictures.begin();
    GETransformation transformation = mUnit->GetComplexUnit()->mModel.GetLocation();
    EEGraphicObject *graphic = mUnit->FUN_006178fb();
    EEComplexUnit *complexUnit = mUnit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    ModelPoints_00570597 *points = mUnit->FUN_006178fb()->mWeaponMounts[animation];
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
        points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, mPoint);
    } else {
        points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, mPoint);
    }
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    U32 firstFrame = mGraphic->mFirstFrames[0];

    mTime = 0.0f;
    mDrawnFrame = 0;
    mFrame = firstFrame;
    FUN_004d8e4f(mPoint);
    SetRadius(mEffect->GetField_7c());
    return keseOK;
}

S32 EEE2DMuzzleFlash::Slot18()
{
    return EEE2DImpact::Slot18();
}

S32 EEE2DMuzzleFlash::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    return EEE2DImpact::FUN_004f8d38(major, minor, file);
}

S32 EEE2DMuzzleFlash::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    return EEE2DImpact::FUN_004f97bc(major, minor, file);
}

S32 EEE2DMuzzleFlash::Slot4c()
{
    return EEE2DImpact::Slot4c();
}
