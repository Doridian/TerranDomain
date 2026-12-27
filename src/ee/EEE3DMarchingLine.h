// EEE3DMarchingLine: a line that fades from place to place, or unit to unit, as the mark of
// an objective. In spite of its name nothing marches. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DMARCHINGLINE_H
#define EE_EEE3DMARCHINGLINE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"
#include "EEEffect3D.h"

#include <vector>

const U32 kEffectMarchingLine = 45;                 // the mKind of these (our name)

class EEE3DMarchingLine : public EEEffect3D {
public:
    EEE3DMarchingLine(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect);
    EEE3DMarchingLine();                            // to be loaded
    virtual ~EEE3DMarchingLine();
    virtual S32 Slot10();
    virtual S32 Slot18() { return keseOK; }
    virtual void FUN_004f9a02(EEUnit *unit, EEUnit *other);
    virtual S32 FUN_004f8512(List *lists);
    virtual void FUN_004f8b6c();
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual void FUN_004f9927(const GETransformation &transformation);
    virtual void FUN_004f984d(const GE3DPoint &location);
    virtual S32 Slot4c();
    virtual bool FUN_004ea2dc(const GE3DPoint &from);   // false: it's at a unit
    virtual bool FUN_004ea305(const GE3DPoint &to);

private:
    static const float DAT_0082b9cc;                // how far apart the points on the way are

    void FUN_004e9cd9();                            // it begins
    void FUN_004e9d09(const GE3DPoint &from, const GE3DPoint &to);  // adds it to the map's regions on the way
    void FUN_004ea048();                            // takes it out of them

    std::vector<U2DPoint<S32> > mRegions;           // 74 of the map's mEffectRegions, besides its own one
    GE3DPoint mFrom;                                // 84
    GE3DPoint mTo;                                  // 90
    GE3DPoint mDrawnFrom;                           // 9c as the last tick left them, for the graphics thread
    GE3DPoint mDrawnTo;                             // a8
    GE3DPoint mCamera;                              // b4
    EEGraphicObject *mGraphic;                      // c0 referenced
    union {
        EEUnit *mFromUnit;                          // c4 where it begins, referenced; NULL: at mFrom
        U32 mFromUnitID;                            //    while it's loaded
    };
    union {
        EEUnit *mToUnit;                            // c8 and ends
        U32 mToUnitID;
    };
    float mUnknowncc;                               // cc 0
    float mAge;                                     // d0 in ms
};

ASSERT_SIZE(EEE3DMarchingLine, 0xd4);

#endif
