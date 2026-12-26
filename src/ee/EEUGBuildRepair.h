// EEUGBuildRepair: an order to build or repair something. "Units\EEUGBuildRepair.cpp".
#ifndef EE_EEUGBUILDREPAIR_H
#define EE_EEUGBUILDREPAIR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEPlayer;
class EETechTreeNode;
class EEUnit;
class EEUnitClass;

class EEUGBuildRepair : public EEUnitGoal {
public:
    EEUGBuildRepair(bool unknown1c) : EEUnitGoal(kGoalBuildRepair, unknown1c)
    {
        mPlayer = NULL;
        mTargetUnit = NULL;
        mTargetClass = NULL;
        mTargetTechTreeNode = NULL;
        mTargetTechTreeID = 100000;
        mTargetType = 0;
        mTargetScale = 0;
        mAmountAddedToFirstTick = 0;
        mConstructionWorkerCountIncremented = false;
        mFirstTickAdjustmentMade = false;
    }
    EEUGBuildRepair(EEPlayer *player, EEUnit *target, bool unknown1c);
    virtual ~EEUGBuildRepair();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099() { return kStateMoveToRepairSite; }
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual void FUN_0060cace(EEComplexUnit *unit);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);
    virtual void FUN_0060d7a5(EEComplexUnit *unit);

    bool FUN_0060bc54(EEComplexUnit *unit);
    bool FUN_0060bd19(EEComplexUnit *unit);
    S32 FUN_0060bf56(EEComplexUnit *unit, bool);
    void FUN_0060c0f5(EEComplexUnit *unit);
    void FUN_0060c129(EEComplexUnit *unit);
    bool FUN_0060c927(EEComplexUnit *unit);
    void FUN_0060ca22();
    void FUN_0060cb04(EEComplexUnit *unit);
    EEUnit *GetTargetUnit() const { return mTargetUnit; }           // (our name)
    bool FUN_0060cdcf();
    bool FUN_0060ced6();
    bool FUN_0060d12a();
    void FUN_0060d36c(EEComplexUnit *unit);
    void FUN_0060d4d0(EEComplexUnit *unit);
    void FUN_0060dab4(EEComplexUnit *unit);
    void FUN_0060e268(const GE2DPoint &center);                     // mTargetCenter
    void FUN_0060e284();                                            // mTargetLocation: the center

    static const UString sDataStringID;

    GE3DPoint mTargetLocation;                  // 20  "Target Location"
    GE3DPoint mTargetCenter;                    // 2c  "Target Center"
    EEPlayer *mPlayer;                          // 38  "Player Number"
    EEUnit *mTargetUnit;                        // 3c  "Target Unit ID"; its id while loading
    EEUnitClass *mTargetClass;                  // 40  "Target Class"
    EETechTreeNode *mTargetTechTreeNode;        // 44  "Target Tech Tree Node ID"
    S32 mTargetTechTreeID;                      // 48  "Target Tech Tree ID", 100000 for none
    S32 mTargetType;                            // 4c  "Target Type", the class's index
    S32 mTargetScale;                           // 50  "Target Scale", in tiles
    S32 mAmountAddedToFirstTick;                // 54  "Amount added to First Tick"
    bool mConstructionWorkerCountIncremented;   // 58  "Construction Worker Count Incremented Flag"
    bool mFirstTickAdjustmentMade;              // 59  "First Tick Adjustment Made Flag"
    bool mIsRepair;                             // 5a  "Is Repair Flag"
};

ASSERT_SIZE(EEUGBuildRepair, 0x5c);

#endif
