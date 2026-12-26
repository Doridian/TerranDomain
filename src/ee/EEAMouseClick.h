// EEAMouseClick: a click of the mouse in the world (from RTTI).
#ifndef EE_EEAMOUSECLICK_H
#define EE_EEAMOUSECLICK_H

#include "../common/StaticAssert.h"
#include "../lle/NEMessage.h"
#include "EEAction.h"

class EEGroup;

class EEAMouseClick : public EEAction {
public:
    // what is done with what's selected already (our names); neither: it's no longer
    enum {
        kAdds = 1,
        kAddsOrRemoves = 2
    };

    // for an order (our names)
    enum {
        kIsQueued = 1,
        kIsNotForced = 2
    };

    EEAMouseClick() : mMessage(NULL) {}
    virtual ~EEAMouseClick()
    {
        if (mMessage != NULL)
            mMessage->Dereference();
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
    // the right button: an order for the selected units, by what is there. The place is in the world;
    // without isOnMap only an order about a unit is possible
    virtual void FUN_00403cf1(float x, float y, bool isOnMap, U32 flags, bool shouldFace, float yaw,
                              bool useGroupMovement);

    // the order to load the selected units into another's, or that one into theirs; NULL without
    NEMessage *FUN_00403ade(EEGroup *selection, U32 kind, U32 unitID);
    void FUN_00403c1e(U32 flags);               // the left button: selects what is there

    NEMessage *mMessage;            // c  the order, NULL once it's sent
};

ASSERT_SIZE(EEAMouseClick, 0x10);

#endif
