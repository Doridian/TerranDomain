// Rounding as the FPU does it, to the nearest (our name). VC6's casts call
// _ftol, which cuts off.
#ifndef LLE_UFLOAT_H
#define LLE_UFLOAT_H

#include "../common/Types.h"

#ifdef PORT
#include <math.h>

inline S32 URound(float value) { return (S32)lrintf(value); }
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

#endif
