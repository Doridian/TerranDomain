// EEACenterCamera: the camera goes to a unit or a tile (from RTTI).
#ifndef EE_EEACENTERCAMERA_H
#define EE_EEACENTERCAMERA_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "../lle/GE3DPoint.h"

class EEUnit;

class EEACenterCamera : public EEAction {
public:
    EEACenterCamera() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    // these post it
    void FUN_00401f3e(U32 x, U32 y);
    void FUN_00401fa1(EEUnit *unit);

    GE3DPoint mPoint;               // c
    U32 mUnitID;                    // 18 an orbital that the camera is to follow, or kNoUnit
};

ASSERT_SIZE(EEACenterCamera, 0x1c);

#endif
