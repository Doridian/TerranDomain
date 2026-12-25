// EEUGPatrol: an order to go from flag to flag and back. "Units\EEUGPatrol.cpp".
#ifndef EE_EEUGPATROL_H
#define EE_EEUGPATROL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEPPatrolGroup.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEPPatrolGroup;
class EEUnit;

class EEUGPatrol : public EEUnitGoal {
public:
    EEUGPatrol(bool unknown1c);
    EEUGPatrol(EEPPatrolGroup *group, EEComplexUnit *point, bool unknown1c);
    virtual ~EEUGPatrol();
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by) {}
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return true; }

    EEComplexUnit *GetCurrentPatrolPoint() const { return mCurrentPatrolPoint; }
    EEPPatrolGroup *GetPatrolGroup() const { return mPatrolGroup; }
    void FUN_0055d8e5(EEPPatrolGroup *group)                        // changes the group
    {
        if (mPatrolGroup != NULL)
            mPatrolGroup->Dereference();
        mPatrolGroup = group;
        if (mPatrolGroup != NULL)
            mPatrolGroup->Reference();
    }

    static const UString sDataStringID;

    EEPPatrolGroup *mPatrolGroup;       // 20  "Patrol Group ID"; its id while loading
    EEComplexUnit *mCurrentPatrolPoint; // 24  "Current Patrol Point", a flag; the same
    bool mGoingForward;                 // 28  "Going Forward Flag"
};

ASSERT_SIZE(EEUGPatrol, 0x2c);

#endif
