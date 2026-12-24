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

static void TestFunction(Test &t, U32 cases)
{
    double (*function)(float);
    t.Function(function);
    while (t.Case(cases)) {
        float value = SomeFloat(t);
        t.Put(value);
        t.Put(function(value));
    }
}

DIFFTEST(ArcCos, "UMArcCos") { TestFunction(t, 100000); }
DIFFTEST(ArcTan, "UMArcTan") { TestFunction(t, 100000); }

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
    double (GEVector::*getMagnitude)() const;
    t.Function(getMagnitude);
    while (t.Case(50000)) {
        GEVector vector(SomeFloat(t), SomeFloat(t), SomeFloat(t));
        t.Put((vector.*getMagnitude)());
        t.Put(&vector, sizeof(vector));
    }
}

DIFFTEST(Distance, "GE2DPoint::DistanceTo")
{
    double (GE2DPoint::*distanceTo)(const GE2DPoint &) const;
    t.Function(distanceTo);
    while (t.Case(50000)) {
        GE2DPoint point(SomeFloat(t), SomeFloat(t));
        GE2DPoint other(SomeFloat(t), SomeFloat(t));
        if (t.OneIn(10))
            other = point;
        t.Put((point.*distanceTo)(other));
        t.Put(&point, sizeof(point));
        t.Put(&other, sizeof(other));
    }
}

// one that matches byte for byte: the tester itself has to say so
DIFFTEST(Cos, "UMCos")
{
    double (*function)(float);
    t.Function(function);
    while (t.Case(50000)) {
        float value = t.OneIn(2) ? t.RandomFloat(-50.0f, 50.0f) : t.RandomFloat(-3.2f, 3.2f);
        t.Put(function(value));
    }
}
