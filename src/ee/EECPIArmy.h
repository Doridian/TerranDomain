// EECPIArmy: units of one player's on land that are near each other, as a
// computer player sees them: an area with their tiles. The name is the RTTI's.
#ifndef EE_EECPIARMY_H
#define EE_EECPIARMY_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEAIArea.h"

class EEComplexUnit;

class EECPIArmy : public EEAIArea {
public:
    EECPIArmy();
    virtual ~EECPIArmy() {}

    void FUN_0047bdf0(EEComplexUnit *unit);         // adds one
    void FUN_0047be74(EECPIArmy *other);            // adds another's, but not their bounds
    bool FUN_0047bee9(EEComplexUnit *unit);         // whether one is near enough to belong to it

    U32 mUnknown68;                                 // 68
    U32 mUnknown6c;                                 // 6c
    U16 mContinent;                                 // 70   0 for any; nothing sets it
    U32 mUnknown74;                                 // 74
    U32 mPower;                                     // 78   the sum of their mField_370 (our name)
    U32 mUnknown7c;                                 // 7c
    S32 mReach;                                     // 80   how far from it one still belongs to it, squared (our name)
    bool mUnknown84;                                // 84
};

ASSERT_SIZE(EECPIArmy, 0x88);

#endif
