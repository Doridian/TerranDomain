// EEAIPathArea: an area of a continent for the path finding, a forest for one.
// It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIPATHAREA_H
#define EE_EEAIPATHAREA_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIArea.h"

#include <vector>

class EEAIPathArea : public EEAIArea {
public:
    void FUN_0042c935(const U2DPoint<S32> &tile, S32 least, S32 most);

    std::vector<U16> mUnknown68;                // 68
    U16 mUnknown78;                             // 78
    U16 mID;                                    // 7a
    U32 mUnknown7c;                             // 7c a time
    U16 mUnknown80;                             // 80  of a forest: the mID of the area it is in?
    U16 mNumber;                                // 82
    U16 mUnknown84;                             // 84
    U16 mUnknown86;                             // 86
};

ASSERT_SIZE(EEAIPathArea, 0x88);

#endif
