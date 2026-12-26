// EEAIContinent: land, or water, that hangs together. It isn't decompiled yet:
// this is only what others need of it.
#ifndef EE_EEAICONTINENT_H
#define EE_EEAICONTINENT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIArea.h"

#include <vector>

class EEAIContinent : public EEAIArea {
public:
    virtual void FUN_004218cb(U16 continent, std::vector<U2DPoint<S32> > &tiles);   // where one gets from it to another
    virtual void FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles);        // where one gets to an area of another
    virtual void Slot34();

    U16 GetNumber() const { return mNumber; }

    std::vector<U2DPoint<S32> > mUnknown68;     // 68  its shore?
    unsigned char mUnknown78[0x60];
    unsigned char mKind;                        // d8  1 land, 2 water, 3 neither: a transport ship at 2 asks for the land beside it (0060a15b), at 1 for water between
    U16 mNumber;                                // da
};

ASSERT_SIZE(EEAIContinent, 0xdc);

#endif
