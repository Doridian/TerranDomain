// The engine's mathematics (from lle's exports): quick and rough ones, and the
// processor's precision.
#ifndef LLE_UMATH_H
#define LLE_UMATH_H

#include "LLEApi.h"
#include "UFloat.h"

#include <math.h>

LLE_API KEPT UMArcCos(float cosine);
LLE_API KEPT UMArcTan(PASSED tangent);
LLE_API KEPT UMArcTan2(float y, float x);
LLE_API KEPT UMCos(PASSED angle);
LLE_API KEPT UMTan(float angle);

// a x^2 + b x + c = 0; false when a and b are 0. Doesn't look for roots of
// negative numbers.
LLE_API bool UMQuadraticEquation(float a, float b, float c, float &first, float &second);

// the flags of _controlfp
LLE_API U32 UMGetFloatingPointPrecision();
LLE_API U32 UMGetFloatingPointRoundingMode();
LLE_API void UMSetFloatingPointPrecision(U32 precision);
LLE_API void UMSetFloatingPointRoundingMode(U32 mode);

class LLE_API UMFastMath {
public:
    static void BuildSqrtTable();       // there was a table once
    static KEPT Sqrt(KEPT value) { return (KEPT)sqrt(value); }
};

// not exported: inline in the original's header, by the code of its users
#define kUMHalfPi 1.5707964f
#define kUMTwoPi 6.2831855f

inline KEPT UMSin(KEPT angle) { return UMCos(kUMHalfPi - angle); }

// A macro in the original as well: the brackets around a getter's call decide the order in which a sum of such
// squares is added (GE3DLine::Intersects with a sphere)
#define UM_SQUARE(value) ((value) * (value))

inline KEPT UMAbs(KEPT value) { return value < 0.0f ? -value : value; }
inline S32 UMAbs(S32 value) { return value >= 0 ? value : -value; }

// The nearest integer, a half to the greater one. Written out, not with URound:
// the original reads the moved value again. The conversion rounds as the
// processor is set to: to the nearest, which the comparison then corrects.
inline S32 UMRoundToNearest(float value)
{
    float moved = value + 0.5f;
    S32 result;
#ifdef PORT
    result = URoundAsFPU(moved);
#else
    __asm {
        fld moved
        fistp result
    }
#endif
    if ((float)result > moved)
        result--;
    return result;
}

// The greatest integer that isn't greater, by the same trick, and of what isn't
// negative
inline S32 UMFloor(float value)
{
    S32 result;
#ifdef PORT
    result = URoundAsFPU(value);
#else
    __asm {
        fld value
        fistp result
    }
#endif
    if ((float)result > value)
        result--;
    return result;
}

// The least integer that isn't less
inline S32 UMCeil(float value)
{
    S32 result;
#ifdef PORT
    result = URoundAsFPU(value);
#else
    __asm {
        fld value
        fistp result
    }
#endif
    if ((float)result < value)
        result++;
    return result;
}

inline U32 UMCeilUnsigned(float value)
{
    U32 result;
#ifdef PORT
    result = URoundAsFPU(value);
#else
    __asm {
        fld value
        fistp result
    }
#endif
    if ((float)result < value)
        result++;
    return result;
}

inline U32 UMFloorUnsigned(float value)
{
    U32 result;
#ifdef PORT
    result = URoundAsFPU(value);
#else
    __asm {
        fld value
        fistp result
    }
#endif
    if ((float)result > value)
        result--;
    return result;
}

#endif
