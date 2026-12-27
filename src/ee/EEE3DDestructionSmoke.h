// EEE3DDestructionSmoke: throws many of its effect's other one outwards from a building
// that falls, all at once. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DDESTRUCTIONSMOKE_H
#define EE_EEE3DDESTRUCTIONSMOKE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEE3DSmokeGenerator.h"

const U32 kEffectDestructionSmoke = 30;             // the mKind of these (our name)

class EEE3DDestructionSmoke : public EEE3DSmokeGenerator {
public:
    EEE3DDestructionSmoke(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DDestructionSmoke() : EEE3DSmokeGenerator(kEffectDestructionSmoke) {}      // to be loaded
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual void FUN_004efab6(const GE3DPoint &location) {}

private:
    float mReach;                                  // 7c half of the building's width? within which they start (our name)

    // the name of its data, used by none
    static UString DAT_008d23c8;
};

ASSERT_SIZE(EEE3DDestructionSmoke, 0x80);

#endif
