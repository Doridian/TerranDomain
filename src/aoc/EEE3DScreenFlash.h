// EEE3DScreenFlash: a light in front of everything else that goes out, for large explosions in space. A class of
// EE-AOC.exe (its RTTI; the addresses are aoc's): the port's only.
#ifndef AOC_EEE3DSCREENFLASH_H
#define AOC_EEE3DSCREENFLASH_H

#include "../common/Types.h"
#include "../ee/EEEffect3D.h"

const U32 kEffectScreenFlash = 70;                  // the mKind of these (our name)

class EEE3DScreenFlash : public EEEffect3D {
public:
    EEE3DScreenFlash(EEUnit *unit, EEGraphicEffect *effect);        // aoc:004f8d2e
    EEE3DScreenFlash();                                             // aoc:004f8d81, to be loaded
    virtual ~EEE3DScreenFlash();                                    // aoc:004f8d95
    virtual S32 Slot18();                                           // aoc:004f8e1a
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004f8db9
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004ee3a4, as EEE3DEnergyWave's
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004f904c
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);   // aoc:004f9083
    virtual S32 Slot4c();                                           // aoc:004f90a9

private:
    EEGraphicObject *mGraphic;                      // 74 referenced
    float mAge;                                     // 78 0 to 1
    float mDrawnAge;                                // 7c the same as the last tick left it, for the graphics thread
};

#endif
