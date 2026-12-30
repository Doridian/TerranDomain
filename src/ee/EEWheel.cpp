#include "EEWheel.h"

#include "../lle/GEModel.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEComplexUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

static const UString sWheel("wheel");

EEWheel::EEWheel(GEModel *model)
{
    mModel = model;
    mRadius = model->GetBoundingBox(0).GetHeight() * 0.5f;
    mAngle = 0.0f;
}

EEWheel::EEWheel(const EEWheel &other)
{
    mModel = other.mModel;
    mRadius = other.mRadius;
    mAngle = other.mAngle;
}

EEWheel::~EEWheel()
{
}

bool EEWheel::FUN_0062890f(GEModel *model)
{
    return model->GetName().EqualsIgnoreCase(sWheel, sWheel.GetLength());
}

void EEWheel::FUN_00628935(EEComplexUnit *unit)
{
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    KEPT radius = unit->mModel.GetScale() * mRadius;
    if (radius < -0.0001f || radius > 0.0001f) {
        if (unit->mCurrentPhysicsAction == 0 || unit->mCurrentPhysicsAction == 4 || unit->mCurrentPhysicsAction == 5) {
            float moving = UMAbs(unit->mVelocity) * upgrade->GetPerSpeed();
            KEPT turning = UMAbs(unit->mAngularVelocity.GetYaw()) * upgrade->GetPerMaxAngularVelocity();
            KEPT amount = moving > turning ? moving : turning;
            if (amount >= 0.1f) {
#ifdef PORT
                KEPT angle = mAngle - gPhysicsThread->GetUnknown8c() * upgrade->GetSpeed() * amount / radius;
                mAngle = angle;
                while (angle < -3.1415927f) {
                    angle = mAngle + 3.1415927f;
                    mAngle = angle;
                }
#else
                mAngle -= gPhysicsThread->GetUnknown8c() * upgrade->GetSpeed() * amount / radius;
                while (mAngle < -3.1415927f)
                    mAngle += 3.1415927f;
#endif
            }
        }
    }
}
