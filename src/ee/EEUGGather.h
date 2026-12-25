// EEUGGather: an order to gather from something, and to bring it to a building.
// "Units\EEUGGather.cpp".
#ifndef EE_EEUGGATHER_H
#define EE_EEUGGATHER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;

class EEUGGather : public EEUnitGoal {
public:
    EEUGGather(bool unknown1c) : EEUnitGoal(kGoalGather, unknown1c)
    {
        mResourceTarget = NULL;
        mStorageTarget = NULL;
        mIsGathering = false;
        mIsWaiting = false;
    }
    EEUGGather(EEUnit *resource, EEUnit *storage, bool unknown1c);
    virtual ~EEUGGather();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual bool FUN_004c207b(S32 *state);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00611065(EEComplexUnit *unit);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEUnit *unit, EEUnit *other, EEUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);
    virtual void FUN_0060d7a5(EEComplexUnit *unit);
    virtual GE3DPoint &FUN_006129e2();

    static const UString sDataStringID;

    GE3DPoint mWaitingArea;             // 20  "Waiting Area"
    GE3DPoint mActualDestination;       // 2c  "Actual Destination"
    EEUnit *mResourceTarget;            // 38  "Resource Target ID"; its id while loading
    EEUnit *mStorageTarget;             // 3c  "Storage Target ID"; the same
    bool mIsGathering;                  // 40  "Gathering Flag"
    bool mIsWaiting;                    // 41  "Waiting Flag"
};

ASSERT_SIZE(EEUGGather, 0x44);

#endif
