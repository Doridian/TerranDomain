// EETown: a town of a player: the tiles its buildings stand on. It isn't
// decompiled yet: this is only what units and players need of it.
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
    virtual void FUN_004115b4();

    bool FUN_0040dd2e(const U2DPoint<S32> &tile);               // whether a tile is in it
    static bool FUN_004a6e54(EEUnit *unit);                     // whether a unit is one that makes towns
    bool FUN_004a6817(EEUnit *unit);                            // adds one
    void FUN_004a6ace(EETown *other);                           // takes over another's
    void FUN_004a6bca();
    void FUN_004a6eef(EEUnit *unit);                            // one leaves it
    void FUN_004a7054();                                        // makes its route
    bool FUN_004a7295(EEUnit *unit);                            // whether one is near enough to belong to it

    EEPPatrolGroup *GetPatrolGroup() const { return mPatrolGroup; }     // (our name)

    EEPlayer *mPlayer;                                          // 68
    EEPPatrolGroup *mPatrolGroup;                               // 6c  the route that its units go
    short mArea;                                                // 70  of the path finding
    S32 mNumber;                                                // 74
    unsigned char mUnknown78[0x24];
};

ASSERT_SIZE(EETown, 0x9c);

#endif
