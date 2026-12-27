// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../lle/U2DRectangle.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"

#include "../lle/U2DPoint.h"
#include "EEUnit.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

#include <algorithm>
#include <vector>

// Not windows.h's max and min: of two equal ones they take the first (our names).
#define LARGER(first, second) ((first) >= (second) ? (first) : (second))
#define SMALLER(first, second) ((first) <= (second) ? (first) : (second))
class GERectangle;

class URandom;
class EEComplexUnit;
class EEGhostUnit;
class EEGraphicObject;
class EESoundObject;
class GE3DPoint;
class GETransformation;
class EEPlayer;
class RTSPlayer;
class RTSTile;
class EEFOFindNewTargetScreenBase;
class EEUnit;
class EEUGAttackUnit;
class EEUnitGoal;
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
void FUN_0042f21c(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

// ee:00440311: the same for numbers. It has a name of its own because the hook
// finds the original's by the name alone, and the two have elements of different sizes.
template <class Iterator>
void FUN_00440311(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

// ee:004738af: the same for units, as above.
template <class Iterator>
void FUN_004738af(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

// ee:00486c58: and for S32
template <class Iterator>
void FUN_00486c58(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

U32 FUN_0055dd66(EEUnit *unit);                             // which statistic counts units of its kind, 0 for none
void FUN_0062f971(U32 flags, std::vector<U32> &bits);   // adds each flag that's set
bool EEUUGetIsUnitClassTargetable(EEUnitClass *unitClass);  // whether it is one that others go after when hit
void FUN_0062cd12(EEComplexUnit *unit, EEUGAttackUnit *goal, EEComplexUnit *target);     // goes after another target
bool FUN_0062d611(EEUnit *target, EEUnit *unit);
EEUnit *FUN_0062f2e5(EEUnit *unit, U32 player, EEUnitClass *unitClass);     // a new one like it
bool FUN_0062f363(S32 x, S32 y, S32 size);
bool FUN_00631501(float distance, float first, float second, float factor);    // whether two of those sizes are near
bool FUN_006315b7(float distance, EEComplexUnit *unit, EEUnit *resource);
bool FUN_006319bc(EEUnit *unit, EEUnitClass *unitClass);    // whether it may go after one of a class
bool FUN_00631a70(EEUnit *unit, EEPlayer *player);          // whether it is hidden from the player
bool FUN_00630e07(EEComplexUnit *unit, EEUnit *target);   // whether the unit can heal it
bool FUN_0062e8d7(EEUnit *unit, U32 unitClass, S32 x, S32 y, S32 width, S32 height, bool);  // whether it can be built there
void FUN_00630b90(S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles);     // the tiles around those
// the tiles at its corners, but not those behind walls that meet there unless isPastWalls
void FUN_00631236(bool isPastWalls, S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles);
void FUN_00635288(const GE3DPoint &middle, float radius, std::vector<U2DPoint<S32> > &tiles);   // the tiles around it
// a sound as loud as it is where the unit is
void FUN_0062d22b(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
bool FUN_00605d3c(EEComplexUnit *unit, EEUnit *target);     // whether it's over the target
void FUN_0062a476(EEUnit *unit, GE3DPoint &location);    // in the water, as deep as its class may be
void FUN_006291a0(EEUnit *unit, std::vector<GE3DPoint> *path, bool);    // smooths a ship's path
S32 FUN_0063323f(S32 first, S32 last, URandom &random);     // any number from first to last
void FUN_00633338(S32 x, S32 y, S32 distance, std::vector<U2DPoint<S32> > &tiles);              // those that far away
EEComplexUnit *FUN_00638670(EEUnit *unit, U32 player, bool);        // makes a unit another player's: the new one
void FUN_006368f4(EEUnit *building);                                        // onto the tiles it takes
void FUN_00636b26(EEUnit *building);
void FUN_006377b0(EEUnit *building);                                        // and off them
void FUN_0063797d(EEUnit *building);                        // off its tiles
float FUN_0062a199(EEUnit *unit, const GE3DPoint &location);    // the highest ground around it
// which pieces of a wall go on the tiles of a row
void FUN_00636cdc(std::vector<U2DPoint<S32> > &tiles, std::vector<S32> &pieces, EEMap *map);
// how one is shown: its animation, and the location is turned
S32 FUN_0063842b(GETransformation &location, S32 piece, S32 steepness);
void FUN_00638628(EEComplexUnit *wall, S32 piece, S32 steepness);   // makes a wall that piece
float FUN_0062d563(const U2DPoint<S32> &from, const U2DPoint<S32> &to);     // the way from one tile to another, as a yaw
// what holds some units: which 1 those that can't enter tiles of type 1, 2 those that can, else all; the first one always
void FUN_0062c8a6(std::vector<EEComplexUnit *> &units, GERectangle &bounds, S32 which);
// one of a vector (our name)
template <class T>
inline T &At(std::vector<T> &all, U32 index)
{
    return all[index];
}

// what std::unique does by itself (our name)
template <class T>
struct EqualTo {
    bool operator()(const T &left, const T &right) const { return left == right; }
};

// sorts it and leaves the second of the same out
template <class T, class Less, class Equal>
typename std::vector<T>::iterator FUN_006038ce(std::vector<T> &all, Less less, Equal equal)
{
    std::sort(all.begin(), all.end(), less);

    typename std::vector<T>::iterator end;
    end = std::unique(all.begin(), all.end(), equal);
    return end;
}

template <class T, class Less, class Equal>
void FUN_00603883(std::vector<T> &all, Less less, Equal equal)
{
    typename std::vector<T>::iterator end = FUN_006038ce(all, less, equal);
    all.erase(end, all.end());
}

bool FUN_0051f96f(EEUnit *unit);                            // and whether the player here does
// the square of how far a tile is from a unit, and the tile of the unit that is nearest
float FUN_00630fa2(EEUnit *unit, const GE3DPoint &place, S32 *nearestX, S32 *nearestY);
bool FUN_006310f1(S32 x, S32 y, S32 otherX, S32 otherY);    // whether there's a wall on both tiles
float FUN_0062d5a4(EEUnit *from, EEUnit *to);               // which way from one's tile to the other's
S32 FUN_00635ac6(S32 *size);                                // how many farms go around a granary, and its size
float FUN_006310b7(EEUnit *unit, S32 x, S32 y, S32 *nearestX, S32 *nearestY);
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it
bool FUN_00631ab5(EEUnit *unit, EEPlayer *player);          // whether he has explored one of its tiles
bool FUN_006631f5(EEComplexUnit *&unit);                    // the first that the player here has selected: false without one
EEComplexUnit *FUN_006311a8(EEUnit *unit, EEComplexUnit *part);     // the nearest to the unit of the parts of a gate
void FUN_0062c963(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // where to fire at it from, if it moves
void FUN_0062cf6a(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // the same if it doesn't
bool FUN_0062d696(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile);
// whether a unit gets to a target or near enough, and from where; it's 0, 0
// where that isn't asked
bool FUN_0062a522(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &from, bool isInReachEnough, S32 limit);
bool FUN_00630a21(S32 kind, EEComplexUnit *unit, U2DRectangle<S32> &area);     // where a unit's effect of a kind reaches
bool FUN_0062f730(EEComplexUnit *unit);                     // whether there's an enemy near that it sees
void FUN_00629ce5(EEComplexUnit *farm, EEComplexUnit *unit);   // sends the unit to gather there, or to build it
// the tiles around another unit, for FUN_0062c697
void FUN_0062c315(EEComplexUnit *unit, EEUnit *other, S32 distance, bool isPastWalls, bool asClass, std::vector<U2DPoint<S32> > &tiles);
// the same around so many tiles from x, y; other may be NULL. The nearest to
// the unit come first, but x, y itself before all unless the other is large.
void FUN_0062c344(EEComplexUnit *unit, EEUnit *other, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, bool asClass,
                  std::vector<U2DPoint<S32> > &tiles);
// the tiles so far around some, the nearest to a place first
void FUN_00635aed(std::vector<U2DPoint<S32> > &tiles);
void FUN_00635b6e(S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, std::vector<U2DPoint<S32> > &tiles);  // the tiles so far around a square
void FUN_0062c443(const GE3DPoint &from, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, std::vector<U2DPoint<S32> > &tiles);
void FUN_00632a8b(EEComplexUnit *unit, EEComplexUnit *wall, std::vector<U2DPoint<S32> > &tiles);    // drops those behind a wall
S32 FUN_00631d51(std::vector<U2DPoint<S32> > &tiles, RTSPlayer *player, EEUnitClass *unitClass, std::vector<U2DPoint<S32> > &walls);
bool FUN_0063234d(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // a place beside one that moves
bool FUN_00632cf4(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // where an aircraft goes at it from
S32 FUN_0063603b(const GE3DPoint &location, float radius, std::vector<EEComplexUnit *> &units);    // those around it
// the first of the tiles where the unit can stand to be at the other, and not
// with the way to it blocked
bool FUN_0062c697(std::vector<U2DPoint<S32> > &tiles, EEComplexUnit *unit, EEUnit *other, bool isBlockedOk,
                  GE3DPoint &location);
// whether something is in the way between two tiles: a unit, or NULL, and the tile where
bool FUN_00637d65(S32 fromX, S32 fromY, S32 toX, S32 toY, EEUnit **between, S32 *x, S32 *y);
// whether the unit can stand on a tile to be at the size tiles from x, y, and where on it
bool FUN_0062bfca(EEComplexUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 toX, S32 toY, bool,
                  GE3DPoint *location);
// where on a tile to try: from the first point so far on each time, so often
void FUN_0062a886(float diameter, S32 size, S32 x, S32 y, bool, float &firstX, float &firstY, float &stepX, float &stepY, S32 &count);
// a place next to a transport's landing for it to stand, and which way
bool FUN_0062d91e(const GE3DPoint &from, EEUnitClass *unitClass, EEUnit *at, bool, GETransformation &location);
void FUN_0062f0e8(EEPlayer *player, EEUnitClass *from, S32 technology);   // who makes a class queues another technology
EEUnit *FUN_0062f192(EEComplexUnit *unit, U32 player, EEUnitClass *unitClass); // makes it another class's
void FUN_0062f4d3(EEComplexUnit *unit, EEComplexUnit *storage);    // brings what it carries
bool FUN_0062fb49(EEComplexUnit *granary, std::vector<EEComplexUnit *> &granaries);  // those beside it, with it
EEComplexUnit *FUN_0062fc5f(EEComplexUnit *granary, bool, S32 *distance);    // a farm of its, or NULL
void FUN_00630b90(S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles);     // the tiles around a rectangle
void FUN_00630c3b(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // the tiles on its sides
void FUN_00631425(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // those at its corners
bool FUN_00631634(EEComplexUnit *unit, EEUnit *resource);   // whether it's near enough to gather
bool FUN_00631777(const GE3DPoint &location, EEComplexUnit *unit, EEUnit *resource);    // the same from elsewhere
bool FUN_0063286b(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // whether it can go there, and where to
bool FUN_00632a11(EEComplexUnit *unit, EEComplexUnit *target, GE3DPoint &location);
bool FUN_00629759(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // whether something is in the way of a building there, and what
bool FUN_006297c1(EEPlayer *player, U32 unitClass, RTSTile *tile, bool, std::vector<EEUnit *> &units);    // the same for good
unsigned char FUN_0062e5d2(EEUnit *unit, EEPlayer *player, U32 unitClass, bool);    // 2: it's in the way of it
bool FUN_0062e940(EEPlayer *player, U32 unitClass, S32 x, S32 y, S32 width, S32 height, bool); // whether there's room for a building
EEUnit *FUN_0063634a(const U2DPoint<S32> &tile, U32 unitClass);     // one of a class that stands on a tile, or NULL
bool FUN_00638d2a(EEPlayer *player, U32 unitClass, S32 x, S32 y, bool isAnywhere, bool isForGood);   // whether it can be built there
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
S32 FUN_00635861(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEComplexUnit *> &units);   // those on some tiles
// the same of a sector of a circle, as its count + 1 lines meet them
S32 FUN_00636125(const GE3DPoint &center, float radius, float from, float to, S32 count,
                 std::vector<EEComplexUnit *> &units);
void FUN_00635463(const GE3DPoint &center, float radius, float from, float to, S32 count,
                  std::vector<U2DPoint<S32> > &tiles);      // its tiles
S32 FUN_0063617e(const GERectangle &area, std::vector<EEComplexUnit *> &units);          // the same of an area
S32 FUN_00635f39(const GE3DPoint &center, float radius, std::vector<EEComplexUnit *> &units);      // in place of those it has
bool FUN_0062a829(EEUnit *, EEComplexUnit *unit);               // whether it's one that can walk away
float FUN_006309d0(EEComplexUnit *unit, EEComplexUnit *other);            // the distance between them, squared
float FUN_00632d7b(EEComplexUnit *unit, EEComplexUnit *other);            // how far a unit reaches in the direction of another
S32 FUN_00636262(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units);    // the complex units there
S32 FUN_0063665f(const std::vector<U2DPoint<S32> > &tiles, U32 set, std::vector<EEUnit *> &units);     // of a set, there
S32 FUN_006363cd(U32 set, U32 player, std::vector<EEUnit *> &units);      // adds a player's units that are in a set, how many
void FUN_00633338(S32 x, S32 y, S32 distance, std::vector<U2DPoint<S32> > &tiles);   // the tiles in a square around one
// the tiles on the line from one to another, both included
void FUN_0063580c(const U2DPoint<S32> &from, const U2DPoint<S32> &to, std::vector<U2DPoint<S32> > &tiles);
void FUN_006357bf(const GE2DPoint &from, const GE2DPoint &to, std::vector<U2DPoint<S32> > &tiles);
void FUN_0062f9e9(std::vector<U2DPoint<S32> > &tiles);      // without its corners' fillings
void FUN_00637a43(std::vector<U2DPoint<S32> > &tiles);      // each once, if they follow each other
void FUN_0062e73b(std::vector<EEComplexUnit *> &walls, std::vector<U2DPoint<S32> > &tiles, EEPlayer *player, EEMap *map);
EEUnit *FUN_006364f6(const U2DPoint<S32> &tile, RTSPlayer *player, U32 unitClass);  // a wall's part on it, or NULL
void FUN_00635753(const U2DPoint<S32> &from, const U2DPoint<S32> &over, RTSPlayer *player, U32 unitClass,
                  std::vector<U2DPoint<S32> > &walls);      // the row's further parts, the last first
S32 FUN_00636582(std::vector<U2DPoint<S32> > &tiles, RTSPlayer *player, U32 unitClass, std::vector<EEUnit *> &units);
S32 FUN_00636417(S32 x, S32 y, std::vector<EEUnit *> &units);           // what stands on a tile, how many
void FUN_00636734(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);    // where one can stand around it
S32 FUN_00636c96(EEUnit *resource);                         // the index of EEUnitClassUpgrade::mTimes, or -1
// whether something is in the way to it: a unit, or NULL with the tile where the ground is
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, EEUnit **between, S32 *x, S32 *y);

// ee:0062d460, the same: the angle between north and the way from the second
// place to the first, 0 to pi
float FUN_0062d460(const GE3DPoint &to, const GE3DPoint &from);
// ee:0062d528, in another file: the way from one place to another, as a yaw
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);

S32 FUN_0062f451(S32 x, S32 y, S32 otherX, S32 otherY);     // the direction from one tile to another, 0 to 7
void FUN_00632f42(const U2DPoint<S32> &tile, U2DPoint<S32> &other, S32 direction, S32 distance);     // the tile that far in a direction
// the direction that many further round the circle 0, 4, 5, 6, 7, 3, 2, 1, or back
S32 FUN_00637ab9(S32 direction, S32 count, bool isForward);
S32 FUN_0045049e(EEUnit *unit, EEUnit *other);              // and from one unit to another
// those around a rectangle with those at its corners, as above
void FUN_00630c57(bool isPastWalls, S32 x, S32 y, S32 width, S32 height, std::vector<U2DPoint<S32> > &tiles,
                  bool isAdding);
void FUN_00630de5(bool isPastWalls, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles, bool isAdding);    // of a square
bool FUN_00630466(EEComplexUnit *unit, GE2DPoint &location);                // where to flee from what attacks it
void FUN_00632f73(const GE2DPoint &from, GE2DPoint &to, S32 direction, S32 distance);
S32 FUN_00632ffc(S32 direction, S32 spread);                                // one of those that go away from it
void FUN_00633413(EEComplexUnit *unit, EEUnit *&target, GE3DPoint &location, EEUnit *other);    // what it aims at
void FUN_006335d6(EEComplexUnit *unit, const GE3DPoint &target, GE3DPoint &location);   // nine tenths of its range from it
void FUN_0063366b(EEComplexUnit *unit, GE3DPoint &location);                // the same for a calamity
void FUN_0063854f(const GETransformation &location, EEComplexUnit *unit, S32 &x, S32 &y);   // puts it there
void FUN_0053c193(const GE3DPoint &location, GE3DPoint &screen, float &ahead);     // where on the view it is, -1 to 1
void FUN_0062ecd1(float volume, const GE3DPoint &location, float *result, float *pan, float *pitch, float);    // a sound as it's heard
EEComplexUnit *FUN_0062fe01(EEUnit *unit);                                  // the nearest that attacks it
bool FUN_0062e1cf(const GE3DPoint &from, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 distance, bool, bool,
                  bool, GETransformation &location, EEUnit *other);
bool FUN_0062d91e(const GE3DPoint &from, EEUnitClass *unitClass, EEUnit *building, bool, GETransformation &location);   // where a ship comes out
void FUN_0063379d(S32 x, S32 y, S32 toX, S32 toY, std::vector<U2DPoint<S32> > &tiles, bool, bool);  // the tiles between two

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target);    // whether it can convert or heal it

EEGraphicObject *FUN_0062c5c3(EEPlayer *player, EEUnitClass *unitClass);    // what's shown until its own is loaded
bool FUN_00637c09(S32 x, S32 y, float height, EEUnit **other, bool isRough);    // whether a wall on a tile is higher; isRough: any wall
void FUN_0063305a(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles, float);     // the tiles it takes
// another target near a tile for a unit whose old one won't do: the first that
// passes the screen; false without one
bool FUN_00630013(UNCHANGED EEFOFindNewTargetScreenBase &screen, EEUnitGoal *goal, EEComplexUnit *unit,
                  const U2DPoint<S32> &tile, S32 distance, bool withWalls, bool evenIfMoved);
bool FUN_0062c7c8(const U2DPoint<S32> &tile, EEComplexUnit *unit);  // whether the unit can stand there
// ee:0062d528, in another file: the way from one place to another, as a yaw
// a free place for a unit at the sides of a square: whether there is one
bool FUN_0062e201(const GE3DPoint &from, EEUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 distance,
                  bool, bool, bool isNearest, bool overWater, GETransformation &location, EEUnit *other);
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);
void FUN_00631425(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles);    // those at its corners
// the tile so many tiles away: 0 to 7 are south-west, west, north-west, north, south, south-east, east, north-east
void FUN_00632e7c(S32 x, S32 y, S32 *otherX, S32 *otherY, S32 direction, S32 distance);
void FUN_00635629(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles);
float FUN_00637b76(float yaw, float least, float most);     // turned by a random part of a turn, in percent
void FUN_005f8554(float x, float y, float radius, EEPlayer *player);    // the player sees a circle
void FUN_005f896f(float x, float y, float radius, EEPlayer *player);    // and doesn't any more
void FUN_005f8cc4(float x, float y, float newX, float newY, float radius, EEPlayer *player);    // sees another one
bool FUN_0062c665(S32 technology, S32 other);               // whether they are the same: two of them are
bool FUN_0062cbb3(EEComplexUnit *unit, EEUnitClassUpgrade *upgrade, const GE3DPoint &from, const GE3DPoint &to,
                  float &angle);                            // whether a projectile of it flies so far
void FUN_0062a4b8(EEComplexUnit *unit, GE3DPoint &location);   // as deep as it goes there
bool FUN_00630a9e(EEComplexUnit *unit, GE3DPoint &location);
EEComplexUnit *FUN_00630e9c(EEUnit *resource);              // one who waits for a resource, or NULL
bool FUN_00631444(EEComplexUnit *unit, EEUnit *target);     // whether it's in range: of one that shoots,
bool FUN_0063189c(EEComplexUnit *unit, EEUnit *target);     // of one whose projectile flies in an arc,
bool FUN_00631935(EEComplexUnit *unit, EEUnit *target, float distance);     // and of a mField_3b0
// the square of how far a target is, from the unit or from another place
float FUN_00633541(EEComplexUnit *unit, EEUnit *target, float x = DAT_0082c730, float y = DAT_0082c730);
void FUN_0063854f(const GETransformation &location, EEComplexUnit *unit, S32 &x, S32 &y);   // puts it there
EEUnit *FUN_0062e99d(EEComplexUnit *unit, const U2DRectangle<S32> &area, S32 x, S32 y, float factor);     // the same in an area
void FUN_0063133a(EEComplexUnit *unit, std::vector<EEComplexUnit *> &units);    // the enemies it sees
EEUnit *FUN_0062ebd2(EEComplexUnit *unit);                  // the target for it near its tile, or another tile
EEUnit *FUN_0062ebee(EEComplexUnit *unit, S32 x, S32 y, float factor);  // factor: of its line of sight
// which animation of its graphic a gate's part is, and turns it
S32 FUN_006029ef(GETransformation &location, S32 direction, S32 part);
void FUN_00602b38(const U2DPoint<S32> &middle, S32 direction, std::vector<U2DPoint<S32> > &tiles);    // a gate's
void FUN_006383e9(EEGhostUnit *ghost, S32 piece, S32 steepness);        // the piece of a wall
void FUN_00636c0e(const U2DPoint<S32> &granary, S32 index, U2DPoint<S32> &place);   // of a farm around it
// whether a class's unit can be built on a tile, and a volcano
bool FUN_00638d4f(EEPlayer *player, U32 unitClass, const GE3DPoint &location, S32 x, S32 y, bool isAnywhere, bool isForGood);
bool FUN_0063932e(EEPlayer *player, U32 unitClass, RTSTile *tile);
// the tile under the mouse, or the closest one: whether the mouse is on the map
bool FUN_0066322b(const GE2DPoint &mouse, RTSTile *&tile, S32 &x, S32 &y, bool);
void FUN_00663100(const GE2DPoint &mouse, EEUnit *unit);    // shows where an order goes: a place or a unit
U32 FUN_006332f2(EEPlayer *player);                         // whom the player has selected, or -1
void FUN_006632e9();                                        // a picture of the screen, into a file
void FUN_00663138(const GE3DPoint &place, EEUnit *unit);    // the same with a place in the world
bool FUN_0066326e(const GE2DPoint &mouse, RTSTile *&tile, GE3DPoint &location, bool);
void FUN_00638b72(EEComplexUnit *to, EEComplexUnit *from, bool isOthers);   // the units that are in it
void FUN_00638bee(EEComplexUnit *to, EEComplexUnit *from);              // its garrison

// writes a line for debugging: empty, as the linker folds it with others
class GEOrientation;
void FUN_0056278e(const char *format, U32 id, GEOrientation orientation);

#endif
