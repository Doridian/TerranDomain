#include "EEOrbital.h"

#include <stdio.h>

#include "../lle/GEModel.h"
#include "../lle/UMath.h"
#include "EEPhysics.h"
#include "EmpireEarth.h"

#define kRadiansPerDegree 0.017453292f              // (our names)
#define kPi 3.1415927f

// what the names of such parts begin with; then comes the speed in degrees and a _
static const UString DAT_009416b8("orbital_cw_");
static const UString DAT_009416a8("orbital_ccw_");

bool EEOrbital::FUN_005f8e3f(GEModel *model)
{
    const UString &name = model->GetName();

    if (name.EqualsIgnoreCase(DAT_009416b8, DAT_009416b8.GetLength())
        || name.EqualsIgnoreCase(DAT_009416a8, DAT_009416a8.GetLength()))
        return true;
    return false;
}

void EEOrbital::FUN_005f8e8a(GEModel *model)
{
    UString text(64);
    float speed;

    mSpeed = 0.0f;
    mModel = model;
    if (model->GetName().Equals(DAT_009416b8, DAT_009416b8.GetLength())) {
        U32 end = model->GetName().FindBackwards("_", 0xffffffff);
        U32 length = end - DAT_009416b8.GetLength();

        if (length > 0 && length < end) {
            text.Copy(model->GetName(), DAT_009416b8.GetLength(), length);
            sscanf(text, "%f", &speed);
            speed = -UMAbs(speed);
            mSpeed = speed * kRadiansPerDegree;
        }
    } else if (model->GetName().Equals(DAT_009416a8, DAT_009416a8.GetLength())) {
        U32 end = model->GetName().FindBackwards("_", 0xffffffff);
        U32 length = end - DAT_009416a8.GetLength();

        if (length > 0 && length < end) {
            text.Copy(model->GetName(), DAT_009416a8.GetLength(), length);
            sscanf(text, "%f", &speed);
            if (speed < 0.0f)
                speed = -speed;
            mSpeed = speed * kRadiansPerDegree;
        }
    }
}

void EEOrbital::FUN_005f8fcc()
{
    float angle = gPhysicsThread->GetUnknown8c() * mSpeed + mAngle;

    while (angle < -kPi)
        angle += 2.0f * kPi;
    while (angle > kPi)
        angle -= 2.0f * kPi;
    mAngle = angle;
}
