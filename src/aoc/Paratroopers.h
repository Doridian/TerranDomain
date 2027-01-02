// The Art of Conquest's paratroopers: a plane that is filled where it's made, drops all that are in it with one parachute, and
// leaves the map. An airport makes it, and the radio man calls one.
#ifndef AOC_PARATROOPERS_H
#define AOC_PARATROOPERS_H

#include "../common/Types.h"

class EEComplexUnit;
class EEUnitClass;

const S32 kParatrooperPlane = 737;                          // dbunitset has a set with only it
const S32 kParachuteBomb = 213;
const U32 kParatrooperQueue = 4;                            // an airport's orders for them

bool IsParatrooperPlane(const EEUnitClass *unitClass);
bool CanDropParatroopers(S32 x, S32 y);
// With the best soldiers of the player (a number), or of its owner if that's -1
void FillWithParatroopers(EEComplexUnit *plane, S32 player);
void CallParatroopers(EEComplexUnit *radioMan);             // to where its order is
void LeaveMap(EEComplexUnit *plane);                        // it's nobody's any more, and dies out there

#endif
