// EEE2DImpact: a flash where something was hit: one picture that goes through the
// frames of its texture, once or again and again for a time.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DIMPACT_H
#define EE_EEE2DIMPACT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "EEEffect2D.h"

class SESMInstanceNode;

const U32 kEffectImpact = 6;                        // the mKind of these (our names)
const U32 kEffectImpactBlood = 7;

class EEE2DImpact : public EEEffect2D {
public:
    EEE2DImpact(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    EEE2DImpact(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind);
    EEE2DImpact(U32 kind);                          // to be loaded
    virtual ~EEE2DImpact();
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
    virtual void FUN_004da7b2();                    // to another place on its unit, by chance

protected:
    void FUN_004daa8e();                            // lets go of its sound
    void FUN_004daab8(SESMInstanceNode *sound);     // takes another
    void FUN_004daa69();                            // stops it

    GE3DPoint mPoint;                               // 54 where it is
    GE3DPoint mDrawnPoint;                          // 60 the same as the last tick left it, for the graphics thread
    float mAge;                                     // 6c 0 to 1, the share of its time; not used without
    float mTime;                                    // 70 since its frame began, in ms
    U32 mFrame;                                     // 74
    U32 mDrawnFrame;                                // 78
    EEGraphicObject *mGraphic;                      // 7c referenced
    SESMInstanceNode *mSound;                       // 80 referenced
#ifdef PORT
    U32 mConquest84 = 0;                            // 84 The Art of Conquest's: the point of its unit that it's on
#endif

    static UString DAT_008d2130;
};

ASSERT_SIZE(EEE2DImpact, 0x84);

// EEE2DImpactBlood: the same in red, blended, and only if the option for blood is on.
class EEE2DImpactBlood : public EEE2DImpact {
public:
    EEE2DImpactBlood(EEUnit *unit, EEGraphicEffect *effect) : EEE2DImpact(unit, effect, kEffectImpactBlood) {}
    EEE2DImpactBlood(const GE3DPoint &location, EEGraphicEffect *effect) : EEE2DImpact(location, effect, kEffectImpactBlood) {}
    EEE2DImpactBlood() : EEE2DImpact(kEffectImpactBlood) {}
    virtual ~EEE2DImpactBlood() {}
    virtual S32 Slot18();

private:
};

ASSERT_SIZE(EEE2DImpactBlood, 0x84);

#endif
