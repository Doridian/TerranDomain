// EEE3DIcon: a model that floats over a unit or a place and turns, larger and smaller by
// turns, as the mark of an objective. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DICON_H
#define EE_EEE3DICON_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

#include <vector>

class EEOrbital;

const U32 kEffectIcon = 2;                          // the mKind of these (our name)

class EEE3DIcon : public EEEffect3D {
public:
    EEE3DIcon(EEUnit *unit, EEGraphicEffect *effect, const GE3DPoint *location, U32 kind);     // at the place, if there is one
    EEE3DIcon(U32 kind);
    virtual ~EEE3DIcon();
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
    virtual void FUN_004e8c34(const GE3DPoint &location);      // moves it, if it isn't at a unit
    float GetSize() const { return mSize; }         // (our name)
    U32 GetFrameTime() const { return mFrameTime; } // (our name)
    U32 GetFrame() const { return mFrame; }         // (our name)

protected:
    void FUN_004e8987();                            // clears it
    void FUN_004e9107();                            // goes where it is to be

    GE3DPoint mLocation;                            // 74 the place
    std::vector<EEOrbital *> mOrbitals;              // 80 its own: they turn by themselves
    std::vector<float> mDrawnAngles;                // 90 theirs, as the last tick left them, for the graphics thread
    EEGraphicObject *mGraphic;                      // a0 referenced
    GETransformation mDrawnTransformation;          // a4
    float mTime;                                    // e4 since its frame began, in ms
    float mSize;                                    // e8 between two of the effect's
    float mAge;                                     // ec in ms
    float mDrawnFraction;                           // f0 how much of the frame's time is over
    U32 mFrame;                                     // f4
    U32 mDrawnFrame;                                // f8
    U32 mFrameCount;                                // fc
    U32 mFrameTime;                                 // 100 in ms
    S32 mOrbitalCount;                              // 104
    bool mIsAtUnit;                                 // 108
    bool mIsShrinking;                              // 109
};

ASSERT_SIZE(EEE3DIcon, 0x10c);

#endif
