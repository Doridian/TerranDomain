// FSRestorable: what can be saved and loaded again (lle's exports). Abstract.
#ifndef LLE_FSRESTORABLE_H
#define LLE_FSRESTORABLE_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class ESChecksum;
class FSFile;

class LLE_API FSRestorable {
public:
    virtual void GetChecksum(ESChecksum &) const {}
    // Load's and Save's names are ours. The version is the class's own.
    virtual S32 Load(U32 majorVersion, U32 minorVersion, FSFile *file) = 0;
    virtual S32 RepairPointers(U32, U32) { return 0; }
    virtual S32 Save(U32 majorVersion, U32 minorVersion, FSFile *file) = 0;
};

ASSERT_SIZE(FSRestorable, 4);

#endif
