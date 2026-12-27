// EEOrbital: a part of a model that turns by itself, at the speed its name
// says.
#ifndef EE_EEORBITAL_H
#define EE_EEORBITAL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"

class GEModel;

class EEOrbital {
public:
    EEOrbital(GEModel *model)
    {
        mModel = NULL;
        mSpeed = 0.0f;
        mAngle = 0.0f;
        FUN_005f8e8a(model);
    }
    EEOrbital(const EEOrbital &other)
    {
        mModel = other.mModel;
        mSpeed = other.mSpeed;
        mAngle = other.mAngle;
    }
    virtual ~EEOrbital() {}

    static bool FUN_005f8e3f(GEModel *model);       // whether its name makes it one

    void FUN_005f8e8a(GEModel *model);              // the speed, from the model's name
    GEModel *GetModel() const { return mModel; }    // (our name)
    float GetAngle() const { return mAngle; }
    void SetAngle(float angle) { mAngle = angle; }
    void FUN_005f8fcc();                            // turns it for a tick

private:
    GEModel *mModel;
    float mSpeed;                                   // in radians
    float mAngle;                                   // from -pi to pi

    // what the names of such parts begin with; then comes the speed in degrees and a _
    static UString DAT_009416b8;
    static UString DAT_009416a8;
};

ASSERT_SIZE(EEOrbital, 0x10);

#endif
