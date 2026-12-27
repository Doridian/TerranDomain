// EEE3DSmokeGenerator: nothing of its own: it starts its effect's other one again and
// again, somewhere near. At a unit until that's fallen, else for its time.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DSMOKEGENERATOR_H
#define EE_EEE3DSMOKEGENERATOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectSmokeGenerator = 43;               // the mKind of these (our name)

class EEE3DSmokeGenerator : public EEEffect3D {
public:
    EEE3DSmokeGenerator(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE3DSmokeGenerator(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    EEE3DSmokeGenerator(U32 kind);
    virtual ~EEE3DSmokeGenerator();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists) { return kEffectNotSeen; }
    virtual void Slot2c() {}
    virtual S32 Slot30() { return keseOK; }
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual void FUN_004efab6(const GE3DPoint &location);          // starts one there

protected:
    float mTime;                                    // 74 since it began, in ms
    float mSinceLast;                               // 78 since it last started one

private:
    static UString DAT_008d2548;
};

ASSERT_SIZE(EEE3DSmokeGenerator, 0x7c);

#endif
