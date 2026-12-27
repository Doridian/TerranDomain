// EECPPersonnel: which of a computer player's units belong to which of its
// managers, and what they ask for. It isn't decompiled yet: this is only what
// others need of it.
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
class FSFile;
struct EEReplacedUnit;

// Units that a manager wants
class EECPPersonnel;

class EECPPersonnelRequest : public UReferenceCounter {
public:
    // (our name) one of them
    struct Unit {
        Unit &operator=(const Unit &other)
        {
            mUnit = other.mUnit;
            mUnitClass = other.mUnitClass;
            mUnknown8 = other.mUnknown8;
            mUnknownc = other.mUnknownc;
            return *this;
        }

        EEComplexUnit *mUnit;               // NULL until it's there
        U32 mUnitClass;                     // 4 (our name)
        U32 mUnknown8;
        bool mUnknownc;
    };

    virtual ~EECPPersonnelRequest();

    void FUN_0048199a();                    // has those trained that are missing
    void FUN_00482028();                    // the last unit isn't its any more
    void FUN_00481857();                    // its units are free
    S32 FUN_00481c10();                     // the places in the population of all
    bool FUN_00444767() const;              // whether it has none any more
    EEComplexUnit *FUN_00444760() const;    // the last

    std::vector<Unit> mUnits;               // 8
    unsigned char mUnknown18[8];
    EECPPersonnel *mPersonnel;              // 20
    float mPart;                            // 24   how much of it is there, 0 to 1 (our name)
    unsigned char mUnknown28[0xc];
    U32 mUntil;                             // 34   it's given up then (our name)
    S32 mState;                             // 38   1 once all are there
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

    void FUN_00482520();
    void FUN_004825c6(U32 unitClass, S32 count);    // so many of a class won't be trained
    void FUN_00482908(U32 request);         // forgets one
    void FUN_00482b10();
    // asks for a unit of each of some classes, or for certain ones
    EECPPersonnelRequest *FUN_00482f68(std::vector<U32> &classes, std::vector<U32> &units, U16 area);
    // the same for a town, near a tile
    EECPPersonnelRequest *FUN_00483038(std::vector<U32> &classes, std::vector<U32> &units, S32 town,
                                       const U2DPoint<S32> &tile);
    EECPPersonnelRequest *FUN_004612ef(U32 number)                          // one by its number, or NULL
    {
        std::map<U32, EECPPersonnelRequest *>::iterator at = mRequests.find(number);

        return at != mRequests.end() ? (*at).second : NULL;
    }
    void FUN_0048294d(U32 time);            // its update
    void FUN_00483114(std::vector<EEReplacedUnit> &units);
    void FUN_00483a4d(EEUnit *unit);
    void FUN_00483c59(EEComplexUnit *unit); // a unit is free
    void FUN_00483ccb(EEComplexUnit *unit); // or no more
    // gives counter each unit that's free, with its class
    void FUN_00496748(EEAIFOPAvailablePersonnelGatherer *counter)
    {
        for (std::multimap<U32, EEComplexUnit *>::iterator at = mUnits.begin(); at != mUnits.end(); ++at) {
            std::pair<U32, EEComplexUnit *> unit(*at);

            counter->FUN_0042d155(unit);
        }
    }

    std::multimap<U32, EEComplexUnit *> mUnits;         // 4    those in no group, by class
    std::map<U32, EECPPersonnelRequest *> mRequests;    // 10   by their numbers
    std::set<U32> mUnknown1c;                           // 1c
    EEComputerPlayer *mPlayer;                          // 28
    U32 mNextNumber;                                    // 2c   the next request's
    U32 mNextUpdate;                                    // 30
    bool mUnknown34;                                    // 34
};

ASSERT_SIZE(EECPPersonnel, 0x38);

#endif
