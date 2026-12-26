// EEUIBuildWall and EEUIBuildGate (from RTTI): the player places a wall or a gate with the
// mouse. EEUIFMainGame has one of each, the scenario editor its own classes from them.
#ifndef EE_EEUIBUILDGATE_H
#define EE_EEUIBUILDGATE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "EEUnitClass.h"

class EEUIBuildWall {
public:
    // where it is (our names)
    enum {
        kAwaitsStart = 0,
        kAwaitsEnd = 1
    };

    EEUIBuildWall();
    virtual ~EEUIBuildWall() {}
    virtual void FUN_0063fb2d();                        // it's over: the main form has its usual state again
    virtual void FUN_0063fdcd(U32 player);              // starts
    virtual void FUN_0063fe19();                        // ends
    virtual void FUN_0063fe56(const GE2DPoint &mouse);  // in each round, with the mouse in the view
    virtual void FUN_0063fdb4();                        // orders the part from mStart to mEnd

    void SetTechnology(S32 technology) { mTechnology = technology; }        // (our name)

    U32 mState;                     // 4
    GE2DPoint mStart;               // 8  the middle of a tile
    GE2DPoint mEnd;                 // 10
    S32 mTechnology;                // 18 what makes it
    U32 mPlayer;                    // 1c who builds it
};

ASSERT_SIZE(EEUIBuildWall, 0x20);

class EEUIBuildGate {
public:
    EEUIBuildGate() : mTechnology(kNoTechnology) {}
    virtual ~EEUIBuildGate() {}
    virtual void FUN_0063fb2d();
    virtual void FUN_0063fb76(U32 player);
    virtual void FUN_0063fbbc();
    virtual void FUN_0063fbf4(const GE2DPoint &mouse);
    virtual void FUN_0063fb12(const GE2DPoint &point, S32 direction);   // orders it

    void FUN_0063fb40();                                // the walls are no longer marked, and the ghosts gone

    void SetClass(EEUnitClass *unitClass) { mClass = unitClass; }           // these three (our names)
    void SetTechnology(S32 technology) { mTechnology = technology; }
    void SetUnitSet(U32 unitSet) { mUnitSet = unitSet; }

    EEUnitClass *mClass;            // 4
    S32 mX;                         // 8  the tile where it was shown last
    S32 mY;                         // c
    S32 mTechnology;                // 10 what makes it
    U32 mUnitSet;                   // 14 of the walls that can become one
    S32 mDirection;                 // 18 EEUCGate.h's
    U32 mPlayer;                    // 1c
};

ASSERT_SIZE(EEUIBuildGate, 0x20);

#endif
