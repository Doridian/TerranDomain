// EEE3DBlastWave: a model that gets larger and fades, or small, as a blast; at a unit it
// stays at its weapon. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DBLASTWAVE_H
#define EE_EEE3DBLASTWAVE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectBlastWave = 24;                    // the mKind of these (our name)

class EEE3DBlastWave : public EEEffect3D {
public:
    EEE3DBlastWave(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    EEE3DBlastWave(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE3DBlastWave(U32 kind);                       // to be loaded
    virtual ~EEE3DBlastWave();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual void FUN_004f9a02(EEUnit *unit, EEUnit *other) { EEEffect::FUN_004f9a02(unit, other); }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

    float GetDrawnAge() const { return mDrawnAge; }                 // (our name)

private:
    void FUN_004ef319();                            // goes where its unit is

    EEGraphicObject * mGraphic;                     // 74 referenced
    float mAge;                                     // 78 0 to 1, the share of its time
    float mDrawnAge;                                // 7c as the last tick left it, for the graphics thread
    bool mAges;                                     // 80 always

    static UString DAT_008d2350;
};

ASSERT_SIZE(EEE3DBlastWave, 0x84);

#endif
