// Units' sounds, as they're heard at the camera (UnitFunctions.h).
#include "UnitFunctions.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/GEViewport.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EETile.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <math.h>

// what the numbers are for (our names)
static const float kDopplerFactor = 0.05f;      // of a unit's velocity

// The Doppler effect: with v the unit's velocity in units of the sound's and c the
// cosine between where it goes and where the camera is, sqrt(1 - v * v) over
// 1 - v * (v + c) / (1 - v * c). That's as light has it, not sound.
void FUN_0062d22b(EEUnit *unit, EESoundObject *, float *volume, float *, float *pitch)
{
    GE3DPoint camera(EEWorld::DAT_00918300.mUnknown1c.GetX(), EEWorld::DAT_00918300.mUnknown1c.GetY(),
                     EEWorld::DAT_00918300.mUnknown1c.GetZ());
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    float velocity = complexUnit->mVelocity;
    GEVector forward(0.0f, velocity, 0.0f);
    GEVector way(0.0f, 0.0f, 0.0f);
    GEVector toCamera(0.0f, 0.0f, 0.0f);

    if (*volume > 0.0f && velocity > 0.0f) {
        location.SetX(complexUnit->mModel.GetLocation().GetX());
        location.SetY(complexUnit->mModel.GetLocation().GetY());
        location.SetZ(complexUnit->mModel.GetLocation().GetZ());
        toCamera.SetX(camera.GetX() - location.GetX());
        toCamera.SetY(camera.GetY() - location.GetY());
        toCamera.SetZ(camera.GetZ() - location.GetZ());
        if (toCamera.GetX() < -0.0001f || toCamera.GetX() > 0.0001f || toCamera.GetY() < -0.0001f
            || toCamera.GetY() > 0.0001f || toCamera.GetZ() < -0.0001f || toCamera.GetZ() > 0.0001f) {
            toCamera.Normalize();
        } else {
            toCamera.SetX(0.0f);
            toCamera.SetY(0.0f);
            toCamera.SetZ(0.0f);
        }
        complexUnit->mModel.GetLocation().Apply(forward, way);
        location += way;                                // and isn't looked at again
        if (way.GetX() < -0.0001f || way.GetX() > 0.0001f || way.GetY() < -0.0001f || way.GetY() > 0.0001f
            || way.GetZ() < -0.0001f || way.GetZ() > 0.0001f) {
            way.Normalize();
        } else {
            way.SetX(0.0f);
            way.SetY(0.0f);
            way.SetZ(0.0f);
        }

        float cosine = toCamera.GetX() * way.GetX() + toCamera.GetY() * way.GetY() + toCamera.GetZ() * way.GetZ();
        float speed = velocity * kDopplerFactor;
        *pitch = (float)sqrt(1.0f - velocity * velocity * 0.0025f)
            / (1.0f - (speed + cosine) / (1.0f - speed * cosine) * speed);
    }
}
