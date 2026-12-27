// EEE3DGoal: the mark of an objective with the time that is left written over it.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DGOAL_H
#define EE_EEE3DGOAL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEE3DIcon.h"

const U32 kEffectGoal = 60;                         // the mKind of these (our name)

class EEE3DGoal : public EEE3DIcon {
public:
    EEE3DGoal(EEUnit *unit, EEGraphicEffect *effect, const GE3DPoint *location);
    EEE3DGoal();
    virtual S32 Slot0c();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);

    void SetTime(U32 time) { mTime = time; }        // (our name)

private:
    U32 mTime;                                      // 10c that is left, in ms; 0 without

    // the name of its data, used by none
    static UString DAT_008d2440;
};

ASSERT_SIZE(EEE3DGoal, 0x110);

#endif
