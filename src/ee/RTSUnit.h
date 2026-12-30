// RTSUnit: the engine's part of a unit. It is in two lists: its player's, and
// the one of the tile it stands on. "RTS Engine\Units\RTSUnit.cpp".
#ifndef EE_RTSUNIT_H
#define EE_RTSUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/UString.h"

#ifdef PORT
#include <typeinfo>
#endif

class FSFile;
class RTSMap;
class RTSPlayer;
class RTSTile;
class RTSUnit;
class UWideString;

const S32 kOffTheMap = -10000;          // a unit's tile when it's on none

// The head of a list of T, its class being the list's.
template <class T>
class RTSDummyHeader {
public:
    RTSDummyHeader() { mFirst = NULL; }
    virtual ~RTSDummyHeader() {}

    T *mFirst;
};

class RTSDummyUnit : public RTSDummyHeader<RTSUnit> {
};

ASSERT_SIZE(RTSDummyUnit, 0x8);

// A unit's place in the list of units on the map.
struct RTSUnitLink {
    RTSUnitLink() { mNext = NULL; mPrevious = NULL; }

    RTSUnit *mNext;
    RTSUnit *mPrevious;                 // the first one's is an RTSDummyUnit
};

class RTSUnit : public UReferenceCounter {
public:
    RTSUnit();
    virtual ~RTSUnit();
    virtual void FUN_00628b8e();                                    // takes it out of its lists
    virtual void FUN_006163f3(RTSUnit *other);                      // makes it like another
    void FUN_006048ab(RTSUnit *other);                              // its own way of that: empty
    virtual void FUN_005f3467() = 0;
    virtual void FUN_00628bf7(UWideString &text);                   // adds what it is, for a log
    virtual void FUN_00628c45(UWideString &text);                   // the same for a person
    virtual U32 FUN_00628c93();                                     // its share of a checksum
    virtual S32 FUN_00628d9e(U32 major, U32 minor, FSFile &file);   // loads it
    virtual void FUN_00628f9a();                                    // clears it
    virtual void FUN_005f34b5() = 0;
    virtual S32 FUN_00628e89(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_00628e8e(U32 major, U32 minor, FSFile &file);   // saves it
    virtual void FUN_00628bc6();                                    // before it's deleted or reused
    virtual void FUN_00628d98();

    U32 GetUnitID() const { return mUnitID; }
    RTSTile *GetTile() const { return mTile; }
    S32 GetTileX() const { return mTileX; }
    S32 GetTileY() const { return mTileY; }
    void SetTile(S32 x, S32 y) { mTileX = x; mTileY = y; }          // without telling the map (our name)

    // lets go of it: with the last reference it deletes itself in its own way
    void FUN_004fcad3()
    {
        if (GetReferenceCount() > 1)
            Dereference();
        else
            FUN_00628d98();
    }
    void FUN_00628ca3(S32 isOnTile);                                // starts its life
    void FUN_00628cdd();
    void FUN_00628d0a(RTSUnit *previous);                           // into a player's list
    void FUN_00628d34(RTSUnit *previous);                           // into the map's
    void FUN_00628e06();                                            // out of the player's
    void FUN_00628e29();                                            // out of the map's
    void FUN_00628f47(RTSMap *map);                                 // finds its tile

    static const UString sUnitIDStringID;
    static const UString sTileXStringID;
    static const UString sTileYStringID;
    static const UString sSpecificDataStringID;

    U2DPoint<S32> GetTilePoint() const { return U2DPoint<S32>(mTileX, mTileY); }

    RTSUnitLink *mLink;                 // NULL for a simple unit, which is in no such list
    RTSUnit *mNext;                     // in the player's list
    RTSUnit *mPrevious;
    RTSTile *mTile;
    RTSPlayer *mPlayer;
    S32 mTileX;
    S32 mTileY;
    U32 mUnitID;                        // the player's number in the top byte
    bool mIsQueuedForDeletion;
    bool mUnknown29;
    bool mUnknown2a;                    // not in use: true from the constructor to its start
    bool mIsValid;
};

ASSERT_SIZE(RTSUnit, 0x2c);

// The head of the list of units on the map, if that is what a unit's neighbour is (our name). It's no RTSUnit: that VC6's
// dynamic_cast finds it all the same is more than C++ promises
#ifdef PORT
inline RTSDummyUnit *AsHead(RTSUnit *unit)
{
    return unit != NULL && typeid(*unit) == typeid(RTSDummyUnit) ? (RTSDummyUnit *)(void *)unit : NULL;
}
#else
#define AsHead(unit) dynamic_cast<RTSDummyUnit *>(unit)
#endif

// for UReferenceContainer
inline void DropReference(RTSUnit *unit)
{
    unit->FUN_004fcad3();
}

#endif
