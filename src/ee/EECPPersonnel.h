// EECPPersonnel: a computer player's units that belong to none of its groups, and
// EECPPersonnelRequest: units that one of its managers asks for. A unit that's free
// goes to a request, to an army (EECPAttackCommander) or waits.
// docs/COMPUTERPLAYER.md.
#ifndef EE_EECPPERSONNEL_H
#define EE_EECPPERSONNEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "EEAIFOPAvailablePersonnelGatherer.h"

#include "../lle/U2DPoint.h"

#include <map>
#include <set>
#include <vector>

class EEComplexUnit;
class EEComputerPlayer;
class EEUnit;
class EEUnitClass;
class FSFile;
struct EEReplacedUnit;

class EECPPersonnel;

const S32 kAnyUnit = -1;                // EECPPersonnelRequest::Unit::mUnitID (our name)

// Units that a manager wants: any of a class, or certain ones
class EECPPersonnelRequest : public UReferenceCounter {
public:
    // (our name) one of them
    struct Unit {
        Unit() : mUnit(NULL), mUnitClass(0), mUnitID(0), mIsCertain(false) {}
        Unit(const Unit &other)
            : mUnit(other.mUnit), mUnitClass(other.mUnitClass), mUnitID(other.mUnitID), mIsCertain(other.mIsCertain)
        {
        }
        Unit &operator=(const Unit &other)
        {
            mUnit = other.mUnit;
            mUnitClass = other.mUnitClass;
            mUnitID = other.mUnitID;
            mIsCertain = other.mIsCertain;
            return *this;
        }

        const U32 &GetUnitClass() const { return mUnitClass; }      // (our name)

        EEComplexUnit *mUnit;               // NULL until it's there; its id while loading
        U32 mUnitClass;                     // 4   (our name) 0 for a certain unit
        S32 mUnitID;                        // 8   (our name) which one, or kAnyUnit
        bool mIsCertain;                    // c   (our name) it's there or is being made
    };

