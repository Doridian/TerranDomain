// EECPBuildManager: what a computer player builds next and where: a queue of
// buildings for each epoch, the search for a place for each kind, and what
// happens when a builder dies or can't reach his site. "EECPBuildManager.cpp";
// described in docs/COMPUTERPLAYER.md.
#ifndef EE_EECPBUILDMANAGER_H
#define EE_EECPBUILDMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "EETechTree.h"
#include "EEUnit.h"

#include <deque>
#include <vector>

class EECPCivilizationManager;
class EEComplexUnit;
class EEComputerPlayer;
class FSFile;

// (our name) A building that is to be built: the class, and the tile: 0, 0 is wherever there's room.
typedef std::pair<U32, U2DPoint<S32> > QueuedBuilding;

class EECPBuildManager {
public:
    EECPBuildManager(EECPCivilizationManager *civilization);
    virtual ~EECPBuildManager();

    bool FUN_00465185(S32 x, S32 y);                // whether an antiaircraft gun of its reaches a tile
    // whether a settlement, a town centre or a capitol is nearer to a tile than a distance
    bool FUN_0046528a(S32 x, S32 y, PASSED distance);
    bool FUN_00465468(S32 x, S32 y, PASSED distance);                // the same of a gate
    // these two with the distance squared: of a guard tower, of a wall
    bool FUN_00465508(S32 x, S32 y, float distance);
    bool FUN_004655a4(S32 x, S32 y, float distance);
    bool FUN_00465640(U32 unitClass);               // whether one of a class is to be built
    void FUN_0046569c(EEComplexUnit *builder);      // a builder is gone: another one, or it's to be built again
    bool FUN_0046580a(QueuedBuilding building);     // starts one: whether it's done with it
    void FUN_00465a8e();                            // sends citizens to the buildings that nobody works on
    void FUN_00465c9f();                            // gives up those that their builders can't reach
    void FUN_00465e4f();                            // finds the coast: mCoast
#ifdef PORT
    // The Art of Conquest's (our names, src/aoc/EECPSpaceBuildings.cpp)
    void FindSpaceCoast();                          // mSpaceCoast: aoc:00467b87 for space
    bool FindPlaceAtSpace(U32 unitClass, S32 size, U2DPoint<S32> &place);   // for a space dock, a turret or a station
    void FindShoresOfPlanets(std::vector<U2DPoint<S32> > &tiles);           // where turrets can be
    bool IsOneNear(U32 unitClass, S32 x, S32 y, float distance);            // one of a class, the distance squared
    bool FindPlaceForBattery(EEComplexUnit *battery, U2DPoint<S32> &place); // near its towns
    bool FindPlaceForCarrier(EEComplexUnit *carrier, U2DPoint<S32> &place); // near its docks
#endif
    bool FUN_004660b9(S32 x, S32 y);                // whether armed units of others are around a tile
    // these find a place: for an airport
    bool FUN_00466235(U2DPoint<S32> &place);
    // for an antiaircraft gun: that reaches a unit, a square of tiles, what needs one most
    bool FUN_0046643b(EEUnit *unit, U2DPoint<S32> &place);
    bool FUN_0046646b(const U2DPoint<S32> &tile, S32 size, U2DPoint<S32> &place);
    bool FUN_004665a0(U2DPoint<S32> &place);
    bool FUN_004668cf(U32 unitClass, U2DPoint<S32> &place);         // for a settlement, or what has an effect around it
    bool FUN_00466abe(U2DPoint<S32> &place);                        // for a granary and its farms
    bool FUN_00466c20(U32 unitClass, U2DPoint<S32> &place);         // in its areas, one after the other
    bool FUN_00466c95(U32 unitClass, S32 size, U2DPoint<S32> &place);       // at the coast
    bool FUN_00466ed4(U32 unitClass, S32 size, U2DPoint<S32> &place);       // for a tower
    bool FUN_004679b2(U32 unitClass, S32 margin, U2DPoint<S32> &place);       // for a wonder
    bool FUN_00467b1e(U32 unitClass, U2DPoint<S32> &place);         // for any
    S32 FUN_00467d18(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_00467e9f(S32 x, S32 y, S32 size, float distance);      // whether an airport's runway needs a tile
    bool FUN_00467ff5();                            // whether it is to build one of a later epoch
    // builds one, after the others of its epoch or before them; not again if
    // it is to already, unless isAgain
    void FUN_0046802d(U32 unitClass, bool isAgain, bool isFirst);
    void FUN_00468189(U32 unitClass, S32 x, S32 y);                 // builds one there
    void FUN_00468218(EEComplexUnit *building);     // it isn't built after all
    void FUN_0046831b();                            // forgets the places: the map is another
    void FUN_00468386(S32 epoch);                   // forgets what can't be built any more in an epoch
    S32 FUN_00468438(U32 major, U32 minor);         // after loading everything
    S32 FUN_00468464(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_00468540(U32 time);                    // plays
    // whether a building can stand at a tile: it's free, on the continent, not
    // where an enemy shoots ... isApart: with a tile free on each side
#ifdef PORT
    // from: who can go over cliffs (the power Pathfinding) builds wherever one can walk from there, too
    bool FUN_004686e0(U16 continent, U32 unitClass, const U2DPoint<S32> &tile, S32 size, bool isApart, bool,
                      const U2DPoint<S32> *from = NULL);
#else
    bool FUN_004686e0(U16 continent, U32 unitClass, const U2DPoint<S32> &tile, S32 size, bool isApart, bool);
#endif

    bool GetIsDangerous(EEUnit *unit) { return FUN_004660b9(unit->GetTileX(), unit->GetTileY()); }  // these three (our names)
    const U2DPoint<S32> &GetStart() const { return mStart; }
    void GetStart(U2DPoint<S32> &start) const { start = mStart; }

    std::deque<QueuedBuilding> mToBuild[kEpochRoom];               // 4
    std::vector<U2DPoint<S32> > mCoast;             // 11c  the tiles by the sea it started at, nearest first
    U2DPoint<S32> mStart;                           // 12c  where the player started; kOffTheMap for nowhere yet
    EECPCivilizationManager *mCivilization;         // 134
    EEComputerPlayer *mPlayer;                      // 138
    U32 mNextArea;                                  // 13c  the area to build in next
    U32 mUnfinishedTime;                            // 140  when it looks for buildings that nobody works on
    U32 mBuildTime;                                 // 144  when it builds next
    bool mHasCoast;                                 // 148  mCoast is made
#ifdef PORT
    std::vector<U2DPoint<S32> > mSpaceCoast;        // the same of the space around its planet (our name)
#endif

    static const UString DAT_008cf620;            // the names of what it saves
};

ASSERT_SIZE(EECPBuildManager, 0x14c);

#endif
