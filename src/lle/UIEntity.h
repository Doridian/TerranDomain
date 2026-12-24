// UIEntity: what a form's groups consist of: a control or a hot key (lle's
// exports).
#ifndef LLE_UIENTITY_H
#define LLE_UIENTITY_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

// what GetType gives; the names are ours
enum {
    kEntityHotKey = 0,
    kEntityControl = 1
};

class LLE_API UIEntity {
protected:
    UIEntity(U32 type) { mType = type; }
    virtual ~UIEntity() {}

public:
    U32 GetType() const { return mType; }

private:
    U32 mType;
};

ASSERT_SIZE(UIEntity, 8);

#endif
