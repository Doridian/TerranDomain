// The scan for the hull of a set of tiles (U2DGrahamsAlgorithm.h) by itself; the
// hulls that use it are in Hulls.cpp.
#include "../difftest/Difftest.h"

#include <math.h>

#define private public
#define protected public
#define U2DPOINT_INLINE
#include "../../src/lle/U2DConvexHull.h"
#undef protected
#undef private

typedef U2DPoint<S32> Point;

DIFFTEST(GrahamsScan, "U2DGrahamsAlgorithm<long>::Scan")
{
    void (U2DGrahamsAlgorithm<S32>::*scan)(std::vector<Point> &);
    t.Function(scan);
    while (t.Case(3000)) {
        U2DGrahamsAlgorithm<S32> algorithm;
        // in order around the first, or the first two get lost
        S32 count = t.Random(0, 12);
        double angle = 0.0;
        for (S32 i = 0; i < count; i++) {
            U2DGrahamsAlgorithm<S32>::IndexedPoint point;
            if (i > 0) {
                angle += t.RandomFloat(0.1f, 0.25f);
                float distance = t.RandomFloat(60.0f, 200.0f);
                point.mPoint.SetXY((S32)(cos(angle) * distance), (S32)(sin(angle) * distance));
            }
            algorithm.mPoints.push_back(point);
        }
        std::vector<Point> hull;
        (algorithm.*scan)(hull);
        t.Put(hull.size());
        for (U32 j = 0; j < hull.size(); j++)
            t.Put(&hull[j], sizeof(Point));
    }
}
