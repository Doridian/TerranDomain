// EEE3DCitizenBeam: the beam with which citizens mine from the Space Age on, there while the animation strikes, and sparks
// where it begins. A class of EE-AOC.exe (its RTTI; the addresses are aoc's): the port's only.
#ifndef AOC_EEE3DCITIZENBEAM_H
#define AOC_EEE3DCITIZENBEAM_H

#include "../common/Types.h"
#include "../ee/EEEffect3D.h"
#include "../lle/GE3DLine.h"
#include "../lle/GE3DPoint.h"

class EEComplexUnit;

const U32 kEffectCitizenBeam = 51;                  // the mKind of these (our name)

class EEE3DCitizenBeam : public EEEffect3D {
public:
    EEE3DCitizenBeam(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect);      // aoc:004e94b7
    EEE3DCitizenBeam();                                             // aoc:004e9584, to be loaded
    virtual ~EEE3DCitizenBeam();                                    // aoc:004e95e2
    virtual S32 Slot18();                                           // aoc:004e9872
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004e97d7
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004e9855
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004e99fd
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);   // aoc:004e9a7d
    virtual S32 Slot4c();                                           // aoc:004e9aec

private:
    void Place();                                                   // aoc:004e9606

    EEGraphicObject *mGraphic;                      // 74 referenced
    GE3DPoint mTarget;                              // 78
    GE3DPoint mDrawnLocation;                       // 84 for the graphics thread
    GE3DPoint mSparks;                              // 90
    float mConquest9c;                              // 9c only kept
    GE3DLine mLine;                                 // a0 from the tool to the target
    float mSize;                                    // b8 it flickers
    bool mIsOn;                                     // bc
    bool mDrawnIsOn;                                // bd
};

void StartMiningBeam(EEComplexUnit *unit, EEUnit *resource);       // in place of the one there is. aoc:00622ae2
void EndBeam(EEComplexUnit *unit);                                  // or a wall's energy or fire. aoc:005f70bf

#endif
