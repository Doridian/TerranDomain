// EESEAPaintMoutains: units are taken away where the brush was in the scenario editor (from RTTI, with
// the original's spelling).
#ifndef EE_EESEAPAINTMOUTAINS_H
#define EE_EESEAPAINTMOUTAINS_H

#include "../common/StaticAssert.h"
#include "EESEAPaint.h"

#include <deque>

class EESEAPaintMoutains : public EESEAPaint {
public:
    EESEAPaintMoutains();
    virtual ~EESEAPaintMoutains() {}

    virtual void FUN_0040164c();
    virtual bool FUN_00598362(S32 left, S32 top, S32 right, S32 bottom);

private:
    std::deque<EEPaintBox> mBoxes;          // c  (our name)
};

ASSERT_SIZE(EESEAPaintMoutains, 0x20);

#endif
