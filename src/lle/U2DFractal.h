// U2DFractal: a square of random values from 0 to 1, by moving midpoints (from
// lle's exports).
#ifndef LLE_U2DFRACTAL_H
#define LLE_U2DFRACTAL_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "URandom.h"

class LLE_API U2DFractal {
public:
    // the dimension has to be a power of 2
    U2DFractal(U32 squareDimension);
    U2DFractal(U32 squareDimension, float initialValue, float roughness, U32 seed);
    virtual ~U2DFractal();

    // the value of the corner, and how much the others may differ from it
    virtual void ComputeFractal(float initialValue, float roughness, U32 seed);

    U32 GetSquareDimension() { return mSquareDimension; }
    float GetValue(U32 x, U32 y) { return mValues[x][y]; }

protected:
    virtual float GenerateFractalValue(URandom &random, float roughness, float scale, float average, U32 x, U32 y);

private:
    float **mValues;
    U32 mSquareDimension;
};

ASSERT_SIZE(U2DFractal, 0xc);

#endif
