// EEPGSFormManager: what the form of the statistics after a game knows (from RTTI). Nothing is known to read it.
#ifndef EE_EEPGSFORMMANAGER_H
#define EE_EEPGSFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../lle/UGraph.h"
#include "../lle/UIFormManager.h"

class EEPGSFormManager : public UIFormManager {
public:
    EEPGSFormManager();
    virtual ~EEPGSFormManager();

private:
    UGraph mGraph4;               // 4
    UGraph mGraph60;              // 60
    UGraph mGraphbc;              // bc
    UGraph mGraph118;             // 118
    UGraph mGraph174;             // 174
    UGraph mGraph1d0;             // 1d0
    UGraph mGraph22c;             // 22c
    UGraph mGraph288;             // 288
    UGraph mGraph2e4;             // 2e4
    U32 mUnknown340[2];         // 340
    S32 mUnknown348;            // 348
    U32 mUnknown34c;            // 34c
};

ASSERT_SIZE(EEPGSFormManager, 0x350);

#endif
