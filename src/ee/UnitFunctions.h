// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEComplexUnit;
class EEPlayer;
class RTSPlayer;
class RTSTile;
class EEUnit;
class EEUnitClass;
class GE3DPoint;

bool EEUUGetIsUnitClassTargetable(EEUnitClass *unitClass);                  // whether it is one that others go after when hit
bool FUN_00631a70(EEUnit *unit, EEPlayer *player);          // whether it is hidden from the player
bool FUN_00630e07(EEComplexUnit *unit, EEUnit *target);   // whether the unit can heal it
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it
EEComplexUnit *FUN_006311a8(EEUnit *unit, EEComplexUnit *part);     // the nearest to the unit of the parts of a gate
void FUN_0062c963(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // where to fire at it from, if it moves
void FUN_0062cf6a(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // the same if it doesn't
bool FUN_0062d696(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile);
bool FUN_0062f730(EEComplexUnit *unit);                     // whether there's an enemy near that it sees
void FUN_00629ce5(EEComplexUnit *farm, EEComplexUnit *unit);   // sends the unit to gather there, or to build it
// the tiles around another unit, for FUN_0062c697
void FUN_0062c315(EEComplexUnit *unit, EEUnit *other, bool, S32, S32, std::vector<U2DPoint<S32> > &tiles);
// the first of the tiles where the unit can stand to be at the other, and not
// with the way to it blocked
bool FUN_0062c697(std::vector<U2DPoint<S32> > &tiles, EEComplexUnit *unit, EEUnit *other, bool isBlockedOk,
                  GE3DPoint &location);
// whether something is in the way between two tiles, and the tile where
bool FUN_00637d65(S32 fromX, S32 fromY, S32 toX, S32 toY, float *height, S32 *x, S32 *y);
bool FUN_0062bfca(EEComplexUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, bool, S32 toX, S32 toY, bool, GE3DPoint *location);  // whether the unit can stand there, and where
EEUnit *FUN_0062f192(EEComplexUnit *unit, U32 player, EEUnitClass *unitClass); // makes it another class's
void FUN_0062f4d3(EEComplexUnit *unit, EEComplexUnit *storage);    // brings what it carries
bool FUN_0062fb49(EEComplexUnit *granary, std::vector<EEComplexUnit *> &granaries);  // those beside it, with it
EEComplexUnit *FUN_0062fc5f(EEComplexUnit *granary, bool, S32 *distance);    // a farm of its, or NULL
void FUN_00630c3b(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // the tiles on its sides
void FUN_00631425(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // those at its corners
bool FUN_00631634(EEComplexUnit *unit, EEUnit *resource);   // whether it's near enough to gather
bool FUN_00631777(const GE3DPoint &location, EEComplexUnit *unit, EEUnit *resource);    // the same from elsewhere
bool FUN_0063286b(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // whether it can go there, and where to
bool FUN_00632a11(EEComplexUnit *unit, EEComplexUnit *target, GE3DPoint &location);
bool FUN_00629759(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // whether something is in the way of a building there, and what
bool FUN_006297c1(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // the same for good
unsigned char FUN_0062e5d2(EEUnit *unit, EEPlayer *player, U32 unitClass, bool);    // 2: it's in the way of it
bool FUN_00631537(EEComplexUnit *unit, EEComplexUnit *target);  // whether it's near enough to build it
S32 FUN_0063646b(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEUnit *> &units);   // adds what stands there
void FUN_0063892e(EEUnit *building, EEUnitClass *unitClass, RTSPlayer *player, const U2DPoint<S32> &tile, bool);    // sends off what's in the way
void FUN_00635629(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);
float FUN_00635924(EEComplexUnit *unit, const U2DPoint<S32> &tile, S32 most, bool);    // how long the way is, 10000 without
S32 FUN_00636262(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units);    // the complex units there
void FUN_006363cd(U32 set, U32 player, std::vector<EEUnit *> &units);     // a player's units that are in a set
void FUN_00636734(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);    // where one can stand around it
S32 FUN_00636c96(EEUnit *resource);                         // the index of EEUnitClassUpgrade::mTimes, or -1
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, S32 *, S32 *, S32 *);

// ee:0062d528, in another file: the way from one place to another, as a yaw
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target);    // whether it can convert or heal it
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it

#endif
