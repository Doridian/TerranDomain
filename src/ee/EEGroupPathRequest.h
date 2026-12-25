// EEGroupPathRequest: a search for a way that a group has asked for, and the units
// of the group that are to go it.
#ifndef EE_EEGROUPPATHREQUEST_H
#define EE_EEGROUPPATHREQUEST_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "Passable.h"

#include <algorithm>
#include <vector>

class EEAutoPathRequest;

class EEGroupPathRequest {
public:
    EEGroupPathRequest(EEAutoPathRequest *request, const std::vector<S32> &units, U32 unknown30);
    virtual ~EEGroupPathRequest();

    bool HasUnit(S32 id) const { return std::find(mUnits.begin(), mUnits.end(), id) != mUnits.end(); }
    void FUN_005e14bf(S32 id)           // a unit doesn't wait for it any more
    {
        std::vector<S32>::iterator found = std::find(mUnits.begin(), mUnits.end(), id);
        if (found != mUnits.end())
            mUnits.erase(found);
    }
    void FUN_005f6180();                // gives it up

    std::vector<S32> mUnits;            // 4   their ids
    Passable_0061e60c mPassable;        // 14
    EEAutoPathRequest *mRequest;        // 2c
    U32 mUnknown30;                     // 30  0
};

ASSERT_SIZE(EEGroupPathRequest, 0x34);

#endif
