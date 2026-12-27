// EEE2DSmokePlume: a cloud of smoke that rises, goes with the wind, gets larger and
// fades. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DSMOKEPLUME_H
#define EE_EEE2DSMOKEPLUME_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectSmokePlume = 11;                   // the mKind of these (our name)

class EEE2DSmokePlume : public EEEffect2D {
public:
    EEE2DSmokePlume(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE2DSmokePlume(U32 kind);                      // to be loaded
    virtual ~EEE2DSmokePlume();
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

    float GetAge() const { return mAge; }                           // (our name)

    float GetBrightness() const { return mBrightness; }             // (our name)

protected:
    float mAge;                                     // 54 0 to 1, the share of its time
    GE3DPoint mPoint;                               // 58 where it is
    GE3DPoint mDrawnPoint;                          // 64 as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 70 referenced
    float mDrawnAge;                                // 74
    float mRoll;                                    // 78 how it's turned, by chance
    float mBrightness;                              // 7c 0 to 1, by chance

private:
    static UString DAT_008d22c0;
};

ASSERT_SIZE(EEE2DSmokePlume, 0x80);

#endif
