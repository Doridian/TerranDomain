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

#define MIN(first, second) ((first) < (second) ? (first) : (second))
#define MAX(first, second) ((first) > (second) ? (first) : (second))
#define CLAMP(value, least, most) MAX(MIN(value, most), least)

// what the numbers are for (our names)
static const float kMiddle = 0.25f;             // up to here from the middle of the view it's not at a side
static const float kFadeSides = 0.25f;          // so much of the view further than its edge it's gone
static const float kFadeBehind = 4.0f;          // and so many tiles behind the camera
static const float kNearCamera = 25.0f;         // squared: heard, however far from the view
static const float kDopplerFactor = 0.05f;      // of a unit's velocity
static const float kFadeFrom = 27.0f;           // tiles ahead of the camera
static const float kFadeTo = 35.0f;
static const float kFadeAhead = 0.125f;         // 1 / (kFadeTo - kFadeFrom)
static const float kPerSide = 1.0f / (1.0f - kMiddle);
static const float kPerFadeSides = 1.0f / kFadeSides;
static const float kPerFadeBehind = 1.0f / kFadeBehind;

// Where on the view a place is, -1 to 1, and how far ahead of the camera
void FUN_0053c193(const GE3DPoint &location, GE3DPoint &screen, float &ahead)
{
    GE3DPoint seen(0.0f, 0.0f, 0.0f);
    GE3DPoint normalized(0.0f, 0.0f, 0.0f);

    EERenderObject::DAT_008d2768.GetCameraInverse().Apply(location, seen);
    if (!DAT_00919461)
        EERenderObject::DAT_008d2768.NormalizePerspectiveCameraPoint(seen, normalized, ahead);
    else
        EERenderObject::DAT_008d2768.NormalizeOrthographicCameraPoint(seen, normalized, ahead);

    float scale = ahead != 0.0f ? 1.0f / ahead : 1.0f;
    screen.SetX(normalized.GetX() * scale);
    screen.SetY(normalized.GetY() * scale);
    screen.SetZ(normalized.GetZ() * scale);
}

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

// It fades at the edges of what's seen and with the distance, and what the player
// doesn't see he doesn't hear.
void FUN_0062ecd1(float volume, const GE3DPoint &location, float *result, float *pan, float *pitch, float)
{
    GE3DPoint camera(0.0f, 0.0f, 0.0f);
    GE3DPoint screen(0.0f, 0.0f, 0.0f);
    float edge = DAT_00919470.GetYClippingPlane();
    float ahead;
    float loudness = 1.0f;
    float other = 1.0f;
    float side = 0.0f;
    S32 y = UMFloor(location.GetY());
    S32 x = UMFloor(location.GetX());
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    if (tile == NULL || !tile->FUN_0044e46e(EEWorld::DAT_00918300.GetOwnPlayer())) {
        *pitch = 1.0f;
        *pan = 0.0f;
        *result = 0.0f;
        return;
    }

    FUN_0053c193(location, screen, ahead);

    float at = ahead < 0.0f ? -screen.GetX() : screen.GetX();
    if (at < -kMiddle)
        side = -((-at - kMiddle) * kPerSide);
    else if (at > kMiddle)
        side = (at - kMiddle) * kPerSide;

    EEWorld::DAT_00918300.mUnknown1c.GetPosition(camera);
    if (camera.DistanceToSquared(location) > kNearCamera) {
        if (screen.GetX() < -1.0f)
            loudness = 1.0f - (-screen.GetX() - 1.0f) * kPerFadeSides;
        else if (screen.GetX() > 1.0f)
            loudness = 1.0f - (screen.GetX() - 1.0f) * kPerFadeSides;
        if (screen.GetY() < -edge)
            other = 1.0f - (-screen.GetY() - edge) * kPerFadeSides;
        else if (screen.GetY() > edge)
            other = 1.0f - (screen.GetY() - edge) * kPerFadeSides;
        if (other < loudness)
            loudness = other;
    }
    if (ahead < 0.0f)
        other = -ahead > kFadeBehind ? 0.0f : 1.0f - kPerFadeBehind * -ahead;
    else if (ahead >= kFadeFrom)
        other = (kFadeTo - ahead) * kFadeAhead;
    if (other < loudness)
        loudness = other;

    *pitch = 1.0f;
    *pan = CLAMP(side, -1.0f, 1.0f);
    *result = CLAMP(loudness, 0.0f, 1.0f) * volume;
}
