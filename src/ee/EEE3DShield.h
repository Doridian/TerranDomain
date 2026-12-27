// EEE3DShield: a dome over a unit whose texture moves up and down. It grows weaker, and
// is seen better when the unit has lost hit points. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DSHIELD_H
#define EE_EEE3DSHIELD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectShield = 69;                       // the mKind of these (our name)

class EEE3DShield : public EEEffect3D {
public:
    EEE3DShield(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DShield();
    virtual ~EEE3DShield();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14();
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    float GetDrawnAge() const { return mDrawnAge; }                 // (our name)
    float GetOpacity() const { return mOpacity; }                   // (our name)

private:
    void FUN_004ef319();                            // goes where its unit is

    GE3DPoint mDrawnLocation;                       // 74 as the last tick left it, for the graphics thread
    float mOffset;                                  // 80 of the texture
    float mDrawnOffset;                             // 84
    float mAge;                                     // 88 0 to 1, the share of its time
    float mDrawnAge;                                // 8c
    float mOpacity;                                 // 90
    float mDrawnOpacity;                            // 94
    S32 mHitPoints;                                 // 98 the unit's, in the last tick
    EEGraphicObject * mGraphic;                     // 9c referenced
    bool mIsGoingBack;                              // a0 the texture

    static UString DAT_008d2530;
};

ASSERT_SIZE(EEE3DShield, 0xa4);

#endif
