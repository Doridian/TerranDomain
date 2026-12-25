// EEAutoPathRequest: a search for a way that waits in the path manager's queue,
// and what it found. docs/PATHFINDING.md. It isn't decompiled yet, but for its layout.
#ifndef EE_EEAUTOPATHREQUEST_H
#define EE_EEAUTOPATHREQUEST_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"
#include "Passable.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEAutoPathRequest : public UReferenceCounter {
public:
    EEAutoPathRequest(S32 id, U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                      const Passable_0061e60c &passable);
    virtual ~EEAutoPathRequest();

    std::vector<U2DPoint<S32> > mWay;   // 8   a tile of each subsector on the way
    Passable_0061e60c mPassable;        // 18
    U2DPoint<S32> mFrom;               // 30
    U2DPoint<S32> mTo;                 // 38
    U32 mPlayer;                        // 40
    S32 mID;                            // 44
    U32 mUnknown48;                     // 48
    bool mIsDone;                       // 4c
};

ASSERT_SIZE(EEAutoPathRequest, 0x50);

#endif
