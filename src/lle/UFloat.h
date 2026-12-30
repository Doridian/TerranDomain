// Rounding as the FPU does it, to the nearest (our name). VC6's casts call
// _ftol, which cuts off.
#ifndef LLE_UFLOAT_H
#define LLE_UFLOAT_H

#include "../common/Types.h"

#ifdef PORT
#include <math.h>

// 0x80000000 for what doesn't fit and what isn't a number, as fistp has it (our name)
inline S32 URoundAsFPU(double value) { return value >= -2147483648.5 && value < 2147483647.5 ? (S32)lrint(value) : (S32)0x80000000; }

inline S32 URound(float value) { return URoundAsFPU(value); }
#else
inline S32 URound(float value)
{
    S32 result;
    __asm {
        fld value
        fistp result
    }
    return result;
}
#endif

// The next whole number, or the value if it is one (our name)
inline S32 URoundUpS32(float value)             // (our name)
{
#ifdef PORT
    return (S32)ceilf(value);
#else
    S32 result;
    __asm {
        fld value
        fistp result
    }
    if (result < value)
        result++;
    return result;
#endif
}

// The whole number before, or the value if it is one (our name)
inline S32 URoundDownS32(float value)
{
#ifdef PORT
    return (S32)floorf(value);
#else
    S32 result;
    __asm {
        fld value
        fistp result
    }
    if (result > value)
        result--;
    return result;
#endif
}

inline KEPT URoundUp(float value)
{
#ifdef PORT
    return ceilf(value);
#else
    S32 result;
    __asm {
        fld value
        fistp result
    }
    if (result < value)
        result++;
    return (float)result;
#endif
}

#endif
