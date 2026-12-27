// EEE3DLinearProjectile: a model that flies straight from a place to another, its parts turning
// by themselves.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DLINEARPROJECTILE_H
#define EE_EEE3DLINEARPROJECTILE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DLine.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

#include <vector>

class EEOrbital;

const U32 kEffectSolidProjectile = 37;              // the mKind of these (our name)

class EEE3DLinearProjectile : public EEEffect3D {
public:
    EEE3DLinearProjectile(const GE3DPoint &start, const GE3DPoint &end, EEGraphicEffect *effect);
    EEE3DLinearProjectile();
    virtual ~EEE3DLinearProjectile();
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

private:
    std::vector<EEOrbital *> mOrbitals;             // 74 its own: they turn by themselves
    std::vector<float> mDrawnAngles;                // 84 theirs, as the last tick left them, for the graphics thread
    GE3DLine mPath;                                 // 94 the direction is as long as the way
    GE3DPoint mDrawnLocation;                       // ac
    EEGraphicObject *mGraphic;                      // b8 referenced
    float mProgress;                                // bc 0 to 1, the share of the way
    float mDrawnProgress;                           // c0
    float mSpeed;                                   // c4 in shares of the way for each ms
    S32 mOrbitalCount;                              // c8

    // the name of its data, used by none
    static UString DAT_008d2470;
};

ASSERT_SIZE(EEE3DLinearProjectile, 0xcc);

#endif
