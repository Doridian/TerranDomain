// EEAirTrafficControl: the planes at a player's airports: who waits for a
// place to land, and who for leave to take off. A player has two, one for
// each of the kinds of airport (EEUnitClass::mField_344).
#ifndef EE_EEAIRTRAFFICCONTROL_H
#define EE_EEAIRTRAFFICCONTROL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <stdio.h>

#include <deque>
#include <vector>

class EEComplexUnit;
struct EEReplacedUnit;
class EEPlayer;
class FSFile;
class UString;

// What a plane has asked for (our names, after what DumpOOSInformation writes)
struct EEAirTrafficRequest {
    EEComplexUnit *mPlane;
    S32 mRequest;                                       // 4   1 for a landing, 0 for a takeoff
};

ASSERT_SIZE(EEAirTrafficRequest, 8);

struct EEAirport {                                      // (our name)
    EEAirport() : mAirport(NULL) {}

    std::deque<EEAirTrafficRequest> mLandings;          // 0
    std::deque<EEAirTrafficRequest> mTakeoffs;          // 14
    EEComplexUnit *mAirport;                            // 28
};

ASSERT_SIZE(EEAirport, 0x2c);

// An airport that has places, and how far it is (our name)
struct EENearAirport {
    bool operator<(const EENearAirport &other) const { return mDistance < other.mDistance; }

    EEComplexUnit *mAirport;
    float mDistance;                                    // 4   squared, in tiles
    S32 mPlaces;                                        // 8   what more it can take
};

ASSERT_SIZE(EENearAirport, 0xc);

class EEAirTrafficControl {
public:
    EEAirTrafficControl(EEPlayer *player);
    virtual ~EEAirTrafficControl();
    virtual S32 FUN_005435df(U32 major, U32 minor, FSFile &file);   // loads it
    virtual S32 FUN_00543cf3(U32 major, U32 minor, FSFile &file);   // saves it
    S32 FUN_00543b3a(U32 major, U32 minor);             // after loading everything

    void DumpOOSInformation(FILE *file);
    U32 FUN_005432d3();                                 // its part of the checksum
    void FUN_005428b2(EEComplexUnit *unit);             // one more airport
    bool FUN_00542bc2(EEComplexUnit *unit, S32 queue);  // an airport's planes don't take off any more: all, or one family's
    void FUN_00543710(std::vector<EEReplacedUnit> &units);    // units become others
    void FUN_0054401a();                                // a tick
    S32 FUN_005428fb(EEComplexUnit *airport, EEComplexUnit *plane, S32 request);   // a plane asks: 0 if it may wait
    EEComplexUnit *FUN_00543f92(EEComplexUnit *plane);  // an airport for it, NULL without
    S32 FUN_00543472(EEComplexUnit *plane, S32 request);    // which place it has in its airport's queue, -1 without
    bool FUN_00542b1e(EEComplexUnit *plane);            // it doesn't take off any more
    S32 FUN_00543450(EEComplexUnit *airport);           // how many wait to take off
    void FUN_00543b07(EEComplexUnit *airport, EEComplexUnit *plane);
    void FUN_00543a92(EEComplexUnit *unit);             // an airport less

    EEComplexUnit *FUN_005fe9ae(U32 index) { return mAirports.begin()[index].mAirport; }
    U32 FUN_005fe9c0() { return mAirports.size(); }     // how many airports it has

#ifdef PORT
    S32 CountPlaces(EEComplexUnit *airport);            // that are left there, -1 if it isn't one: aoc:0054eaf7
#endif

    std::vector<EEAirport> mAirports;                   // 4
    EEPlayer *mPlayer;                                  // 14
    S32 mUnknown18;                                     // 18  the cargo weight its airports can take
    S32 mUnknown1c;                                     // 1c  what its planes weigh

private:
    static UString DAT_00919b30;

    typedef std::vector<EEAirport>::iterator Airport;   // (our name)

    S32 FUN_005429be(Airport &airport);                 // the places that are left there
    void FUN_00542d4e(Airport &airport, EEComplexUnit *plane);  // forgets what a plane has asked for, or all with NULL
    void FUN_00542eb1(Airport &airport);                // the same for those that are dead
    void FUN_005431ad(EEComplexUnit *unit, std::vector<EENearAirport> &airports);  // the others with places, the nearest first
    bool FUN_0054352e(Airport &airport, EEComplexUnit *plane);  // whether it has landed
    bool FUN_0054356c(Airport &airport, EEComplexUnit *plane);  // whether it has taken off
    void FUN_00543884(Airport &airport);                // sends an airport's planes elsewhere
    bool FUN_005440bd(Airport &airport, bool &isBusy);  // the landings
    bool FUN_005442cd(Airport &airport);                // the takeoffs
    bool FUN_004b6f21(EEComplexUnit *plane);            // no
};

ASSERT_SIZE(EEAirTrafficControl, 0x20);

#endif
