// EEUGLoadGarrison: an order to get into a building, or that makes what it holds
// something better. "Units\EEUGLoadGarrison.cpp".
#ifndef EE_EEUGLOADGARRISON_H
#define EE_EEUGLOADGARRISON_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUGLoadContainer.h"

class EEComplexUnit;
class EEUnit;

class EEUGLoadGarrison : public EEUGLoadContainer {
public:
    EEUGLoadGarrison(EEComplexUnit *container, const UReferenceContainer<EEComplexUnit *> &units,
                     const U2DPoint<S32> &containerTile, const U2DPoint<S32> &unitTile, float distance,
                     S32 garrisonCost, S32 garrisonUpgrade, bool isValid, bool unknown1c);
    EEUGLoadGarrison(EEComplexUnit *container, std::vector<EEComplexUnit *> &units, bool unknown1c);
    EEUGLoadGarrison(bool unknown1c);
    virtual ~EEUGLoadGarrison();
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual S32 FUN_006147d9();
    virtual S32 FUN_006147e3();
    virtual bool FUN_00614a1f(EEComplexUnit *unit);
    virtual S32 FUN_006143ca();
    virtual S32 FUN_006143d7();
    virtual bool FUN_00614484(EEComplexUnit *unit);
    virtual void FUN_0061416e();
    virtual void FUN_006141b6();

    void FUN_00614203();                                            // mGarrisonUpgrade and what it takes
    void FUN_006143ea();
    void FUN_006147b0();                                            // makes the container its upgrade

    static const UString sDataStringID;

    S32 mGarrisonUpgrade;               // 68  "Garrison upgrade": a unit class, 0 for none
    S32 mGarrisonCost;                  // 6c  "Garrison Cost"
    bool mIsValid;                      // 70  "Is Valid"
};

ASSERT_SIZE(EEUGLoadGarrison, 0x74);

#endif
