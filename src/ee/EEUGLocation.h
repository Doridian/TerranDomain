// EEUGLocation: an order to go somewhere. "Units\EEUGLocation.cpp".
#ifndef EE_EEUGLOCATION_H
#define EE_EEUGLOCATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;
class GE2DPoint;

class EEUGLocation : public EEUnitGoal {
public:
    EEUGLocation(float x, float y, float z, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                 bool isAutoWaypoint, unsigned char groupPathState);
    EEUGLocation(const GE2DPoint &location, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                 bool isAutoWaypoint, unsigned char groupPathState);
    EEUGLocation(const GE3DPoint &location, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                 bool isAutoWaypoint, unsigned char groupPathState);
    EEUGLocation(bool unknown1c, bool isForcedMove, bool isAutoWaypoint, unsigned char groupPathState);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by) {}
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return true; }

    bool FUN_00614f52(EEComplexUnit *unit);                         // turns the unit to mYaw; whether it is

    static const UString sDataStringID;

    float GetYaw() const { return mYaw; }
    bool GetIsForcedMove() const { return mIsForcedMove; }
    bool GetShouldFace() const { return mShouldFace; }
    void SetGroupPathState(unsigned char state) { mGroupPathState = state; }

    GE3DPoint mLocation;                // 20  "Location"
    float mYaw;                         // 2c  "Yaw"
    bool mIsForcedMove;                 // 30  "Forced Move Flag"
    bool mShouldFace;                   // 31  "Should Face Flag"
    bool mIsAutoWaypoint;               // 32  "Is Auto Waypoint Flag"
    bool mUseGroupMovement;             // 33  "Use Group Movement Flag"
    unsigned char mGroupPathState;      // 34  "Group Path State"
};

ASSERT_SIZE(EEUGLocation, 0x38);

#endif
