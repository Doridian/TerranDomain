// EEAMiniMap: a click on the small map (from RTTI).
#ifndef EE_EEAMINIMAP_H
#define EE_EEAMINIMAP_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GETransformation.h"

class EEAMiniMap : public EEAction {
public:
    // mKind (our names)
    enum {
        kLook,
        kOrder
    };

    EEAMiniMap() : mKind(kLook) {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void FUN_00403542();            // sends the selected units there
    void FUN_0040373e();            // moves the camera there

    static GETransformation DAT_008cf4a0;           // from the small map to the world

    GE2DPoint mPoint;               // c  on the small map
    S32 mKind;                      // 14
    union {
        U32 mModifierState;         // 18 the keys that are held, ISKeyboard's (our name)
        struct {
            U32 mIsQueued : 1;      // shift: after the units' other orders
            U32 mIsNotForced : 1;   // control: and they fight on the way
        };
    };
};

ASSERT_SIZE(EEAMiniMap, 0x1c);

#endif
