// EEROGroundShadows: the shadows on the ground, a flat picture under each unit
// (docs/GRAPHICS.md). It also lists the units, for EEROUnits too.
#ifndef EE_EEROGROUNDSHADOWS_H
#define EE_EEROGROUNDSHADOWS_H

#include "EERenderObject.h"

class GEModel;

class EEROGroundShadows : public EERenderObject {
public:
    EEROGroundShadows();
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROGroundShadows();

    void FUN_00506c21(RenderLists::SimpleMap &objects);
    void FUN_00506d14(RenderLists::UnitMap &units);

    static void FUN_00506851();                     // makes the model for all shadows
    static void FUN_00506e94();                     // and lets go of it

    static GEModel *DAT_009128fc;                   // what a shadow's picture is on
};

ASSERT_SIZE(EEROGroundShadows, 4);

#endif
