// The tables of UMArcCos and UMCos. The original has them as data; a port
// computes the same bits, all of them (make difftest compares). Its developers
// printed them as source with six decimals: "-0.000000" for half of pi, which
// VC6 reads as 0, not -0.
#ifndef LLE_UMATHTABLES_H
#define LLE_UMATHTABLES_H

#include "../common/Types.h"

#define PI 3.1415927f

enum {
    kArcCosines = 32768,        // of a cosine of 1
    kCosines = 16384            // of an angle of pi
};

#ifdef PORT
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

inline KEPT RoundToSixDecimals(float value)
{
    char text[32];
    snprintf(text, sizeof(text), "%.6f", value);
    return (float)atof(text) + 0.0f;    // not -0
}

static struct Tables {
    Tables()
    {
        for (int i = 0; i <= kArcCosines; i++)
            mArcCosines[i] = RoundToSixDecimals((float)acos((double)i / kArcCosines));
        // the angle is rounded to a float, and so is the cosine before it's printed
        for (int i = 0; i <= kCosines; i++)
            mCosines[i] = RoundToSixDecimals((float)cos((double)(float)((double)i * PI / kCosines)));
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

#endif
