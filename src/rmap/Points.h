// Spreads points over a ring: the players' and the neutrals' positions.
#ifndef RMAP_POINTS_H
#define RMAP_POINTS_H

#include "../common/RandomMap.h"

typedef std::vector<GE2DPoint> PointList;

// The next functions come in two forms: among the points, and with others that
// stay where they are.

// Pushes the nearest two apart, by step each, while they are no further apart
// (squared) than that. Returns the square of the least distance.
float FUN_1000ad52(PointList &points, const RandomMapRing &ring, float step, float distance, U32 maxLoops);
float FUN_1000ad9b(PointList &points, PointList &fixed, const RandomMapRing &ring, float step, float distance,
                   U32 maxLoops);
// the one nearest to a point
float FUN_1000adea(PointList &points, const GE2DPoint &point, GE2DPoint *&nearest);
// Pushes them apart until it helps no more: the mean of the last samples has
// changed by less than the threshold. Returns that mean.
float FUN_1000ae2c(PointList &points, const RandomMapRing &ring, float step, float samples, float threshold,
                   U32 maxLoops);
float FUN_1000aeb3(PointList &points, PointList &fixed, const RandomMapRing &ring, float step, float samples,
                   float threshold, U32 maxLoops);
// the nearest two
float FUN_1000af40(PointList &points, GE2DPoint *&first, GE2DPoint *&second);
float FUN_1000afa8(PointList &points, PointList &fixed, GE2DPoint *&first, GE2DPoint *&second);
// URandom::Generate before it's rounded to float (our name), which the original
// has inline in places. A call here, or VC6 would multiply by the factor that
// follows before it divides, and that rounds differently, seen with the FPU at
// 24 bits. The modulus is always 2^31.
double GenerateUnrounded(URandom &random);
// a point in the ring at the angle, and the angle for the next one
void FUN_1000b045(URandom &random, const RandomMapRing &ring, GE2DPoint &point, float &angle);
// random points in the ring
void FUN_1000b0fc(URandom &random, const RandomMapRing &ring, PointList &points);
// pushes the nearest two apart once, and back into the ring
void FUN_1000b1f0(PointList &points, const RandomMapRing &ring, float step);
void FUN_1000b419(PointList &points, PointList &fixed, const RandomMapRing &ring, float step);

#endif
