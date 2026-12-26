// EEACalamity: the player chooses where a priest or prophet casts a calamity (from RTTI).
#ifndef EE_EEACALAMITY_H
#define EE_EEACALAMITY_H

#include "../common/StaticAssert.h"
#include "../lle/NEMessage.h"
#include "EEAction.h"
#include "EEUnitClass.h"

class EECalamityClass;
class GE2DPoint;

class EEACalamity : public EEAction {
public:
    EEACalamity() : mCalamity(NULL)
    {
        mMessage = NULL;
        mTechnology = kNoTechnology;
        mTargetID = 0;
        mUnitID = 0;
        mX = 0;
        mY = 0;
        mReason = 1;
    }
    virtual ~EEACalamity()
    {
        if (mMessage != NULL)
            mMessage->Dereference();
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void FUN_004aef89(U32 unitID);                  // mUnitID
    void FUN_00401b59(const GE2DPoint &mouse);      // casts it there: posts this
    S32 FUN_00401c47(const GE2DPoint &mouse);       // why it can't be cast there, 0 if it can

    NEMessage *mMessage;            // c  the order, NULL once it's sent
    EECalamityClass *mCalamity;     // 10
    S32 mTechnology;                // 14 what makes it
    U32 mTargetID;                  // 18 the unit under the mouse
    U32 mUnitID;                    // 1c who casts it
    S32 mX;                         // 20 the tile under the mouse
    S32 mY;                         // 24
    S32 mReason;                    // 28 what FUN_00401c47 found
};

ASSERT_SIZE(EEACalamity, 0x2c);

#endif
