#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/U2DFractal.h"

DIFFTEST(Fractal, "U2DFractal::ComputeFractal")
{
    void (U2DFractal::*construct)(U32);
    void (U2DFractal::*compute)(float, float, U32);
    void (U2DFractal::*destroy)();
    t.Find("??0U2DFractal@@QAE@K@Z", construct);
    t.Find("U2DFractal::~U2DFractal", destroy);
    t.Function(compute);
    while (t.Case(400)) {
        // the class needs a power of 2
        U32 dimension = 1 << t.Random(0, t.OneIn(20) ? 8 : 6);
        U2DFractal *fractal = (U2DFractal *)operator new(sizeof(U2DFractal));
        (fractal->*construct)(dimension);
        // more than once: from what the last one left
        for (int i = t.Random(1, 2); i > 0; i--) {
            float initial = t.OneIn(8) ? t.RandomFloat() : t.RandomFloat(0.0f, 1.0f);
            float roughness = t.OneIn(8) ? t.RandomFloat() : t.RandomFloat(0.0f, t.OneIn(3) ? 5.0f : 1.0f);
            (fractal->*compute)(initial, roughness, t.OneIn(8) ? t.Random(0, 1) : t.Random());
            for (U32 x = 0; x < dimension; x++)
                t.PutFloats(fractal->mValues[x], dimension * sizeof(float));
            t.Put(fractal->mSquareDimension);
        }
        (fractal->*destroy)();
        operator delete(fractal);
    }
}
