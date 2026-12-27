// EEE2DMuzzleFlash: an EEE2DImpact at the weapon that fires. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DMUZZLEFLASH_H
#define EE_EEE2DMUZZLEFLASH_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEE2DImpact.h"

const U32 kEffectMuzzleFlash = 9;                   // the mKind of these (our name)

class EEE2DMuzzleFlash : public EEE2DImpact {
public:
    EEE2DMuzzleFlash(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DMuzzleFlash();
    virtual ~EEE2DMuzzleFlash();
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
};

ASSERT_SIZE(EEE2DMuzzleFlash, 0x84);

#endif
