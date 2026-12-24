#include "UMath.h"

#include <float.h>

#include "UFloat.h"

// The tables' values are rounded to six decimals.
#define PI 3.1415927f

enum {
    kArcCosines = 32768,        // of a cosine of 1
    kCosines = 16384            // of an angle of pi
};

static const float kAngleToIndex = kCosines / PI;
static const float kThird = 1.0f / 3.0f;
static const float kFifth = 1.0f / 5.0f;
static const float kSeventh = 1.0f / 7.0f;

#ifdef PORT
#include <stdio.h>
#include <stdlib.h>

static float RoundToSixDecimals(float value)
{
    char text[32];
    snprintf(text, sizeof(text), "%.6f", value);
    return (float)atof(text);
}

static struct Tables {
    Tables()
    {
        for (int i = 0; i <= kArcCosines; i++)
            mArcCosines[i] = RoundToSixDecimals((float)acos((double)i / kArcCosines));
        // 198 of the original's differ from these in the last decimal
        for (int i = 0; i <= kCosines; i++)
            mCosines[i] = RoundToSixDecimals((float)cos((double)((float)i / (kCosines / PI))));
    }

    float mArcCosines[kArcCosines + 1];
    float mCosines[kCosines + 1];
} sTables;

#define sArcCosines sTables.mArcCosines
#define sCosines sTables.mCosines
#else
extern const float sArcCosines[kArcCosines + 1];
extern const float sCosines[kCosines + 1];
#endif

float UMArcCos(float cosine)
{
    if (cosine > 0.0f) {
        if (cosine < 0.9995f)
            return sArcCosines[URound(cosine * (float)kArcCosines)];
        if (cosine < 1.0f) {
            float tangent = (float)sqrt(1.0f - cosine * cosine) / cosine;
            float square = tangent * tangent;
            cosine = tangent;
            tangent *= square;
            cosine -= kThird * tangent;
            tangent *= square;
            cosine += kFifth * tangent;
            cosine -= kSeventh * (square * tangent);
            return cosine;
        }
        return 0.0f;
    }
    if (cosine < 0.0f) {
        if (cosine < -1.0f)
            cosine = -1.0f;
        return PI - UMArcCos(-cosine);
    }
    return PI / 2;
}

// the first terms of the series, for tangents up to 1
float UMArcTan(float tangent)
{
    if (tangent > 0.0f && tangent < 1.0f) {
        float square = tangent * tangent;
        float power = square * tangent;
        tangent -= kThird * power;
        power *= square;
        tangent += kFifth * power;
        tangent -= kSeventh * (square * power);
        return tangent;
    }
    if (tangent > 1.0f) {
        float inverse = 1.0f / tangent;
        if (_finite(inverse))
            return PI / 2 - UMArcTan(inverse);
        return PI / 2;
    }
    if (tangent < -1.0f) {
        float inverse = -1.0f / tangent;
        if (_finite(inverse))
            return UMArcTan(inverse) - PI / 2;
        return -PI / 2;
    }
    if (tangent < 0.0f)
        return -UMArcTan(-tangent);
    if (tangent == 0.0f)
        return 0.0f;
    return PI / 4;              // 1
}

float UMArcTan2(float y, float x)
{
    if (x != 0.0f) {
        float cosine = x / (float)sqrt(x * x + y * y);
        if (y >= 0.0f)
            return UMArcCos(cosine);
        return -UMArcCos(cosine);
    }
    if (y < 0.0f)
        return -PI / 2;
    return PI / 2;
}

float UMCos(float angle)
{
    while (angle < -PI)
        angle += 2 * PI;
    while (angle > PI)
        angle -= 2 * PI;
    if (angle < 0.0f)
        angle = -angle;
    return sCosines[URound(kAngleToIndex * angle)];
}

U32 UMGetFloatingPointPrecision()
{
    U32 control = _controlfp(0, 0);
    if ((control & _PC_24) == _PC_24)
        return _PC_24;
    if ((control & _PC_53) == _PC_53)
        return _PC_53;
    return _PC_64;
}

U32 UMGetFloatingPointRoundingMode()
{
    return _controlfp(0, 0) & _MCW_RC;
}

bool UMQuadraticEquation(float a, float b, float c, float &first, float &second)
{
    if (a != 0.0f) {
        double discriminant = b * b - 4.0f * a * c;
        a = 2.0f * a;
        first = ((float)sqrt(discriminant) - b) / a;
        second = (-b - (float)sqrt(discriminant)) / a;
        return true;
    }
    if (b != 0.0f) {
        second = first = (-c) / b;
        return true;
    }
    return false;
}

void UMSetFloatingPointPrecision(U32 precision)
{
    _controlfp(precision, _MCW_PC);
}

void UMSetFloatingPointRoundingMode(U32 mode)
{
    _controlfp(mode, _MCW_RC);
}

float UMTan(float angle)
{
    float cosine = UMCos(angle);
    if (cosine != 0.0f)
        return UMCos(PI / 2 - angle) / cosine;
    if ((angle >= 0.0f && angle < PI / 2) || (angle >= -PI && angle <= -PI / 2))
        return FLT_MAX;
    return -FLT_MAX;
}
