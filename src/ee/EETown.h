// EETown: a town of a player: the tiles its buildings stand on, and the
// patrol's route around them.
#ifndef EE_EETOWN_H
#define EE_EETOWN_H

#include "EEAIArea.h"

class EEPlayer;
class EEPPatrolGroup;
class EEUnit;

class EETown : public EEAIArea {
public:
    EETown(EEPlayer *player, S32 number);
    virtual ~EETown();
    virtual U2DPoint<S32> FUN_004115b4();

    static bool FUN_004a6e54(EEUnit *unit);                     // whether a unit is one that makes towns
    bool FUN_004a6817(EEUnit *unit);                            // adds one
    bool FUN_004a69e3(const U2DPoint<S32> &tile);               // adds its tile
    void FUN_004a6ace(EETown *other);                           // takes over another's
    void FUN_004a6b7f();                                        // empties it
    bool FUN_004a6bca();                                        // looks for water near it: mIsNearWater
    void FUN_004a6cb4();                                        // finds the route by a flag on its tiles
    bool FUN_004a6eef(EEUnit *unit);                            // one leaves it: whether its tile was in it
    void FUN_004a7054();                                        // makes its route
    bool FUN_004a7111(const U2DPoint<S32> &tile);               // takes a tile away
    bool FUN_004a7295(EEUnit *unit);                            // whether one is near enough to belong to it

    EEPPatrolGroup *GetPatrolGroup() const { return mPatrolGroup; }     // (our name)

    U16 GetArea() const { return mArea; }                       // (our name)
    S32 GetNumber() const { return mNumber; }                   // (our name)

    EEPlayer *mPlayer;                                          // 68
    EEPPatrolGroup *mPatrolGroup;                               // 6c  the route that its units go
    U16 mArea;                                                  // 70  of the path finding
    S32 mNumber;                                                // 74
    // how many buildings it has, and of which kind. These count up only: docs/BUGS.md
    U32 mUnknown78;                                             // 78  the sum of their mField_370
    S32 mUnknown7c;                                             // 7c  those with mIsInSet9
    S32 mUnknown80;                                             // 80  the others, but those of 84
    S32 mUnknown84;                                             // 84  those that are wonders
    S32 mUnknown88;                                             // 88  docks and naval yards
    S32 mUnknown8c;                                             // 8c  airports
    S32 mUnknown90;                                             // 90  all
    S32 mReach;                                                 // 94  how far from it one still belongs to it, squared
    bool mIsNearWater;                                          // 98  (our name)
#ifdef PORT
    bool mIsNearSpace;                                          // the same for The Art of Conquest's space
#endif
};

ASSERT_SIZE(EETown, 0x9c);

// (our name) whether a town is worth more than another; anything is more than none
struct TownWorthMore {
    bool operator()(EETown *a, EETown *b) const { return b == NULL || (a != NULL && a->mUnknown78 > b->mUnknown78); }
};

#endif
