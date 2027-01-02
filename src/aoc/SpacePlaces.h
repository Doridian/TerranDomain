// Where The Art of Conquest's buildings at the edge of space stand, and which way they face.
#ifndef AOC_SPACEPLACES_H
#define AOC_SPACEPLACES_H

#include "../common/Types.h"

class EEPlayer;

// (our name) Whether a class is built at the edge of space: docks, turrets and stations of space
bool IsBuiltAtSpace(U32 unitClass);
// (our name) Ground that one can walk on: no water, cliff or space
bool IsGround(S32 terrain);
// Whether a space dock can be around the corner of four tiles whose upper one this is: it covers one to three tiles of a planet at
// its edge, or its corner, and has two more beside it
bool CanSpaceDockStand(S32 x, S32 y, EEPlayer *player);
// The yaw with which it faces space there
float SpaceDockYaw(S32 x, S32 y);
// The side on which there's most space, and that on which a navy yard has water: EEComplexUnit::mUnknown26c's
S32 SideTowardsSpace(S32 x, S32 y);
S32 SideTowardsWater(S32 x, S32 y);
// The yaw of a building that faces a side
float YawOfSide(S32 side);

#endif
