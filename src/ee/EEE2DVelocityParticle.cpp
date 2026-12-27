#include "EEE2DVelocityParticle.h"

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

UString EEE2DVelocityParticle::DAT_008d22d8("EEE2DVelocityParticle-Data");

EEE2DVelocityParticle::EEE2DVelocityParticle(const GE3DLine &path, EEGraphicEffect *effect) : EEE2DSmokePlume(path.GetStart(), effect, kEffectVelocityParticle)
{
    mVelocity = path.GetDirection();
}

EEE2DVelocityParticle::~EEE2DVelocityParticle()
{
}

S32 EEE2DVelocityParticle::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEE2DSmokePlume::FUN_004f8d38(major, minor, file);

    S32 result = mVelocity.Load(*file);

    return result;
}

S32 EEE2DVelocityParticle::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEE2DSmokePlume::FUN_004f97bc(major, minor, file);

    S32 result = mVelocity.Save(*file);

    return result;
}

S32 EEE2DVelocityParticle::Slot4c()
{
    S32 result = keseOK;
    GEVector wind = EEWorld::DAT_00918300.mWind;
    float tick = gPhysicsThread->GetTickTime();
    float push = tick * 0.125f;
    float duration = (U32)mEffect->mField_8c;

    mAge += tick / duration;
    if (mAge <= 1.0f) {
        float left = 1.0f - mAge * duration / mEffect->mField_90;

        if (left < 0.0f)
            left = 0.0f;
        mPoint.SetX(mPoint.GetX() + (wind.GetX() * push + mVelocity.GetX() * left));
        mPoint.SetY(mPoint.GetY() + (wind.GetY() * push + mVelocity.GetY() * left));
        mPoint.SetZ(mPoint.GetZ() + (wind.GetZ() * push + mVelocity.GetZ() * left + (1.0f - mAge) * mEffect->GetField_b4() * tick));
        FUN_004d8e4f(mPoint);
    } else {
        result = kEffectIsOver;
    }
    return result;
}
