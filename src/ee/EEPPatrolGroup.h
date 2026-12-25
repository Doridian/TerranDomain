// EEPPatrolGroup: the flags of a patrol, which a player has. It isn't
// decompiled yet: this is only what orders need of it.
#ifndef EE_EEPPATROLGROUP_H
#define EE_EEPPATROLGROUP_H

#include <vector>

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

class EEComplexUnit;

class EEPPatrolGroup : public UReferenceCounter {
public:
    EEPPatrolGroup();
    virtual ~EEPPatrolGroup();

    EEComplexUnit *FUN_005526e3(S32 x, S32 y);              // the flag nearest a tile
    EEComplexUnit *FUN_0055274c(EEComplexUnit *point);      // the flag after one, NULL at the end; the first after NULL
    EEComplexUnit *FUN_00552879(EEComplexUnit *point);      // the flag before one, NULL at the start
    EEComplexUnit *FUN_0055d8ca();                          // the last flag
    U32 FUN_006159be() const { return mPoints.size(); }

    std::vector<EEComplexUnit *> mPoints;                   // 8
    U32 mID;                                                // 18
    bool mIsLoop;                                           // 1c after the last flag comes the first
    bool mUnknown1d;                                        // 1d
};

ASSERT_SIZE(EEPPatrolGroup, 0x20);

#endif
