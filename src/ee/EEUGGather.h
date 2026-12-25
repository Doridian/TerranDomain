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
    EEUGGather(EEUnit *resource, EEComplexUnit *storage, bool unknown1c);
    virtual ~EEUGGather();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual bool FUN_004c207b(S32 *state)
    {
        if (!mUnknown4)
            *state = kStateIdle;
        return mUnknown4;
    }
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
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);
    virtual void FUN_0060d7a5(EEComplexUnit *unit);
    virtual GE3DPoint &FUN_006129e2() { return mActualDestination; }

    bool FUN_0060fa29(EEComplexUnit *unit);
    EEUnit *GetResourceTarget() const { return mResourceTarget; }
    EEComplexUnit *GetStorageTarget() const { return mStorageTarget; }
    void FUN_0060fcb8(EEComplexUnit *unit);                         // state FindNewResource
    void FUN_0060fd4b(EEComplexUnit *unit);                         // state FindFarm
    void FUN_0060fdca(EEComplexUnit *unit);                         // states FindStorage and FindNewStorage
    bool FUN_0060fe7e(EEComplexUnit *unit);                         // finds mWaitingArea
    void FUN_0061029e(EEComplexUnit *unit);                         // state GatherResource
    void FUN_006106f9(EEComplexUnit *unit);                         // state MoveToResource
    void FUN_00610a3d(EEComplexUnit *unit);                         // state MoveToStorage
    void FUN_00610bb6(EEComplexUnit *unit);                         // state MoveToWaitingArea
    EEComplexUnit *FUN_00610d72(EEComplexUnit *unit);               // a granary near that isn't built yet
    void FUN_00610e1a(EEComplexUnit *unit);                         // state NotifyWaitingCitizen
    bool FUN_00610e56(EEComplexUnit *unit, EEUnit *resource);       // whether there's room for one more at it
    bool FUN_006111be(EEComplexUnit *unit);
    bool FUN_00611243(const GE3DPoint &location, EEComplexUnit *unit);
    void FUN_0061133c(EEUnit *resource);                            // mResourceTarget
    void FUN_0061135d(EEComplexUnit *storage);                      // mStorageTarget
    bool FUN_0061137e(EEComplexUnit *unit);
    bool FUN_006113bd(const GE3DPoint &location, EEComplexUnit *unit);
    void FUN_00611946(EEComplexUnit *unit);                         // state WaitForOpenPosition

    static const UString sDataStringID;

    GE3DPoint mWaitingArea;             // 20  "Waiting Area"
    GE3DPoint mActualDestination;       // 2c  "Actual Destination"
    EEUnit *mResourceTarget;            // 38  "Resource Target ID"; its id while loading
    EEComplexUnit *mStorageTarget;           // 3c  "Storage Target ID"; the same
    bool mIsGathering;                  // 40  "Gathering Flag"
    bool mIsWaiting;                    // 41  "Waiting Flag"
};

ASSERT_SIZE(EEUGGather, 0x44);

#endif
