// EEE3DDamageVent: what blows out of a damaged spaceship, at more places the worse it is. A class of EE-AOC.exe (its
// RTTI; the addresses are aoc's): the port's only.
#ifndef AOC_EEE3DDAMAGEVENT_H
#define AOC_EEE3DDAMAGEVENT_H

#include "../common/Types.h"
#include "../ee/EEEffect3D.h"

#include <vector>

class ModelPoints_00570597;

const U32 kEffectDamageVent = 53;                   // the mKind of these (our name)

class EEE3DDamageVent : public EEEffect3D {
public:
    EEE3DDamageVent(EEUnit *unit, EEGraphicEffect *effect);         // aoc:004eaa25
    EEE3DDamageVent();                                              // to be loaded
    virtual ~EEE3DDamageVent();
    virtual S32 Slot18();                                           // aoc:004eabe0
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004eaaec
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004eabb5
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004eae0a. What vents begins anew
    virtual S32 Slot4c();                                           // aoc:004eae33

private:
    struct Vent {
        U32 mPoint;                                 // 0  of the model's
        GETransformation mPlace;                    // 4
        float mShare;                               // 44 of the size, another each time
        float mSize;                                // 48 it grows and shrinks slowly
        U32 mFrame;                                 // 4c
        float mFrameTime;                           // 50 ms it's still shown
        float mUntilSparks;                         // 58 ms
        GETransformation mTurn;                     // a4 along the way out
        float mDrawnSize;                           // 5c these for the graphics thread
        U32 mDrawnFrame;                            // 60
        GETransformation mDrawnPlace;               // 64
        GETransformation mDrawnTurn;                // e4
    };

    void Turn(Vent &vent, ModelPoints_00570597 *starts, ModelPoints_00570597 *ends);       // aoc:004eb4e9
    void ChangeCount(float health, U32 count, ModelPoints_00570597 *starts, ModelPoints_00570597 *ends);

    EEGraphicObject *mGraphic;                      // 74 referenced
    std::vector<Vent> mVents;                       // 78
    U32 mDrawnCount;                                // 88
    float mUntilLook;                               // 8c ms until it looks how many there should be
};

#endif
