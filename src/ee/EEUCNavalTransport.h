// EEUCNavalTransport: a transport at sea (class type 18).
#ifndef EE_EEUCNAVALTRANSPORT_H
#define EE_EEUCNAVALTRANSPORT_H

#include "EEUCTransport.h"
#include "EEPhysicsModel.h"

class EEUCNavalTransport : public EEUCTransport {
public:
#ifdef PORT
    EEUCNavalTransport(DbObjectRow &row, S32 model = kPhysicsModelNaval) : EEUCTransport(row, model) {}
#else
    EEUCNavalTransport(DbObjectRow &row) : EEUCTransport(row, kPhysicsModelNaval) {}
#endif
    bool FUN_00607751(U16 from, U16 to);                    // whether a ship gets from one continent to another
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_00621259(EEUnit *unit);
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt);
    virtual void FUN_00608e52(EEUnit *container, const U2DPoint<S32> *toward, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt, U2DPoint<S32> *place);
    virtual bool FUN_00601e40(EEUnit *container, EEUnit *unit);
    virtual bool FUN_00609095(EEUnit *container, EEUnit *unit);
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);
    virtual bool FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle, GE3DPoint &location);  // where a unit goes to get in
    virtual void FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y);
};

ASSERT_SIZE(EEUCNavalTransport, 0x628);

#endif
