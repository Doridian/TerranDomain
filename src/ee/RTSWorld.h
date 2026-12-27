// RTSWorld: the engine's part of the world: the players and the map.
// "RTS Engine\RTS Engine\RTSWorld.cpp".
#ifndef EE_RTSWORLD_H
#define EE_RTSWORLD_H

#include "../common/Types.h"
#include "../common/StaticAssert.h"
#include "../lle/GE3DLine.h"
#include "../lle/GETransformation.h"
#include "RTSUnit.h"

#include <map>
#include <vector>

class ESChecksum;
class RTSMap;
class RTSPlayer;
class TSReadWriteLock;

class RTSWorld {
public:
    RTSWorld();
    virtual ~RTSWorld();
    virtual void FUN_0053b728(bool startsPlayers);              // counts the players that are in the game
    virtual void FUN_0053b7ab();                                // deletes the players and the map
    virtual void FUN_0053b7e9(ESChecksum &checksum);
    virtual void FUN_0053b90b();                                // clears the players, deletes the map
    virtual void FUN_005310b3(RTSUnit *unit) = 0;               // a unit comes to a tile: sorts it into the list
    virtual void FUN_0053b945(const GETransformation &camera);  // where it's looked from
    virtual void FUN_0053ba28(U32 count);                       // how many players there are
    virtual void FUN_0053ba3c(U32 limit);                       // how many units all may have
    virtual void Slot24(const GETransformation &camera) = 0;
    virtual void FUN_005313d6() = 0;
    virtual void FUN_00531d18() = 0;

    float GetGameSpeed() const { return mGameSpeed; }
    float GetUnknownc4() const { return mUnknownc4; }
    S32 FUN_0053b85e(RTSPlayer *player);                        // its number, or -1
    RTSUnit *FUN_0053b889(U32 id);                              // any player's unit, or NULL
    void FUN_0053b8ac();                                        // puts the waiting units into the list
    void FUN_0053b8e7(RTSUnit *unit, RTSUnit *after);           // lets one wait for that
    void FUN_0053ba03(U32 number, RTSPlayer *player);           // deletes who had the number

    std::vector<std::pair<RTSUnit *, RTSUnit *> > mUnknown4;  // 4 units to add, and after which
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
    U32 mUnknownd0;                                     // d0 800: units, of all players
    S32 mUnknownd4;                                     // d4 and of each that's in the game
};

ASSERT_SIZE(RTSWorld, 0xd8);

#endif
