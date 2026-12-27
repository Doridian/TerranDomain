// EECPUnitRequirement: units that a group of the computer player's needs: how
// many, and of what class or kind. "EECPUnitRequirement" by its RTTI.
#ifndef EE_EECPUNITREQUIREMENT_H
#define EE_EECPUNITREQUIREMENT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUnitClass.h"

// EECPUnitRequirement::mKind (our names)
enum {
    kUnitsCounter = 0,                  // what counters the enemy's
    kUnitsMostNumerous = 1,             // what there are most of
    kUnitsSpecial = 2,                  // priests, prophets, heroes and aircraft carriers
    kUnitsSpecified = 3                 // the class, type of class or kind that it says
};

class EECPUnitRequirement {
public:
    EECPUnitRequirement()
        : mUnknown4(-1), mUnknown8(-1), mLeft(0), mCount(0), mClassType(kClassTypeCount), mUnitClass(0),
          mUnknown1c(23), mFamily(0), mKind(kUnitsCounter)
    {
    }
    EECPUnitRequirement(const EECPUnitRequirement &other)
    {
        mUnknown4 = other.mUnknown4;
        mUnknown8 = other.mUnknown8;
        mUnitClass = other.mUnitClass;
        mClassType = other.mClassType;
        mUnknown1c = other.mUnknown1c;
        mKind = other.mKind;
        mLeft = other.mLeft;
        mCount = other.mCount;
        mFamily = other.mFamily;
    }
    virtual ~EECPUnitRequirement() {}
    EECPUnitRequirement &operator=(const EECPUnitRequirement &other)
    {
        mUnknown4 = other.mUnknown4;
        mUnknown8 = other.mUnknown8;
        mUnitClass = other.mUnitClass;
        mClassType = other.mClassType;
        mUnknown1c = other.mUnknown1c;
        mKind = other.mKind;
        mLeft = other.mLeft;
        mCount = other.mCount;
        mFamily = other.mFamily;
        return *this;
    }

    void Clear()                        // ee:0045185d (our name)
    {
        mUnknown4 = -1;
        mUnknown8 = -1;
        mClassType = kClassTypeCount;
        mUnitClass = 0;
        mUnknown1c = 23;
        mFamily = 0;
        mKind = kUnitsCounter;
        mLeft = 0;
        mCount = 0;
    }
    void Took()                         // one of them was found (our name)
    {
        mLeft = mLeft - 1 > 0 ? mLeft - 1 : 0;
    }

    S32 mUnknown4;                      // 4
    S32 mUnknown8;                      // 8
    S32 mLeft;                          // c    how many are still to be found
    S32 mCount;                         // 10   how many
    S32 mClassType;                     // 14   kClassTypeCount for any
    U32 mUnitClass;                     // 18   0 for any
    S32 mUnknown1c;                     // 1c
    S32 mFamily;                        // 20   mField_224 of the class, 0 for any
    S32 mKind;                          // 24
};

ASSERT_SIZE(EECPUnitRequirement, 0x28);

#endif
