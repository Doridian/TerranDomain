// EECPWallManager: a computer player's walls and gates. From its second epoch on
// it walls off the ways between each of its town centres and capitols and each enemy's
// first town, one at a time: a line across the way, from one obstacle to the next, and
// a gate in it. The name is its RTTI's; docs/COMPUTERPLAYER.md.
#ifndef EE_EECPWALLMANAGER_H
#define EE_EECPWALLMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <map>
#include <vector>

class EEAutoPathRequest;
class EECPCivilizationManager;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;
class FSFile;
struct EEReplacedUnit;

// (our names)
typedef std::pair<EEComplexUnit *, EEPlayer *> WallTown;                // a town, and an enemy to wall it off from

struct WallLine {                                                       // where a wall begins and ends
    WallLine(const U2DPoint<S32> &from, const U2DPoint<S32> &to) : mFrom(from), mTo(to) {}

    U2DPoint<S32> mFrom;
    U2DPoint<S32> mTo;
};

class EECPWallManager {
public:
    EECPWallManager(EECPCivilizationManager *civilization);
    virtual ~EECPWallManager();

    bool FUN_004978ee(const std::vector<U2DPoint<S32> > &tiles);        // whether it has a wall next to them
    void FUN_00497b0a(EEComplexUnit *town);         // puts a town at the end of those to wall off, for each enemy
    // builds a wall between two tiles
    void FUN_00497c3f(const U2DPoint<S32> &from, const U2DPoint<S32> &to, U32 unitClass, bool isAwaited);
    // whether a line keeps away from its resource areas (isNearAreas: doesn't matter) and crosses mWay (isAnywhere: the same)
    bool FUN_00497dc7(const U2DPoint<S32> &from, const U2DPoint<S32> &to, bool isNearAreas, bool isAnywhere);
    void FUN_00497f51();                            // forgets everything
    void FUN_00497fd2();                            // forgets the wall that it plans
    void FUN_00498017(EEComplexUnit *building);     // it's finished
    void FUN_004982ac();                            // begins to plan the next: searches for the enemy's way
    EEUnit *FUN_004983f5(EEPlayer *player);         // a capitol of his, or his first unit
    // where a gate can go in a wall, and how it stands; the first that can
    bool FUN_00498431(std::vector<U2DPoint<S32> > &tiles, S32 &direction, U32 &index);
    bool FUN_004985c9();                            // looks for a line for the wall across mRequest's way
    bool FUN_0049916a();                            // whether the search for the way is over
    S32 FUN_00499178(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_004992da();                            // whether the way gets to the town, and through no gate
    // takes the first line it can pay for
    bool FUN_004993da(std::vector<WallLine> &lines, U2DPoint<S32> &from, U2DPoint<S32> &to);
    // the same, of those that aren't as good: near its gates, then near its start
    bool FUN_00499577(std::vector<WallLine> &lines, U2DPoint<S32> &from, U2DPoint<S32> &to);
    void FUN_004997ee(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_004998a2() { FUN_00497f51(); }
    S32 FUN_004998a7(U32 major, U32 minor);         // after loading everything
    S32 FUN_00499a82(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_00499c34(EEUnit *unit);                // it has a building or a wall more
    void FUN_00499c79(EEUnit *unit, bool isReplaced);               // and one less
    void FUN_00499e20(U32 time);                    // plays

    std::vector<WallTown> mTowns;                   // 4    to be walled off; the last comes first
    std::vector<EEComplexUnit *> mParts;            // 14   the parts of its newest wall that aren't finished
    std::vector<WallLine> mLines;                   // 24   lines for the wall that it plans, if there's no better one
    std::vector<U2DPoint<S32> > mWay;               // 34   the enemy's way, tile by tile
    U2DPoint<S32> mGate;                            // 44   where the last wall has its gate, or was to have it
    EECPCivilizationManager *mCivilization;         // 4c
    EEComputerPlayer *mPlayer;                      // 50
    EEAutoPathRequest *mRequest;                    // 54   the search for the enemy's way
    EEComplexUnit *mTown;                           // 58   what it plans a wall for
    EEUnit *mEnemysTown;                            // 5c   and where the enemy comes from
    U2DPoint<S32> mFrom;                            // 60   the newest wall, while it's built
    U2DPoint<S32> mTo;                              // 68
    float mUnknown70;                               // 70   these two are saved and never used
    float mUnknown74;                               // 74
    U32 mNextTime;                                  // 78   when it plans the next
    U32 mUnknown7c;                                 // 7c   saved, never used
    U32 mAttempt;                                   // 80   which of gWallAttempts
    bool mIsAwaited;                                // 84   the parts of a wall that appear now are its newest wall's
    bool mIsPlanning;                               // 85

    static const UString DAT_008cf6c8;            // the names of what it saves
};

ASSERT_SIZE(EECPWallManager, 0x88);

#endif
