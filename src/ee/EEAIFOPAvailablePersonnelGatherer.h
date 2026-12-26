// EEAIFOPAvailablePersonnelGatherer: counts units by their class, for one who
// takes them one by one.
#ifndef EE_EEAIFOPAVAILABLEPERSONNELGATHERER_H
#define EE_EEAIFOPAVAILABLEPERSONNELGATHERER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <map>

class EEComplexUnit;
class EEUnitClass;

class EEAIFOPAvailablePersonnelGatherer {
public:
    // (our name) those of a class
    struct Units {
        S32 mCount;
        EEUnitClass *mClass;
    };

    virtual ~EEAIFOPAvailablePersonnelGatherer() {}

    void FUN_0042d155(const std::pair<U32, EEComplexUnit *> &unit);    // counts one
    // these take one away and return its class, 0 without one: of a class,
    U32 FUN_0042d1a8(U32 unitClass);
    U32 FUN_0042d1ed(S32 classType);            // of a type of class
    U32 FUN_0042d24d(S32 family);               // of a mField_224

    std::map<U32, Units> mUnits;        // 4    by their class (our name)
};

ASSERT_SIZE(EEAIFOPAvailablePersonnelGatherer, 0x10);

#endif
