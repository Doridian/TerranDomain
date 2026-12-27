// RTSPlayer: the engine's part of a player: its units.
#ifndef EE_RTSPLAYER_H
#define EE_RTSPLAYER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "RTSUnit.h"

#include <vector>

class ESChecksum;
class FSFile;
class RTSUnit;

const S32 kUnitHashSize = 128;

// The units whose ids are the same modulo kUnitHashSize: a piece of the
// player's list.
struct RTSUnitBucket {
    RTSUnitBucket() : mFirst(NULL), mCount(0) {}

    RTSUnit *mFirst;
    U32 mCount;
};

class RTSPlayer {
public:
    RTSPlayer();
    RTSPlayer(const UWideString &name, U32 number);
    virtual ~RTSPlayer();
    virtual void FUN_0055f8bb(bool keepIDs, bool letGo);            // adds the units of mWaiting
    virtual void FUN_005554fb() = 0;
    virtual void FUN_0055fa26();                                    // lets go of mWaiting
    virtual void FUN_0055fa5c(ESChecksum &checksum);
    virtual bool FUN_00556a76() = 0;
    virtual S32 FUN_0055fc01(U32 major, U32 minor, FSFile &file);   // loads it
    virtual void FUN_005592bf();
    virtual S32 FUN_0055fd9b(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_0055fdc0(U32 major, U32 minor, FSFile &file);   // saves it
    virtual void FUN_0055f8fb(RTSUnit *unit, bool keepID);          // adds a unit
    virtual void FUN_00555eb1(RTSUnit *unit) = 0;
    virtual S32 FUN_00558cdd(U32 major, U32 minor, FSFile &file) = 0;   // loads a unit
    virtual void FUN_00559515() = 0;
    virtual void FUN_00559db2(RTSUnit *unit) = 0;
    virtual S32 FUN_0055b25c(RTSUnit *unit, U32 major, U32 minor, FSFile &file) = 0;    // saves one

    U32 GetPlayerNumber() const { return mPlayerNumber; }
    unsigned char GetUnknown464() const { return mUnknown464; }     // our names
    bool GetUnknown467() const { return mUnknown467; }
    void AddWaiting(RTSUnit *unit)                                  // (our name)
    {
        mWaiting.push_back(unit);
        unit->Reference();
    }
    bool FUN_00513b62(RTSPlayer *other);                            // whether they are friends
    void FUN_00526b3a(const GEColor &color);                        // mColor, and mDarkColor from it
    U32 GetWaitingCount() const { return mWaiting.size(); }          // (our name)
    void FUN_0055f947();                                            // removes the units of mToDelete
    unsigned char GetSlot() const { return mUnknown464; }           // (our name)
    RTSUnit *GetWaiting(U32 index) { return mWaiting[index]; }      // (our name)
    RTSUnit *FUN_0055fad7(U32 index);                               // one of mWaiting
    RTSUnit *FUN_0055fafb(U32 id);                                  // NULL without
    void FUN_0055fb2c();
    void FUN_0055fb66(RTSUnit *unit);                               // into the list
    void FUN_0055fd76(RTSUnit *unit, bool again);                   // into mToDelete
    S32 FUN_0055fe79(U32 major, U32 minor, FSFile &file);           // saves the units

    static const UString sSaveVisMapStringID;
    static const UString sUniqueIDStringID;
    static const UString sPlayerNumberStringID;
    static const UString sUnitCountStringID;
    static const UString sHashBucketLengthStringID;
    static const UString sObserverModeStringID;


    std::vector<RTSUnit *> mToDelete;
    std::vector<RTSUnit *> mWaiting;            // to be added
    UWideString mName;
    RTSUnitBucket mHash[kUnitHashSize];         // by the last bits of the id
    GEColor mColor;
    GEColor mDarkColor;                         // 0.6 of it
    RTSUnit *mFirstUnit;
    RTSUnit *mLastUnit;
    U32 mUniqueID;                              // the next unit's, 24 bits
    U32 mPlayerNumber;                          // 0 is the world
    U32 mUnitCount;
    unsigned char mUnknown464;
    bool mUnknown465;
    bool mUnknown466;
    bool mUnknown467;
};

ASSERT_SIZE(RTSPlayer, 0x468);

#endif
