// Fords through the water between the lands.
#ifndef RMAP_SHALLOWS_H
#define RMAP_SHALLOWS_H

#include "../common/RandomMap.h"
#include "Points.h"

struct ShallowsLine {
    GE2DPoint from;
    GE2DPoint to;
};

struct ShallowsCandidate : public ShallowsLine {
    float distance;             // squared
};

typedef std::vector<ShallowsLine> ShallowsLines;

S32 FUN_10002c87(RandomMap &map);                       // GenerateShallows
// Connects the first of the points that are left with the nearest one of those
// that are connected, and with up to count - 1 more of either; then it is one
// of the connected ones.
void FUN_10002eca(PointList &left, PointList &connected, ShallowsLines &lines, U32 count);
void FUN_10003130(RandomMap &map, ShallowsLines &lines);    // raises the ground along the lines

#endif
