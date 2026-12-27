// EEE2DMarchingIcons: small pictures that go around a selected unit, along the
// edge of what its area effect reaches: EEE2DCircularMarchingIcons on a circle,
// EEE2DSquareMarchingIcons on a square. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DMARCHINGICONS_H
#define EE_EEE2DMARCHINGICONS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "../lle/UString.h"
#include "EEEffect2D.h"

const U32 kEffectSquareMarchingIcons = 15;          // the mKind of these (our names). Both kinds that are to
const U32 kEffectCircularMarchingIcons = 16;        // be loaded have the first

class EEE2DMarchingIcons : public EEEffect2D {
public:
    EEE2DMarchingIcons(U32 kind);                                   // to be loaded
    EEE2DMarchingIcons(EEUnit *unit, EEGraphicEffect *effect, U32 kind);
    virtual ~EEE2DMarchingIcons();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    // where the pictures are when the first is at an angle
    virtual void Slot54(float angle, std::vector<GE3DPoint> &points) = 0;
    virtual bool FUN_004dcef6(const GE3DPoint &offset);             // no other unit's effect of the kind reaches there
    virtual bool FUN_004dcfa5();                                    // whether it's over
    virtual bool FUN_004dcfe7(U32 &player);                         // whose unit it is
    virtual void FUN_004dd4d0();                                    // a tick

    S32 FUN_004dcfe0() const;                                       // how many pictures
    float FUN_004dd008() const;                                     // how far above the ground

protected:
    void FUN_005248d4();                            // does nothing
    float GetSpeed() const { return mSpeed; }       // (our name)

    std::vector<GE3DPoint> mPoints;                 // 54 from the unit
    std::vector<GE3DPoint> mDrawnPoints;            // 64 as the last tick left them, for the graphics thread
    S32 mAreaEffectKind;                            // 74 0 without
    S32 mAreaEffect;                                // 78 the number of the unit's area effect of that kind
    GE3DPoint mDrawnLocation;                       // 7c
    EEGraphicObject *mGraphic;                      // 88 referenced
    float mAngle;                                   // 8c of the first picture
    float mSpeed;                                   // 90 in a second
    U32 mCount;                                     // 94
    U32 mUnknown98;                                 // 98 0
    bool mIsShown;                                  // 9c

    // names of what is saved, used by none
    static UString DAT_008d21f8;
    static UString DAT_008d21e0;
    static UString DAT_008d21d0;
    static UString DAT_008d21c0;
    static UString DAT_008d21b0;
};

ASSERT_SIZE(EEE2DMarchingIcons, 0xa0);

class EEE2DCircularMarchingIcons : public EEE2DMarchingIcons {
public:
    EEE2DCircularMarchingIcons();                                   // to be loaded
    EEE2DCircularMarchingIcons(EEUnit *unit, EEGraphicEffect *effect);
    virtual void Slot54(float angle, std::vector<GE3DPoint> &points);

private:
    void FUN_004d83e8(float angle, std::vector<GE3DPoint> &points);     // adds one
};

ASSERT_SIZE(EEE2DCircularMarchingIcons, 0xa0);

class EEE2DSquareMarchingIcons : public EEE2DMarchingIcons {
public:
    EEE2DSquareMarchingIcons();                                     // to be loaded
    EEE2DSquareMarchingIcons(EEUnit *unit, EEGraphicEffect *effect);
    virtual ~EEE2DSquareMarchingIcons();
    virtual void Slot54(float angle, std::vector<GE3DPoint> &points);

private:
    void FUN_004e05da(float angle, std::vector<GE3DPoint> &points);     // adds one
};

ASSERT_SIZE(EEE2DSquareMarchingIcons, 0xa0);

#endif
