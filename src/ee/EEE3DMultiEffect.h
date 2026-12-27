// EEE3DMultiEffect: starts both of its effect's other ones, and is over at once.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DMULTIEFFECT_H
#define EE_EEE3DMULTIEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

class GE3DLine;

const U32 kEffectMultiEffect = 59;                  // the mKind of these (our name)

class EEE3DMultiEffect : public EEEffect3D {
public:
    EEE3DMultiEffect(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE3DMultiEffect(const GE3DLine &line, EEGraphicEffect *effect, U32 kind);
    EEE3DMultiEffect(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    virtual ~EEE3DMultiEffect();
    virtual S32 FUN_004f8512(List *lists) { return kEffectNotSeen; }
    virtual void Slot2c() {}
    virtual S32 Slot30() { return keseOK; }
    virtual S32 Slot4c() { return kEffectIsOver; }
};

ASSERT_SIZE(EEE3DMultiEffect, 0x74);

#endif
