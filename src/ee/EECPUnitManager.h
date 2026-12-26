// EECPUnitManager: the units of a computer player by their class, and those it
// is to make. docs/COMPUTERPLAYER.md calls it the unit manager; its own name
// isn't known: it has no virtual functions, and no message says it. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECPUNITMANAGER_H
#define EE_EECPUNITMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEUnit.h"

#include <deque>
#include <map>
#include <vector>

class EECPUMGatherUnitsScreenBase;
class EEComplexUnit;
class EEComputerPlayer;
class EECPCivilizationManager;
class EEUnit;
class FSFile;

// Units it is to train.
struct QueuedUnits_0049014f {
    U32 mUnitClass;
    S32 mCount;
    S32 mUnknown8;
    U16 mArea;                          // c    where they are to be: a path area's id
};

ASSERT_SIZE(QueuedUnits_0049014f, 0x10);

// (our name) the units nearest to a tile first
struct NearestUnitSorter {
    NearestUnitSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    NearestUnitSorter(S32 y, S32 x) { mFrom.SetXY(x, y); }
    bool operator()(EEUnit *a, EEUnit *b) const;    // ee:0048e894

    U2DPoint<S32> mFrom;
};

class EECPUnitManager {
public:
    EECPUnitManager(EECPCivilizationManager *civilization);
    ~EECPUnitManager();

    bool FUN_0048e9d8(U32 unitClass);               // whether some of a class are to be trained
    bool FUN_0048ea2e(U32 unitClass);               // whether one is being trained
    bool FUN_0048eb1f(U32 unitClass);               // whether one of a class isn't finished
    S32 FUN_0048eddb();                             // how many citizens it wants, of the population limit
    void FUN_0048ee0d();
    void FUN_0048ee84(EEUnit *unit);
    EEComplexUnit *FUN_0048f09f();                  // one who can't reach what he's to build, or NULL
    // the citizen nearest to a tile, to a unit, for a building of a class
    EEComplexUnit *FUN_0048f41c(const U2DPoint<S32> &tile, U32 unitClass);
    EEComplexUnit *FUN_0048f43f(EEUnit *unit, U32 unitClass);
    void FUN_0048f3a6(std::vector<EEComplexUnit *> &units);         // the citizens with nothing better to do
    void FUN_0048f725(std::vector<EEComplexUnit *> &units);         // all its citizens
    bool FUN_0048f7cb(EEComplexUnit *unit);         // whether one is alive, on the map and at most gathers
    U32 FUN_0048f819();                             // how many citizens and fishing boats it has
    U32 FUN_0048f885(U32 unitClass)                 // how many of a class
    {
        std::map<U32, std::deque<EEComplexUnit *> *>::iterator at = mUnits.find(unitClass);
        return at != mUnits.end() ? (*at).second->size() : 0;
    }
    S32 FUN_0048f8d6(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_0048fa7d();                            // whether it is to train units of a later epoch
    void FUN_0048fb05(S32 count);                   // trains fishing boats, if it has none and none are to be
    void FUN_0048fb70(U32 unitClass, S32 count, S32, U16 area);     // trains some, or first builds where
    void FUN_0048fe8d();
    void FUN_0048feb9(S32 epoch);                   // forgets what is to be trained of the epochs before one
    S32 FUN_0048ffa8(U32 major, U32 minor);         // after loading everything
    S32 FUN_0048ffc1(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_0049014f(const QueuedUnits_0049014f &units, S32 &trained);     // trains some now: how many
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
    unsigned char mUnknownc[0x128];
    EEComputerPlayer *mPlayer;          // 134
    unsigned char mUnknown138[8];
    bool mIsActive;                     // 140  it has chosen the task
    unsigned char mUnknown141[3];
};

ASSERT_SIZE(EECPUnitManager, 0x144);

#endif
