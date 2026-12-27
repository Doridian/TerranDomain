// EEE3DTeleport: a flat model that isn't seen itself, but hides what is behind it: it moves
// down over a unit, or up when it comes. It starts two effects at the unit that move
// along. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DTELEPORT_H
#define EE_EEE3DTELEPORT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectTeleport = 63;                     // the mKind of these (our name)

class EEE3DTeleport : public EEEffect3D {
public:
    EEE3DTeleport(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    EEE3DTeleport(U32 kind);                        // to be loaded
    virtual ~EEE3DTeleport();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10();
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
    GE3DPoint mDrawnLocation;                       // 74 as the last tick left it, for the graphics thread
    EEGraphicObject * mGraphic;                     // 80 referenced
    float mTime;                                    // 84 since it began, in ms
    float mDrawnTime;                               // 88
};

ASSERT_SIZE(EEE3DTeleport, 0x8c);

#endif
