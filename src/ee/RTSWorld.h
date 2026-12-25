// RTSWorld: the engine's part of the world: the players and the map. It isn't
// decompiled yet, but for its layout.
#ifndef EE_RTSWORLD_H
#define EE_RTSWORLD_H

#include "../common/Types.h"
#include "../common/StaticAssert.h"
#include "../lle/GE3DLine.h"
#include "../lle/GETransformation.h"
#include "RTSUnit.h"

#include <map>
#include <vector>

class RTSMap;
class RTSPlayer;
class TSReadWriteLock;

class RTSWorld {
public:
    RTSWorld();
    virtual ~RTSWorld();
    virtual void FUN_0053b728(S32);
    virtual void FUN_0053b7ab();
    virtual void FUN_0053b7e9(S32);
    virtual void FUN_0053b90b();
    virtual void FUN_005310b3(RTSUnit *unit) = 0;       // a unit comes to a tile: sorts it into the list
    virtual void FUN_0053b945(S32);
    virtual void FUN_0053ba28(S32);
    virtual void FUN_0053ba3c(S32);
    virtual void Slot24(S32) = 0;
    virtual void FUN_005313d6() = 0;
    virtual void FUN_00531d18() = 0;

    RTSUnit *FUN_0053b889(U32 id);                      // any player's unit, or NULL

    std::vector<std::pair<RTSUnit *, U32> > mUnknown4;  // 4
    RTSDummyUnit mUnits;                                // 14 the head of the list of units on the map
    GETransformation mUnknown1c;                        // 1c
    GE3DLine mUnknown5c;                                // 5c
    RTSPlayer *mPlayers[17];                            // 74 by their numbers
    TSReadWriteLock *mLock;                             // b8
    RTSMap *mMap;                                       // bc
    float mGameSpeed;                                   // c0 1
    float mUnknownc4;                                   // c4
    float mUnknownc8;                                   // c8
    U32 mPlayerCount;                                   // cc
    U32 mUnknownd0;                                     // d0 800
};

ASSERT_SIZE(RTSWorld, 0xd4);

#endif
