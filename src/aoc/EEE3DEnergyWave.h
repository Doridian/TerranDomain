// EEE3DEnergyWave: rings that go out over the ground from a unit, one after the other, and fade where there is space:
// The Art of Conquest's capitol that hides what is around it. A class of EE-AOC.exe (its RTTI; the addresses are aoc's):
// the port's only.
#ifndef AOC_EEE3DENERGYWAVE_H
#define AOC_EEE3DENERGYWAVE_H

#include "../common/Types.h"
#include "../ee/EEEffect3D.h"

const U32 kEffectEnergyWave = 71;                   // the mKind of these (our name)

class EEE3DEnergyWave : public EEEffect3D {
public:
    EEE3DEnergyWave(EEUnit *unit, EEGraphicEffect *effect);         // aoc:004ee1f7
    EEE3DEnergyWave();                                              // aoc:004ee24f, to be loaded
    virtual ~EEE3DEnergyWave();                                     // aoc:004ee263
    virtual S32 Slot18();                                           // aoc:004ee41b
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004ee287
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004ee3a4
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004ee4dd
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);   // aoc:004ee51f
    virtual S32 Slot4c();                                           // aoc:004ee550

private:
    enum { kCorners = 4 };

    EEGraphicObject *mGraphic;                      // 74 referenced
    float mAge;                                     // 78 0 to 1
    float mGrown;                                   // 7c the ring, 0 to 1
    float mDrawnGrown;                              // 80 the same as the last tick left it, for the graphics thread
    float mOpacities[kCorners];                     // 84 none where a corner is in space
};

#endif
