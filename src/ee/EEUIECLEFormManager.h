// EEUIECLEFormManager: what the form of the chat's log knows: the last lines (from RTTI).
#ifndef EE_EEUIECLEFORMMANAGER_H
#define EE_EEUIECLEFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIFormManager.h"
#include "Class_005c2cc2.h"

#include <deque>

class EEUIECLEFormManager : public UIFormManager {
public:
    EEUIECLEFormManager();                      // 005c2b1e
    virtual ~EEUIECLEFormManager();             // 005c2b5a

    std::deque<Class_005c2cc2> mLines;          // 4
};

ASSERT_SIZE(EEUIECLEFormManager, 0x18);

#endif
