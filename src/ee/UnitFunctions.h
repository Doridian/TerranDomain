// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"

#include "../lle/U2DPoint.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

#include <algorithm>
#include <vector>

class EEComplexUnit;
class EEGhostUnit;
class EEGraphicObject;
class GE3DPoint;
class GETransformation;
class EEPlayer;
class RTSPlayer;
class RTSTile;
class EEUnit;
class EEUnitClass;
class EEUnitClassUpgrade;

extern const float DAT_0082c730;                            // -10000: no place

// The game's random numbers for std::random_shuffle (our name).
struct ShuffleRandom {
    S32 operator()(S32 count) const
    {
        S32 last = count - 1;
        if (last < 0)
            last = 0;
        return gPhysicsThread->FUN_005531c2(0, last);
    }
};

// ee:0042f21c for tiles: shuffles them. The iterators are the caller's own.
template <class Iterator>
void FUN_0042f21c(Iterator &first, Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

// ee:00440311: the same for numbers. It has a name of its own because the hook
// finds the original's by the name alone, and the two have elements of different sizes.
template <class Iterator>
void FUN_00440311(Iterator &first, Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

U32 FUN_0055dd66(EEUnit *unit);                             // which statistic counts units of its kind, 0 for none
void FUN_0062f971(U32 flags, std::vector<U32> &bits);   // adds each flag that's set
bool EEUUGetIsUnitClassTargetable(EEUnitClass *unitClass);  // whether it is one that others go after when hit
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
// a place next to a transport's landing for it to stand, and which way
bool FUN_0062d91e(const GE3DPoint &from, EEUnitClass *unitClass, EEUnit *at, bool, GETransformation &location);
void FUN_00668465(const UString &name, EEPlayer *player);   // gives the player a civilization of the game's
EEUnit *FUN_0062f192(EEComplexUnit *unit, U32 player, EEUnitClass *unitClass); // makes it another class's
void FUN_0062f4d3(EEComplexUnit *unit, EEComplexUnit *storage);    // brings what it carries
bool FUN_0062fb49(EEComplexUnit *granary, std::vector<EEComplexUnit *> &granaries);  // those beside it, with it
EEComplexUnit *FUN_0062fc5f(EEComplexUnit *granary, bool, S32 *distance);    // a farm of its, or NULL
void FUN_00630b90(S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles);     // the tiles around a rectangle
void FUN_00630de5(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles, bool);      // those around a unit
void FUN_00630c3b(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // the tiles on its sides
void FUN_00631425(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // those at its corners
bool FUN_00631634(EEComplexUnit *unit, EEUnit *resource);   // whether it's near enough to gather
bool FUN_00631777(const GE3DPoint &location, EEComplexUnit *unit, EEUnit *resource);    // the same from elsewhere
bool FUN_0063286b(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // whether it can go there, and where to
bool FUN_00632a11(EEComplexUnit *unit, EEComplexUnit *target, GE3DPoint &location);
bool FUN_00629759(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // whether something is in the way of a building there, and what
bool FUN_006297c1(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // the same for good
unsigned char FUN_0062e5d2(EEUnit *unit, EEPlayer *player, U32 unitClass, bool);    // 2: it's in the way of it
bool FUN_00638d2a(EEPlayer *player, U32 unitClass, S32 x, S32 y, std::vector<EEUnit *> *inTheWay, bool);   // whether it can be built there
EEUnit *FUN_0062ef8a(EEPlayer *player, U32 unitClass, S32 x, S32 y);    // starts a building there, and pays for it
void FUN_00629859(EEActiveGroup *group, std::vector<EEUnit *> &parts);     // deals out the parts of a wall to build
// builds a wall from one point to another, and adds its parts
void FUN_00629ddb(GE2DPoint start, GE2DPoint end, EEUnitClass *unitClass, EEPlayer *player, bool isPaid, bool,
                  std::vector<EEUnit *> &parts);
bool FUN_00631537(EEComplexUnit *unit, EEComplexUnit *target);  // whether it's near enough to build it
S32 FUN_0063646b(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEUnit *> &units);   // adds what stands there
void FUN_0063892e(EEUnit *building, EEUnitClass *unitClass, RTSPlayer *player, const U2DPoint<S32> &tile, bool);    // sends off what's in the way
// adds the tiles in a square around one, with or without its last row and column
void FUN_006355cc(S32 x, S32 y, S32 distance, bool isWhole, std::vector<U2DPoint<S32> > &tiles);
void FUN_00635629(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);
float FUN_00635924(EEComplexUnit *unit, const U2DPoint<S32> &tile, S32 most, bool);    // how long the way is, 10000 without
S32 FUN_00636262(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units);    // the complex units there
void FUN_006363cd(U32 set, U32 player, std::vector<EEUnit *> &units);     // a player's units that are in a set
void FUN_00633338(S32 x, S32 y, S32 distance, std::vector<U2DPoint<S32> > &tiles);   // the tiles in a square around one
void FUN_00636734(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);    // where one can stand around it
S32 FUN_00636c96(EEUnit *resource);                         // the index of EEUnitClassUpgrade::mTimes, or -1
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, S32 *, S32 *, S32 *);

// ee:0062d460, the same: the angle between north and the way from the second
// place to the first, 0 to pi
float FUN_0062d460(const GE3DPoint &to, const GE3DPoint &from);
// ee:0062d528, in another file: the way from one place to another, as a yaw
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target);    // whether it can convert or heal it

EEGraphicObject *FUN_0062c5c3(EEPlayer *player, EEUnitClass *unitClass);    // what's shown until its own is loaded
bool FUN_0062c7c8(const U2DPoint<S32> &tile, EEComplexUnit *unit);  // whether the unit can stand there
// ee:0062d528, in another file: the way from one place to another, as a yaw
// a free place for a unit at the sides of a square: whether there is one
bool FUN_0062e201(const GE3DPoint &from, EEUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 distance,
                  bool, bool, bool isNearest, bool overWater, GETransformation &location, EEUnit *other);
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);
void FUN_00630c3b(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);  // the tiles on its sides
void FUN_00631425(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // those at its corners
// the tile so many tiles away: 0 to 7 are south-west, west, north-west, north, south, south-east, east, north-east
void FUN_00632e7c(S32 x, S32 y, S32 *otherX, S32 *otherY, S32 direction, S32 distance);
void FUN_0063305a(EEComplexUnit *unit, std::vector<U2DPoint<S32> > &tiles, float more);     // the tiles it stands on
void FUN_00635629(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);
float FUN_00637b76(float yaw, float least, float most);     // turned by a random part of a turn, in percent
void FUN_005f8554(float x, float y, float radius, EEPlayer *player);    // the player sees a circle
void FUN_005f896f(float x, float y, float radius, EEPlayer *player);    // and doesn't any more
void FUN_005f8cc4(float x, float y, float newX, float newY, float radius, EEPlayer *player);    // sees another one
bool FUN_0062c665(S32 technology, S32 other);               // whether they are the same: two of them are
bool FUN_0062cbb3(EEComplexUnit *unit, EEUnitClassUpgrade *upgrade, const GE3DPoint &from, const GE3DPoint &to,
                  float &angle);                            // whether a projectile of it flies so far
void FUN_0062a4b8(EEComplexUnit *unit, GE3DPoint &location);   // as deep as it goes there
void FUN_00630a9e(EEComplexUnit *unit, GE3DPoint &location);
EEComplexUnit *FUN_00630e9c(EEUnit *resource);              // one who waits for a resource, or NULL
bool FUN_00631444(EEComplexUnit *unit, EEUnit *target);     // whether it's in range: of one that shoots,
bool FUN_0063189c(EEComplexUnit *unit, EEUnit *target);     // of one whose projectile flies in an arc,
bool FUN_00631935(EEComplexUnit *unit, EEUnit *target, float distance);     // and of a mField_3b0
// the square of how far a target is, from the unit or from another place
void FUN_00633413(EEComplexUnit *unit, EEUnit *&target, GE3DPoint &location, EEUnit *other);    // what it aims at
float FUN_00633541(EEComplexUnit *unit, EEUnit *target, float x = DAT_0082c730, float y = DAT_0082c730);
bool FUN_00637d65(S32 fromX, S32 fromY, S32 toX, S32 toY, float *height, S32 *x, S32 *y);   // whether the ground's in the way
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, S32 *, S32 *, S32 *);
void FUN_0063854f(const GETransformation &location, EEComplexUnit *unit, S32 &x, S32 &y);   // puts it there
EEUnit *FUN_0062ebd2(EEComplexUnit *unit);                  // the target for it near its tile, or another tile
EEUnit *FUN_0062ebee(EEComplexUnit *unit, S32 x, S32 y, float factor);  // factor: of its line of sight
// which animation of its graphic a gate's part is, and turns it
S32 FUN_006029ef(GETransformation &location, S32 direction, S32 part);
void FUN_00602b38(const U2DPoint<S32> &middle, S32 direction, std::vector<U2DPoint<S32> > &tiles);    // a gate's
void FUN_006383e9(EEGhostUnit *ghost, S32 piece, S32 steepness);        // the piece of a wall
void FUN_00636c0e(const U2DPoint<S32> &granary, S32 index, U2DPoint<S32> &place);   // of a farm around it
// whether a class's unit can be built on a tile, and a volcano
bool FUN_00638d4f(EEPlayer *player, U32 unitClass, const GE3DPoint &location, S32 x, S32 y, S32, S32);
bool FUN_0063932e(EEPlayer *player, U32 unitClass, RTSTile *tile);
// the tile under the mouse, or the closest one: whether the mouse is on the map
bool FUN_0066322b(const GE2DPoint &mouse, RTSTile *&tile, S32 &x, S32 &y, bool);
bool FUN_0066326e(const GE2DPoint &mouse, RTSTile *&tile, GE3DPoint &location, bool);
void FUN_00638b72(EEComplexUnit *to, EEComplexUnit *from, bool isOthers);   // the units that are in it
void FUN_00638bee(EEComplexUnit *to, EEComplexUnit *from);              // its garrison

// writes a line for debugging: empty, as the linker folds it with others
class GEOrientation;
void FUN_0056278e(const char *format, U32 id, GEOrientation orientation);

#endif
