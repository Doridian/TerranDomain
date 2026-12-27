// EECPAttackFormation: how a part of a computer player's attack group stands.
// The name is its RTTI's. It isn't decompiled yet: this is what the part needs.
#ifndef EE_EECPATTACKFORMATION_H
#define EE_EECPATTACKFORMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EECPAttackSubGroup;
class EECPAttackSubGroupUnit;
class EECPILocation;

class EECPAttackFormation {
public:
    EECPAttackFormation(EECPAttackSubGroup *group);
    virtual ~EECPAttackFormation();
    virtual void FUN_00451db0();
    virtual void FUN_0045206d();
    virtual void FUN_00452c88(const EECPILocation &place, float facing);    // sends its units there
    virtual void FUN_00452d16();

    U32 FUN_0040dd91() const { return mUnits.size(); }

    std::vector<EECPAttackSubGroupUnit *> mUnits;   // 4    (our name)
    EECPAttackSubGroup *mGroup;                 // 14
    bool mUnknown18;                            // 18
};

ASSERT_SIZE(EECPAttackFormation, 0x1c);

#endif
