// EESEUICCommandUnits: the view of the world as a control in the scenario editor (from RTTI): the
// right button held turns the selected units, and pressed on a unit it deletes that.
#ifndef EE_EESEUICCOMMANDUNITS_H
#define EE_EESEUICCOMMANDUNITS_H

#include "../common/StaticAssert.h"
#include "EEUICCommandUnits.h"

class EESEARotateUnits;

class EESEUICCommandUnits : public EEUICCommandUnits {
public:
    EESEUICCommandUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click);
    virtual ~EESEUICCommandUnits();

protected:
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonUp();

public:
    virtual void FUN_00641c7f(const GE2DPoint &mouse);  // units can always be told where to look

private:
    EESEARotateUnits *mRotate;      // d0  (our name)
};

ASSERT_SIZE(EESEUICCommandUnits, 0xd4);

#endif
