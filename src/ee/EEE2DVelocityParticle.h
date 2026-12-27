// EEE2DVelocityParticle: an EEE2DSmokePlume that was thrown, and loses its speed.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DVELOCITYPARTICLE_H
#define EE_EEE2DVELOCITYPARTICLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEE2DSmokePlume.h"

class GE3DLine;

const U32 kEffectVelocityParticle = 12;             // the mKind of these (our name)

class EEE2DVelocityParticle : public EEE2DSmokePlume {
public:
    EEE2DVelocityParticle(const GE3DLine &path, EEGraphicEffect *effect);
    EEE2DVelocityParticle() : EEE2DSmokePlume(kEffectVelocityParticle) {}      // to be loaded
    virtual ~EEE2DVelocityParticle() {}
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    GEVector mVelocity;                             // 80 in tiles a tick

    static UString DAT_008d22d8;
};

ASSERT_SIZE(EEE2DVelocityParticle, 0x8c);

#endif
