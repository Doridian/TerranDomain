// EEE3DEarthquake: a crack in the ground from one place to another, five points wide and a row
// of them for each tile, which opens along its way, stays for a while and closes again. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DEARTHQUAKE_H
#define EE_EEE3DEARTHQUAKE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectEarthquake = 26;                   // the mKind of these (our name)

class EEE3DEarthquake : public EEEffect3D {
public:
    EEE3DEarthquake(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect);
    EEE3DEarthquake();
    virtual ~EEE3DEarthquake();
    virtual S32 Slot08();
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    S32 FUN_004e4089();                             // makes the model, closed

    GEModel * mModel;                               // 74 referenced
    EEGraphicObject * mGraphic;                     // 78 referenced: the texture
    float mOpen;                                    // 7c how far it is open, in tiles
    float mSpeed;                                   // 80 in tiles a ms
    float mLength;                                  // 84
    U32 mRowCount;                                  // 88 besides the first
    float mTimeLeft;                                // 8c until it closes, in ms
    bool mOpens;                                    // 90
    bool mCloses;                                   // 91

    static UString DAT_008d23f8;
};

ASSERT_SIZE(EEE3DEarthquake, 0x94);

#endif
