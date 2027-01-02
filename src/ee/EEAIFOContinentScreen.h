// EEAIFOContinentScreen*: which continents are to be found, by their numbers
// (EEAIContinentManager::FUN_00425a1c). The names are the RTTI's.
#ifndef EE_EEAIFOCONTINENTSCREEN_H
#define EE_EEAIFOCONTINENTSCREEN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEAIFOContinentScreenBase.h"

// those beside two others, or one of these
class EEAIFOContinentScreenContinentsShareAdjacentID : public EEAIFOContinentScreenBase {
public:
    EEAIFOContinentScreenContinentsShareAdjacentID(U16 first, U16 second)
        : mFirst(first), mSecond(second), mUnknown8(false)
    {
    }

    U16 mFirst;                         // 4    (our names)
    U16 mSecond;                        // 6
    bool mUnknown8;                     // 8
};

// the same, but only waters
class EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID
    : public EEAIFOContinentScreenContinentsShareAdjacentID {
public:
#ifdef PORT
    EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID(U16 first, U16 second, bool isSpace = false)
        : EEAIFOContinentScreenContinentsShareAdjacentID(first, second), mIsSpace(isSpace)
    {
    }
#else
    EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID(U16 first, U16 second)
        : EEAIFOContinentScreenContinentsShareAdjacentID(first, second)
    {
    }
#endif
    virtual bool FUN_00459075(U16 continent);       // ee:00456d09
#ifdef PORT

    bool mIsSpace;                      // for space instead (our name)
#endif
};

ASSERT_SIZE(EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID, 0xc);

#endif
