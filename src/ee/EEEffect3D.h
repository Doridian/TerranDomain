// EEEffect3D: an effect that is a model. "Empire Earth\\Graphics Thread\\EEEffect3D.cpp".
#ifndef EE_EEEFFECT3D_H
#define EE_EEEFFECT3D_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GETransformation.h"
#include "../lle/UString.h"
#include "EEEffect.h"

class RTSTile;

class EEEffect3D : public EEEffect {
public:
    EEEffect3D(EEUnit *unit, EEGraphicEffect *effect, U32 kind, bool keepsUnit) : EEEffect(unit, effect, kind, keepsUnit), mRadius(0.0f) {}
    EEEffect3D(U32 kind) : EEEffect(kind, false) {}
    virtual ~EEEffect3D() {}
    virtual S32 FUN_004f8512(List *lists);          // whether the camera sees it
    virtual void FUN_004f8b6c();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual bool FUN_004fac04(RTSTile *tile);       // whether the player sees it when it's there

    void SetTransformation(const GETransformation &transformation)      // (our name)
    {
        mTransformation = transformation;
        FUN_004f9927(transformation);
    }

    float GetRadius() const { return mRadius; }                         // (our names)
    void SetRadius(float radius) { mRadius = radius; }

protected:
    void FUN_004fac1c(EEUnit *unit, EEGraphicEffect *effect);
    void FUN_004fac39();
    void FUN_004fac4c();

    GETransformation mTransformation;               // 30
    float mRadius;                                  // 70

private:
    static UString DAT_008d2690;
};

ASSERT_SIZE(EEEffect3D, 0x74);

#endif
