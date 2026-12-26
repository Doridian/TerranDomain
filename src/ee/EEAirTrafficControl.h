// EEAirTrafficControl: an airport's queue of planes that want to land. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIRTRAFFICCONTROL_H
#define EE_EEAIRTRAFFICCONTROL_H

#include "../common/Types.h"

#include <stdio.h>

class EEComplexUnit;
struct EEReplacedUnit;
class EEPlayer;
class FSFile;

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
    void FUN_00543a92(EEComplexUnit *unit);             // an airport less

    unsigned char mUnknown4[0x14];
    S32 mUnknown18;                                     // 18  the places it has
    S32 mUnknown1c;                                     // 1c  those taken
};

#endif
