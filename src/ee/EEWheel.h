// EEWheel: a wheel of a unit's model, which turns with the way the unit goes.
#ifndef EE_EEWHEEL_H
#define EE_EEWHEEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComplexUnit;
class GEModel;
class UString;

class EEWheel {
public:
    EEWheel(GEModel *model);
    EEWheel(const EEWheel &other);
    virtual ~EEWheel();

    GEModel *GetModel() const { return mModel; }    // (our name)
    float GetAngle() const { return mAngle; }
    void SetAngle(float angle) { mAngle = angle; }
    static bool FUN_0062890f(GEModel *model);       // whether a part of a model is a wheel, by its name
    void FUN_00628935(EEComplexUnit *unit);         // turns it as far as the unit has gone

    static const UString sWheel;

    GEModel *mModel;                    // 4
    float mRadius;                      // 8
    float mAngle;                       // c
};

ASSERT_SIZE(EEWheel, 0x10);

#endif
