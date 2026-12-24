// ISEntity: what a device consists of: a key, a button or an axis (lle's
// exports). Abstract.
#ifndef LLE_ISENTITY_H
#define LLE_ISENTITY_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "UString.h"
#include "UWideString.h"

struct ISCalibration;           // nothing has one: SetCalibration always fails

class LLE_API ISEntity {
public:
    virtual S32 GetDirectionNames(UString &first, UString &second) const = 0;
    virtual const UWideString &GetName() const = 0;
    virtual S32 GetNormalizedValue() const = 0;
    virtual S32 GetValue() const = 0;
    // which of these two is first isn't certain, nor for the two setters: the
    // functions behind them are the same
    virtual bool IsAnalog() const = 0;
    virtual bool IsCalibrated() const = 0;
    // since the last refresh
    virtual bool JustDoublePressed() = 0;
    virtual bool JustPressed() = 0;
    virtual bool JustUnpressed() = 0;
    virtual U32 JustPressedAmount() = 0;
    virtual U32 JustUnpressedAmount() = 0;
    virtual bool NeedsCalibration() const = 0;
    virtual S32 SetCalibration(ISCalibration &calibration) = 0;
    virtual S32 SetMode(U32 mode) = 0;

protected:
    friend class ISKeyboard;
    friend class ISMouse;

    ISEntity() {}
    virtual ~ISEntity() {}

    virtual void CheckForDoublePress() = 0;
};

ASSERT_SIZE(ISEntity, 0x4);

#endif
