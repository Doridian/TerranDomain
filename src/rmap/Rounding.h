// The greatest integer that isn't greater than a value (our names): inline in
// the original, everywhere a point becomes a tile. Rounds as the processor is
// set to, to the nearest, and corrects that.
#ifndef RMAP_ROUNDING_H
#define RMAP_ROUNDING_H

#include "../lle/UFloat.h"

inline U32 RoundUnsigned(float value) { return (U32)URound(value); }

inline float Abs(float value) { return value < 0.0f ? -value : value; }

inline S32 Floor(float value)
{
    S32 result;
#ifdef PORT
    result = URound(value);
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

inline U32 FloorUnsigned(float value)
{
    U32 result;
#ifdef PORT
    result = RoundUnsigned(value);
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
