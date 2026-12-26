// EEALasso: the player selects what is in a rectangle (from RTTI).
#ifndef EE_EEALASSO_H
#define EE_EEALASSO_H

#include "../common/StaticAssert.h"
#include "../lle/NEMessage.h"
#include "EEAction.h"

class GERectangle;

class EEALasso : public EEAction {
public:
    EEALasso() { mMessage = NULL; }
    virtual ~EEALasso()
    {
        if (mMessage != NULL)
            mMessage->Dereference();
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    // posts it. flags: EEAMouseClick's. unitID: with kind df, one of the patrol to select
    void FUN_0040337d(const GERectangle &rectangle, U32 flags, U32 kinds, U32 unitID);

    NEMessage *mMessage;            // c  the order, NULL once it's sent
};

ASSERT_SIZE(EEALasso, 0x10);

#endif
