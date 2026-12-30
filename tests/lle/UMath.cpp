#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/GE2DPoint.h"
#include "../../src/lle/GEVector.h"
#include "../../src/lle/UMath.h"

// all bits, and those the game has: angles, cosines, coordinates
static float SomeFloat(Test &t)
{
    if (t.OneIn(50))            // UMArcCos goes over to the series there
        return t.OneIn(2) ? 0.9995f : t.RandomFloat(0.99949f, 0.99951f);
    switch (t.Random(0, 3)) {
    case 0:
        return t.RandomFloat();
    case 1:
        return t.RandomFloat(-1.001f, 1.001f);
    case 2:
        return t.RandomFloat(-10.0f, 10.0f);
    }
    return t.RandomFloat(-5000.0f, 5000.0f);
}

template<class Passed>
static void TestFunction(Test &t, U32 cases, Passed)
{
    FloatResult (*function)(Passed);
    t.Function(function);
    while (t.Case(cases)) {
        float value = SomeFloat(t);
        t.Put(value);
        t.PutFloat(function(value));
    }
}

DIFFTEST(ArcCos, "UMArcCos") { TestFunction(t, 100000, 0.0f); }
DIFFTEST(ArcTan, "UMArcTan") { TestFunction(t, 100000, PASSED(0.0f)); }

DIFFTEST(Quadratic, "UMQuadraticEquation")
{
    bool (*solve)(float, float, float, float &, float &);
    t.Function(solve);
    while (t.Case(50000)) {
        float a = t.OneIn(5) ? 0.0f : SomeFloat(t);
        float b = t.OneIn(5) ? 0.0f : SomeFloat(t);
        float c = SomeFloat(t);
        float first = 1.0f;
        float second = 2.0f;
        t.Put(solve(a, b, c, first, second));
        t.Put(first);
        t.Put(second);
    }
}

DIFFTEST(Magnitude, "GEVector::GetMagnitude")
{
    FloatResult (GEVector::*getMagnitude)() const;
    t.Function(getMagnitude);
    while (t.Case(50000)) {
        float x = SomeFloat(t);
        float y = SomeFloat(t);
        float z = SomeFloat(t);
        GEVector vector(x, y, z);
        t.PutFloat((vector.*getMagnitude)());
        t.PutFloats(&vector, sizeof(vector));
    }
}

DIFFTEST(Distance, "GE2DPoint::DistanceTo")
{
    FloatResult (GE2DPoint::*distanceTo)(const GE2DPoint &) const;
    t.Function(distanceTo);
    while (t.Case(50000)) {
        float x = SomeFloat(t);
        float y = SomeFloat(t);
        GE2DPoint point(x, y);
        float otherX = SomeFloat(t);
        float otherY = SomeFloat(t);
        GE2DPoint other(otherX, otherY);
        if (t.OneIn(10))
            other = point;
        t.PutFloat((point.*distanceTo)(other));
        t.PutFloats(&point, sizeof(point));
        t.PutFloats(&other, sizeof(other));
    }
}

// one that matches byte for byte: the tester itself has to say so
DIFFTEST(Cos, "UMCos")
{
    FloatResult (*function)(PASSED);
    t.Function(function);
    while (t.Case(50000)) {
        float value = t.OneIn(2) ? t.RandomFloat(-50.0f, 50.0f) : t.RandomFloat(-3.2f, 3.2f);
        t.PutFloat(function(value));
    }
}
