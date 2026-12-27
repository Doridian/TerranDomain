// EEE3DParticleEmitter: throws particles again and again, its effect's other one: at a unit or
// its weapon, at a place, or as it flies itself. EEEffectManager gives it its kind.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DPARTICLEEMITTER_H
#define EE_EEE3DPARTICLEEMITTER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEVector.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

class GE3DLine;
class SESMInstanceNode;

const U32 kEffectParticleEmitter = 58;              // the mKind of these (our name)

class EEE3DParticleEmitter : public EEEffect3D {
public:
    EEE3DParticleEmitter(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE3DParticleEmitter(const GE3DLine &path, EEGraphicEffect *effect, U32 kind);
    EEE3DParticleEmitter(EEUnit *unit, EEGraphicEffect *effect, U32 kind, U32 weapon);
    EEE3DParticleEmitter(U32 kind);                 // to be loaded
    virtual ~EEE3DParticleEmitter();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists) { return kEffectNotSeen; }
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual S32 FUN_004ec4f0(float seconds, GE3DPoint &location);  // moves it on, and where it is then

private:
    void FUN_004ecdb7();                            // stops its sound
    void FUN_004ecddc();                            // lets go of it
    void FUN_004ece06(SESMInstanceNode *sound);     // takes another

    GEVector mVelocity;                             // 74 in tiles a second
    U32 mWeapon;                                    // 80 the number of the unit's point it is at
    SESMInstanceNode *mSound;                       // 84 referenced
    float mTime;                                    // 88 since it began, in ms
    float mUntilNext;                               // 8c until it throws again
    bool mIsNew;                                    // 90 its sound has not begun

    // the name of its data, used by none
    static UString DAT_008d24f0;
};

ASSERT_SIZE(EEE3DParticleEmitter, 0x94);

#endif
