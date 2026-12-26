// EEAIContinent: land, or water, that hangs together. It isn't decompiled yet:
// this is only what units need of it.
#ifndef EE_EEAICONTINENT_H
#define EE_EEAICONTINENT_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEAIContinent {
public:
    virtual ~EEAIContinent();
    virtual void Slot4();
    virtual void Slot8();
    virtual void Slotc();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1c();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Slot28();
    virtual void FUN_004218cb(U16 continent, std::vector<U2DPoint<S32> > &tiles);   // where one gets from it to another
    virtual void FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles);        // where one gets to an area of another
    virtual void Slot34();

    U16 GetNumber() const { return mNumber; }

    unsigned char mUnknown4[0xd4];
    unsigned char mKind;                        // d8  1 water, 2 land? 3 neither
    U16 mNumber;                                // da
};

#endif
