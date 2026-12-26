// EEAirTrafficControl: an airport's queue of planes that want to land. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIRTRAFFICCONTROL_H
#define EE_EEAIRTRAFFICCONTROL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <stdio.h>

#include <vector>

class EEComplexUnit;
struct EEReplacedUnit;
class EEPlayer;
class FSFile;

struct EEAirport_005fe9ae {                                 // (our name)
    unsigned char mUnknown0[0x20];
    S32 mUnknown20;
    S32 mUnknown24;
    EEComplexUnit *mAirport;                            // 28
};

ASSERT_SIZE(EEAirport_005fe9ae, 0x2c);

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
    void FUN_00542bc2(EEComplexUnit *unit, S32);        // a plane doesn't wait any more
    void FUN_00543710(std::vector<EEReplacedUnit> &units);    // units become others
    void FUN_0054401a();                                // a tick
    S32 FUN_005428fb(EEComplexUnit *airport, EEComplexUnit *plane, S32);   // a plane wants to land: 0 if it has a place
    EEComplexUnit *FUN_00543f92(EEComplexUnit *plane);  // an airport for it, NULL without
    S32 FUN_00543472(EEComplexUnit *plane, S32);        // which place of its airport it has, -1 without
    void FUN_00542b1e(EEComplexUnit *plane);
    S32 FUN_00543450(EEComplexUnit *airport);           // how many wait for it
    void FUN_00543b07(EEComplexUnit *airport, EEComplexUnit *plane);
    void FUN_00543a92(EEComplexUnit *unit);             // an airport less

    EEComplexUnit *FUN_005fe9ae(U32 index) { return mAirports.begin()[index].mAirport; }
    U32 FUN_005fe9c0() { return mAirports.size(); }     // how many airports it has

    std::vector<EEAirport_005fe9ae> mAirports;          // 4
    U32 mUnknown14;
    S32 mUnknown18;                                     // 18  the places it has
    S32 mUnknown1c;                                     // 1c  those taken
};

#endif
