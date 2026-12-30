// Rounding down and up, written with the FPU's own rounding: VC6's casts call
// _ftol. The names are ours.
#ifndef DX7_DX7ROUNDING_H
#define DX7_DX7ROUNDING_H

#include "../common/Types.h"

#ifdef PORT
#include "../lle/UFloat.h"
#define ROUND_INTO(result, value) (result) = URoundAsFPU(value)
#else
#define ROUND_INTO(result, value) __asm fld value __asm fistp result
#endif

inline S32 RoundDown(float value)
{
    S32 result;
    ROUND_INTO(result, value);
    if (result > value)
        result--;
    return result;
}

inline S32 RoundUp(float value)
{
    S32 result;
    ROUND_INTO(result, value);
    if (result < value)
        result++;
    return result;
}

inline U32 RoundDownUnsigned(float value)
{
    U32 result;
    ROUND_INTO(result, value);
    if ((float)result > value)
        result--;
    return result;
}

#endif
