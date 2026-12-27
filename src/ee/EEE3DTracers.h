// EEE3DTracers: a shot that flies from a unit to another, in the color of its player
// or with a texture. EEE3DShells aren't added to what is behind them.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DTRACERS_H
#define EE_EEE3DTRACERS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DLine.h"
#include "../lle/GEColor.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

const U32 kEffectTracers = 33;                      // the mKind of these (our name)
const U32 kEffectShells = 38;

class EEE3DTracers : public EEEffect3D {
public:
    EEE3DTracers(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 kind);
    EEE3DTracers(U32 kind);
    virtual ~EEE3DTracers();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

    const GEColor &GetColor() const { return mColor; }             // (our name)
    float GetDrawnProgress() const { return mDrawnProgress; }       // (our name)

protected:
    GE3DLine mPath;                                 // 74 the direction is as long as the way
    GE3DPoint mDrawnLocation;                       // 8c as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 98 referenced
    GEColor mColor;                                 // 9c the player's
    float mProgress;                                // a8 0 to 1, on its way
    float mDrawnProgress;                           // ac
    float mSpeed;                                   // b0

    // the name of its data, used by none
    static UString DAT_008d2588;
};

ASSERT_SIZE(EEE3DTracers, 0xb4);

class EEE3DShells : public EEE3DTracers {
public:
    EEE3DShells(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect) : EEE3DTracers(unit, target, effect, kEffectShells) {}
    EEE3DShells() : EEE3DTracers(kEffectShells) {}
    virtual ~EEE3DShells() {}
    virtual S32 Slot14();
};

ASSERT_SIZE(EEE3DShells, 0xb4);

#endif