    EECPPersonnelRequest(EECPPersonnel *personnel, U32 number);
    virtual ~EECPPersonnelRequest();
    virtual S32 FUN_004820f0(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_0048220e(U32 major, U32 minor, FSFile &file);   // saves it

    bool FUN_0048166a(EEComplexUnit *unit);         // takes a unit if it wants one like it
    void FUN_00481857();                    // its units are free
    void FUN_0048199a();                    // has those trained that are missing, and waits for them no more
    S32 FUN_00481b26(U32 unitClass, S32 count);     // so many of a class won't come; how many of these it wanted
    void FUN_00481bc6();                    // forgets its units
    S32 FUN_00481c10();                     // the places in the population of all
    S32 FUN_00481c6b();                     // its town: the nearest to mTile now, if it has one
    void FUN_00481caa(U32 number, std::vector<U32> &classes, std::vector<U32> &units);     // what it wants
    S32 FUN_00481d95(U32 major, U32 minor, FSFile &file);           // loads it
    void FUN_00482028();                    // the last unit isn't its any more
    bool FUN_0048206e(EEComplexUnit *unit);         // it has lost a unit
    bool FUN_00482344(EEComplexUnit *from, EEComplexUnit *to);      // a unit has become another
    bool FUN_00444767() const { return mUnits.size() == 0; }    // whether it has none any more
    EEComplexUnit *FUN_00444760() const { return mUnits.back().mUnit; }    // the last
    KEPT FUN_00484d5a();                   // mPart anew
    U16 GetContinent() const { return mContinent; }                 // (our name)
    U32 FUN_00484d94() const { return mUnits.size(); }

    std::vector<Unit> mUnits;               // 8
    U2DPoint<S32> mTile;                    // 18   where they are wanted, if in a town
    EECPPersonnel *mPersonnel;              // 20
    float mPart;                            // 24   how much of it is there, 0 to 1 (our name)
    U16 mContinent;                         // 28   where they are to be made: 0 for anywhere
    S32 mTown;                              // 2c   the same: a town's number
    U32 mTime;                              // 30   it's from then
    U32 mUntil;                             // 34   it's given up then (our name)
    S32 mPresent;                           // 38   how many are there (our name)
    U32 mNumber;                            // 3c
};

ASSERT_SIZE(EECPPersonnelRequest, 0x40);

class EECPPersonnel {
public:
    EECPPersonnel(EEComputerPlayer *player);
    virtual ~EECPPersonnel();
    virtual S32 FUN_00482d0a(U32 major, U32 minor, FSFile &file);   // loads it
    virtual S32 FUN_0048379f(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_00483ae4(U32 major, U32 minor, FSFile &file);   // saves it

    static bool FUN_00482a7a(EEUnitClass *unitClass);       // whether it can be a soldier: no transport

    bool FUN_00482425(EEComplexUnit *unit);         // tries to find an army for a free unit, now or in FUN_00482520
    void FUN_00482520();                    // the same for those that wait
    void FUN_004825ba(EECPPersonnelRequest *request);
    void FUN_004825c6(U32 unitClass, S32 count);    // so many of a class won't be trained
    void FUN_0048260c(EECPPersonnelRequest *request);       // gives it what there is and has the rest made
    void FUN_00482908(S32 request);         // forgets one
    void FUN_0048294d(U32 time);            // its update
    EECPPersonnelRequest *FUN_00482a90();   // a new one, with its next number
    bool FUN_00482aba(EEComplexUnit *unit);         // gives a unit to the first request that wants one like it
    void FUN_00482b10();
    void FUN_00482e8a();                    // has those killed that take the room of soldiers
    // asks for a unit of each of some classes, or for certain ones
    EECPPersonnelRequest *FUN_00482f68(std::vector<U32> &classes, std::vector<U32> &units, U16 area);
    // the same for a town, near a tile
    EECPPersonnelRequest *FUN_00483038(std::vector<U32> &classes, std::vector<U32> &units, S32 town,
                                       const U2DPoint<S32> &tile);
    EECPPersonnelRequest *FUN_004612ef(S32 number)                          // one by its number, or NULL
    {
        std::map<S32, EECPPersonnelRequest *>::iterator at = mRequests.find(number);

        return at != mRequests.end() ? (*at).second : NULL;
    }
    void FUN_00483114(std::vector<EEReplacedUnit> &units);          // units have become others
    void FUN_004836e8();                    // forgets everything
    bool FUN_0048375a(EEComplexUnit *unit);         // the requests have lost a unit
    void FUN_00483a2b(U32 unitClass, S32 town, U16 continent);      // has one made
    void FUN_00483a4d(EEUnit *unit);        // the player has a unit more
    void FUN_00483c59(EEComplexUnit *unit); // a unit is free
#ifdef PORT
    void SendToItsPlace(EEComplexUnit *unit);       // a battery by a town, a carrier by a dock (our name)
#endif
    bool FUN_00483ccb(EEComplexUnit *unit); // or no more
    void FUN_00483d97(EEComplexUnit *unit); // a transport with nothing to do puts out what's in it, anywhere
    // gives counter each unit that's free, with its class
    void FUN_00496748(EEAIFOPAvailablePersonnelGatherer *counter)
    {
        for (std::multimap<U32, EEComplexUnit *>::iterator at = mUnits.begin(); at != mUnits.end(); ++at) {
            std::pair<U32, EEComplexUnit *> unit(*at);

            counter->FUN_0042d155(unit);
        }
    }

    std::multimap<U32, EEComplexUnit *> mUnits;         // 4    those in no group, by class
    std::map<S32, EECPPersonnelRequest *> mRequests;    // 10   by their numbers
    std::set<U32> mWaiting;                             // 1c   the ids of those for FUN_00482520
    EEComputerPlayer *mPlayer;                          // 28
    U32 mNextNumber;                                    // 2c   the next request's
    U32 mNextUpdate;                                    // 30
    bool mIsBusy;                                       // 34   in FUN_00482425
};

ASSERT_SIZE(EECPPersonnel, 0x38);

#endif
