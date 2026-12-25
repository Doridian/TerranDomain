// EEUGLoadTransport: an order to get into a transport. "Units\EEUGLoadTransport.cpp".
#ifndef EE_EEUGLOADTRANSPORT_H
#define EE_EEUGLOADTRANSPORT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUGLoadContainer.h"

class EEComplexUnit;

class EEUGLoadTransport : public EEUGLoadContainer {
public:
    EEUGLoadTransport(EEComplexUnit *container, const UReferenceContainer<EEComplexUnit *> &units,
                      const U2DPoint<S32> &containerTile, const U2DPoint<S32> &unitTile, float distance,
                      bool unknown1c);
    EEUGLoadTransport(EEComplexUnit *container, std::vector<EEComplexUnit *> &units, bool unknown1c);
    EEUGLoadTransport(bool unknown1c);
    virtual ~EEUGLoadTransport();
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual S32 FUN_006147d9();
    virtual S32 FUN_006147e3();
    virtual bool FUN_00614a1f(EEComplexUnit *unit);
    virtual S32 FUN_006143ca();
    virtual S32 FUN_006143d7();
    virtual bool FUN_00614484(EEComplexUnit *unit);
    virtual void FUN_0061416e();
    virtual void FUN_006141b6();

    static const UString sDataStringID;
};

ASSERT_SIZE(EEUGLoadTransport, 0x68);

#endif
