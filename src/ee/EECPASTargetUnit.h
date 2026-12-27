// EECPASTargetUnit: a unit that a part of a computer player's attack group
// can attack. The name is its RTTI's.
#ifndef EE_EECPASTARGETUNIT_H
#define EE_EECPASTARGETUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UMemoryPool.h"
#include "EEComplexUnit.h"

// (our name) the items of a class: 008cf5b0 is EECPASTargetUnit's
template <class T>
class ItemPool {
public:
    static UMemoryPool<T> mItems;
};

template <class T>
UMemoryPool<T> ItemPool<T>::mItems;

class EECPASTargetUnit {
public:
    EECPASTargetUnit() : mUnit(NULL), mUnitID(0), mUnknownc(0), mUnknown10(0) {}
    virtual ~EECPASTargetUnit() { FUN_00461333(); }
    EEComplexUnit *GetUnit() const { return mUnit; }                // (our name)
    S32 GetNeighbours() const { return mUnknownc; }                 // (our name)

    static EECPASTargetUnit *FUN_0045b4a7(EEComplexUnit *unit);     // makes one
    static void FUN_0045b4cb(EECPASTargetUnit *target);             // gives it back
    static void FUN_0045b4e3();                                     // all of them, at the end
    static void FUN_00459a53(U32 count, U32 maximumChunks);         // how many there can be

    void FUN_00461333()                 // its unit is none any more
    {
        if (mUnit != NULL)
            mUnit->FUN_004fcad3();
        mUnit = NULL;
        mUnitID = 0;
    }
    void FUN_0046134c(EEComplexUnit *unit)
    {
        FUN_00461333();
        mUnit = unit;
        if (mUnit != NULL) {
            mUnit->Reference();
            mUnitID = mUnit->mUnitID;
        }
    }

    EEComplexUnit *mUnit;               // 4    it holds a reference
    U32 mUnitID;                        // 8
    S32 mUnknownc;                      // c    how many others are next to it
    S32 mUnknown10;                     // 10   how many can attack it
};

ASSERT_SIZE(EECPASTargetUnit, 0x14);

#endif
