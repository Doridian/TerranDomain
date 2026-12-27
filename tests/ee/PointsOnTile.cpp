// The points of a tile around a square, for all of them.
#include "../difftest/Difftest.h"

DIFFTEST(PointsOnTile, "FUN_0062a886")
{
    void (*points)(float, S32, S32, S32, bool, float &, float &, float &, float &, S32 &);
    S32 i = 0;

    t.Function(points);
    while (t.Case(20000)) {
        static const float sDiameters[] = { 1.0f, 0.5f, 0.25f, 0.2f, 0.1f, 1.0f / 3.0f, 0.3f };
        float x, y, stepX, stepY;
        S32 count;
        S32 place = i++;                                // each size, tile and kind in turn

        points(t.OneIn(2) ? sDiameters[t.Random(0, 6)] : t.RandomFloat(0.05f, 1.0f), place / 2 % 5, place / 10 % 11 - 5,
               place / 110 % 11 - 5, place % 2 != 0, x, y, stepX, stepY, count);
        t.Put(x);
        t.Put(y);
        t.Put(stepX);
        t.Put(stepY);
        t.Put(count);
    }
}
