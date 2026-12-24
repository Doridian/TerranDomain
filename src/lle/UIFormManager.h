// UIFormManager: what a form can be given to delete with it: ee has a class for
// many of its forms, which does their work (lle's exports).
#ifndef LLE_UIFORMMANAGER_H
#define LLE_UIFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

class LLE_API UIFormManager {
public:
    UIFormManager() {}
    virtual ~UIFormManager() {}
};

ASSERT_SIZE(UIFormManager, 4);

#endif
