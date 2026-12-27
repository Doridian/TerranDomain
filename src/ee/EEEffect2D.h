// EEEffect2D: an effect of flat pictures, each at its own place, which face the
// camera or lie on the ground. "Empire Earth\\Graphics Thread\\EEEffect2D.cpp".
#ifndef EE_EEEFFECT2D_H
#define EE_EEEFFECT2D_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEModel.h"
#include "../lle/UString.h"
#include "EEEffect.h"
#include "EEGraphicObject.h"

#include <vector>

const U32 kNotOnAPoint = 10000;                    // (our name)

// a picture of an effect
struct Picture_004fa864 {
    Picture_004fa864() : mGraphic(NULL), mPoint(0), mFrame(0), mDrawnFrame(0), mTime(0.0f), mIsOver(false) {}
    Picture_004fa864(const GE3DPoint &location, EEGraphicObject *graphic, U32 point)
    {
        mLocation = location;
        mGraphic = graphic;
        mPoint = point;
        mFrame = mGraphic->mFirstFrames[0];
        mTime = 0.0f;
        mDrawnFrame = 0;
        mIsOver = false;
    }

    GE3DPoint mLocation;
    EEGraphicObject *mGraphic;                  // c  referenced
    U32 mPoint;                                 // 10 of the unit's trails of damage, or kNotOnAPoint
    U32 mFrame;                                 // 14 of its texture
    U32 mDrawnFrame;                            // 18 the same as the last tick left it, for the graphics thread
    float mTime;                                // 1c since that frame began, in ms
    bool mIsOver;                               // 20
};

ASSERT_SIZE(Picture_004fa864, 0x24);

class EEEffect2D : public EEEffect {
public:
    EEEffect2D(EEUnit *unit, EEGraphicEffect *effect, GEModel *model, U32 kind, bool keepsUnit)
        : EEEffect(unit, effect, kind, keepsUnit)
    {
        mModel = model;
        if (mModel != NULL)
            mModel->Reference();
        mRadius = 0.0f;
    }
    EEEffect2D(GEModel *model, U32 kind, bool keepsUnit) : EEEffect(kind, keepsUnit)
    {
        mModel = model;
        if (mModel != NULL)
            mModel->Reference();
        mRadius = 0.0f;
    }
    virtual ~EEEffect2D();
    virtual S32 FUN_004f8512(List *lists);          // whether the camera sees it
    virtual void FUN_004f8b6c();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);

    void FUN_004d8e4f(const GE3DPoint &location)
    {
        mLocation = location;
        FUN_004f984d(location);
    }

    void SetRadius(float radius) { mRadius = radius; }                  // (our name)

protected:
    // makes its pictures: one at each point of the unit's trail of damage that is the effect's kind, or one at the
    // unit. Those below the ground come above it by so much
    void FUN_004f9dfe(GE3DPoint &location, float &radius, float above);
    void FUN_004fa0e9(EEUnit *unit, EEGraphicEffect *effect, GEModel *model, bool keepsUnit);
    void FUN_004fa116(GEModel *model, bool keepsUnit);
    void FUN_004fa13b();

    std::vector<Picture_004fa864> mPictures;                 // 30
    GE3DPoint mLocation;                            // 40
    GEModel *mModel;                                // 4c referenced
    float mRadius;                                  // 50

private:
    static UString DAT_008d2678;
};

ASSERT_SIZE(EEEffect2D, 0x54);

#endif
