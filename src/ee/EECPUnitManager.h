// EECPUnitManager: the units of a computer player by their class, and those it
// is to make. It has the buildings make them. docs/COMPUTERPLAYER.md calls it
// the unit manager; its own name isn't known: it has no virtual functions, and
// no message says it.
#ifndef EE_EECPUNITMANAGER_H
#define EE_EECPUNITMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEComplexUnit.h"
#include "EETechTree.h"
#include "EEUnit.h"

#include <deque>
#include <map>
#include <vector>

class EECPUMGatherUnitsScreenBase;
class EEComputerPlayer;
class EECPCivilizationManager;
class EETechTree;
class EEUnit;
class FSFile;

// Units it is to train.
struct QueuedUnits_0049014f {
    QueuedUnits_0049014f() {}
    QueuedUnits_0049014f(U32 unitClass, U32 count, S32 town, U16 continent)
    {
        mContinent = continent;
        mTown = town;
        mUnitClass = unitClass;
        mCount = count;
    }

    U32 mUnitClass;
    U32 mCount;
    S32 mTown;                          // 8    where they are to be: a town's number, 0 for any
    U16 mContinent;                     // c    or else a continent's; 0 for any
};

ASSERT_SIZE(QueuedUnits_0049014f, 0x10);

// (our name) the units nearest to a tile first
struct NearestUnitSorter {
    NearestUnitSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    NearestUnitSorter(S32 y, S32 x) { mFrom.SetXY(x, y); }
    bool operator()(EEUnit *a, EEUnit *b) const;    // ee:0048e894

    U2DPoint<S32> mFrom;
};

// (our name) the units that cost least first
struct CheapestClassSorter {
    CheapestClassSorter(EETechTree *techTree) : mTechTree(techTree) {}
    bool operator()(U32 a, U32 b) const;            // ee:00491e5a

    EETechTree *mTechTree;
};

// (our name) the buildings with the fewest units to train first
struct ShortestQueueSorter {
    ShortestQueueSorter(const QueuedUnits_0049014f &units) : mUnits(units) {}
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const { return a->FUN_0049290c() < b->FUN_0049290c(); }

    const QueuedUnits_0049014f &mUnits;
};

class EECPUnitManager {
public:
    EECPUnitManager(EECPCivilizationManager *civilization);
    ~EECPUnitManager();

    bool FUN_0048e9d8(U32 unitClass);               // whether some of a class are to be trained
    bool FUN_0048ea2e(U32 unitClass);               // whether one is being trained
    // doesn't train so many of a class after all: whether all of them
    bool FUN_0048eb80(U32 unitClass, U32 count, S32 town, U16 continent);
    bool FUN_0048eb1f(U32 unitClass);               // whether one of a class isn't finished
    S32 FUN_0048eddb();                             // how many citizens it wants, of the population limit
    void FUN_0048ee0d();
    void FUN_0048ee84(EEUnit *unit);
    EEComplexUnit *FUN_0048f09f();                  // one who can't reach what he's to build, or NULL
    // the citizen nearest to a tile, to a unit, for a building of a class
    EEComplexUnit *FUN_0048f463(const U2DPoint<float> &point, U32 unitClass);
    EEComplexUnit *FUN_0048f41c(const U2DPoint<S32> &tile, U32 unitClass);
    EEComplexUnit *FUN_0048f43f(EEUnit *unit, U32 unitClass);
    void FUN_0048f3a6(std::vector<EEComplexUnit *> &units);         // the citizens with nothing better to do
    void FUN_0048f725(std::vector<EEComplexUnit *> &units);         // all its citizens
    bool FUN_0048f7cb(EEComplexUnit *unit);         // whether one is alive, on the map and at most gathers
    U32 FUN_0048f819();                             // how many citizens and fishing boats it has
    S32 FUN_0048f84e(bool hasUnits, bool hasQueued);        // the places that what fights takes
    U32 FUN_0048f885(U32 unitClass)                 // how many of a class
    {
        std::map<U32, std::deque<EEComplexUnit *> *>::iterator at = mUnits.find(unitClass);
        return at != mUnits.end() ? (*at).second->size() : 0;
    }
    S32 FUN_0048f8d6(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_0048fa7d();                            // whether it is to train units of a later epoch
    void FUN_0048fb05(S32 count);                   // trains fishing boats, if it has none and none are to be
    void FUN_0048fb70(U32 unitClass, U32 count, S32 town, U16 continent);        // is to train some, or first builds where
#ifdef PORT
    bool HasRoomToTrain(U32 building);              // (our name)
#endif
    void FUN_0048fe8d();
    void FUN_0048feb9(S32 epoch);                   // forgets what is to be trained of the epochs before one
    S32 FUN_0048ffa8(U32 major, U32 minor);         // after loading everything
    S32 FUN_0048ffc1(U32 major, U32 minor, FSFile &file);           // saves it
    bool FUN_0049014f(const QueuedUnits_0049014f &units, S32 &trained);     // trains some now: whether it can
    void FUN_004905df(EEUnit *unit, bool);          // it has a unit more
    void FUN_00490866(EEUnit *unit);                // and one less
    void FUN_00490ad6(U32 time);                    // plays
    void FUN_0048f18f(EECPUMGatherUnitsScreenBase &gather);         // asks it for each
    std::deque<EEComplexUnit *> *FUN_0048f8af(U32 unitClass)        // those of a class, NULL without
    {
        std::map<U32, std::deque<EEComplexUnit *> *>::iterator at = mUnits.find(unitClass);
        return at != mUnits.end() ? (*at).second : NULL;
    }
    void FUN_0048fab5();                            // forgets them all

    std::map<U32, std::deque<EEComplexUnit *> *> mUnits;            // 0
    std::deque<QueuedUnits_0049014f> mToTrain[kEpochRoom];         // c    by the epoch of what trains them
    std::map<U32, U32> mCounts;         // 124  how many of a class are in them
    EECPCivilizationManager *mCivilization;     // 130
    EEComputerPlayer *mPlayer;          // 134
    S32 mToTrainCount;                  // 138  how many are in all of them
    S32 mTrainedCount;                  // 13c  how many the buildings are training
    bool mIsActive;                     // 140  it has chosen the task
    unsigned char mUnknown141[3];

    static const UString DAT_008cf6b0;            // the names of what it saves
};

ASSERT_SIZE(EECPUnitManager, 0x144);

#endif
