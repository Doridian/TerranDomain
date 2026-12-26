// EEABuild: the player places a building, a wall or a gate (from RTTI).
#ifndef EE_EEABUILD_H
#define EE_EEABUILD_H

#include "../common/StaticAssert.h"
#include "../lle/NEMessage.h"
#include "EEAction.h"
#include "EEUnitClass.h"

class GE2DPoint;

class EEABuild : public EEAction {
public:
    EEABuild()
    {
        mMessage = NULL;
        mTechnology = kNoTechnology;
        mIsQueued = false;
    }
    virtual ~EEABuild()
    {
        if (mMessage != NULL)
            mMessage->Dereference();
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    // these post it, if the player can build it
    void FUN_004017e3(const GE2DPoint &point);                          // a building around a point
    void FUN_004018c7(const GE2DPoint &point, S32 direction);           // a gate
    void FUN_00401934(const GE2DPoint &start, const GE2DPoint &end);    // a wall

    NEMessage *mMessage;            // c  the order, NULL once it's sent
    S32 mTechnology;                // 10 what makes the building
    bool mIsQueued;                 // 14 after the citizens' other orders
};

ASSERT_SIZE(EEABuild, 0x18);

#endif
