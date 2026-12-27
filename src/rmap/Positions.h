// Where the players and the neutrals are.
#ifndef RMAP_POSITIONS_H
#define RMAP_POSITIONS_H

#include "../common/RandomMap.h"
#include "Points.h"

// where a member of a team is on the ring
struct RingPosition {
    float distance;
    float angle;
    U32 member;
};

S32 FUN_10002173(RandomMap &map, float riverWidth);     // GenerateNeutralPositions
S32 FUN_10002438(RandomMap &map);                       // GeneratePlayerPositions
// Shares the points out to the teams, so that the members are near each other.
void FUN_1000263c(RandomMap &map, std::vector<RandomMapTeam> &teams, PointList &points);
// Moves the members of a team together, to no more than the angle from one to
// the next.
void FUN_100034e8(std::vector<RandomMapTeam> &teams, const RandomMapRing &ring, float maxAngle);
float FUN_10003aad(float angle);                        // from -pi to pi
// Moves the new areas' positions from or to the map's center, to tiles.
void FUN_10003ae0(RandomMap &map);

#endif
